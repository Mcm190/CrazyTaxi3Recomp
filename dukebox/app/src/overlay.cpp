// The menu over the running game: MenuUi in InGame mode, drawn by the CPU renderer (soft_render.h) into an image
// that the renderer lays over the picture. Both stick buttons, Escape or F1 open and close it; the game keeps
// running, but no longer sees what the player presses.
//
// Everything RmlUi does (input, layout, drawing) runs on a thread of its own, so a redraw never holds up a frame.
// The window's thread only hands events over and runs what the menu asks for (apply, quit) in tick().
#include <RmlUi/Core.h>
#include <SDL3/SDL.h>
#include <dukebox/gpu.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "frontend_common.h"
#include "menu_ui.h"
#include "soft_render.h"

namespace duke::app {

namespace {

class OverlaySystem final : public Rml::SystemInterface {
public:
    double GetElapsedTime() override { return static_cast<double>(SDL_GetTicksNS()) * 1e-9; }
    bool LogMessage(Rml::Log::Type type, const Rml::String& message) override {
        if (type <= Rml::Log::LT_WARNING) log("menu: %s", message.c_str());
        return true;
    }
};

bool for_the_menu(const SDL_Event& e) {
    switch (e.type) {
    case SDL_EVENT_KEY_DOWN: return !(e.key.key == SDLK_RETURN && (e.key.mod & SDL_KMOD_ALT));  // Alt+Enter is the window's
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_TEXT_INPUT:
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_WHEEL:
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
    case SDL_EVENT_GAMEPAD_AXIS_MOTION: return true;
    default: return false;
    }
}

}  // namespace

struct Overlay::Impl {
    OverlayContext ctx;
    std::atomic<bool> open{false};

    // ---- shared, under `lock` ----
    std::mutex lock;
    std::condition_variable wake;
    std::deque<SDL_Event> events;
    std::vector<std::function<void()>> asked;  // run by tick()
    int width = 0, height = 0;
    float density = 1;
    bool want_open = false, stop = false;
    std::string want_tab;

    // ---- the window's thread ----
    std::map<SDL_JoystickID, unsigned> sticks;  // left button 1, right button 2
    std::vector<std::string> script;            // DUKEBOX_MENU_KEYS="@FRAME,esc,down,wait,shot:F.png,…", for tests
    uint64_t script_frame = 0, script_at = 0;

    // ---- the menu's thread ----
    std::thread worker;
    bool ready = false, failed = false, redraw = true;
    std::unique_ptr<Utf8FileInterface> files;
    std::unique_ptr<OverlaySystem> system;
    std::unique_ptr<SoftRenderer> soft;
    std::unique_ptr<MenuUi> ui;
    Rml::Context* context = nullptr;
    int laid_w = 0, laid_h = 0;

    explicit Impl(const OverlayContext& c) : ctx(c) {
        if (const char* keys = std::getenv("DUKEBOX_MENU_KEYS")) {
            script = split_list(keys);
            if (!script.empty() && script[0][0] == '@') {
                script_frame = std::strtoull(script[0].c_str() + 1, nullptr, 10);
                script.erase(script.begin());
            }
        }
        worker = std::thread([this] { run(); });
    }
    ~Impl() {
        { std::lock_guard l(lock); stop = true; }
        wake.notify_all();
        worker.join();
        ui.reset();  // before Rml::Shutdown, which frees what it points to
        if (ready) Rml::Shutdown();
    }
    void ask(std::function<void()> f) { std::lock_guard l(lock); asked.push_back(std::move(f)); }

    // ---- the menu's thread ----
    void run() {
        std::unique_lock l(lock);
        while (!stop) {
            if (open) wake.wait_for(l, std::chrono::milliseconds(15)); else wake.wait(l, [&] { return stop || want_open; });
            if (stop) break;
            std::deque<SDL_Event> now;
            now.swap(events);
            const bool begin = std::exchange(want_open, false);
            const std::string tab = std::exchange(want_tab, {});
            const int w = width, h = height;
            const float d = density;
            l.unlock();
            if (begin) show(tab);
            if (open && ready && !failed) work(now, w, h, d);
            l.lock();
        }
    }
    void show(const std::string& tab) {
        if (!init()) { open = false; return; }
        redraw = true;
        ui->refresh_pads();
        ui->open_panel(tab);
    }
    void work(const std::deque<SDL_Event>& now, int w, int h, float d) {
        for (const SDL_Event& e : now) {
            if (ui->handle(e, [d](float x, float y, float& cx, float& cy) { cx = x * d; cy = y * d; return true; })) redraw = true;
            if (!open) return;
        }
        if (w <= 0 || h <= 0) return;
        if (w != laid_w || h != laid_h) {
            laid_w = w; laid_h = h;
            context->SetDimensions(Rml::Vector2i(w, h));
            context->SetDensityIndependentPixelRatio(std::min(float(h) / 720, float(w) / 1100));
            redraw = true;
        }
        ui->tick();
        if (!(ui->take_redraw() | redraw)) return;
        redraw = false;
        context->Update();
        soft->begin(uint32_t(w), uint32_t(h));
        context->Render();
        std::lock_guard l(lock);
        if (open) gpu::set_overlay(0, soft->pixels(), w, h);  // under the lock: close() may be taking it away
    }
    bool init() {
        if (ready) return !failed;
        ready = true;
        files = std::make_unique<Utf8FileInterface>();
        system = std::make_unique<OverlaySystem>();
        soft = std::make_unique<SoftRenderer>();
        Rml::SetFileInterface(files.get());
        Rml::SetSystemInterface(system.get());
        Rml::SetRenderInterface(soft.get());
        Rml::Initialise();
        std::string error;
        context = Rml::CreateContext("menu", Rml::Vector2i(1280, 720));
        UiHost host;
        host.close_panel = [this] { close(); };
        host.exit_game = [this] { ask(ctx.quit); };
        host.applied = [this] { ask(ctx.applied); };
        host.bindings_changed = [this] { ask(ctx.bindings_changed); };
        ui = std::make_unique<MenuUi>(UiConfig{ctx.settings, ctx.port, ctx.program}, Mode::InGame, host);
        failed = !load_fonts(ctx.program, &error) || !ui->load(context, &error);
        if (failed) log("menu: %s", error.c_str());
        return !failed;
    }

    // ---- any thread ----
    void close() {
        std::lock_guard l(lock);
        open = false;
        input::settings.blocked = false;
        gpu::set_overlay(0, {}, 0, 0);
    }
    void start(const std::string& tab) {
        { std::lock_guard l(lock); open = true; want_open = true; want_tab = tab; events.clear(); }
        input::settings.blocked = true;
        wake.notify_all();
    }

    // ---- the window's thread ----
    // Both stick buttons of one controller are down now that this one is.
    bool both_sticks(const SDL_Event& e) {
        if (e.type == SDL_EVENT_GAMEPAD_REMOVED) sticks.erase(e.gdevice.which);
        if (e.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN && e.type != SDL_EVENT_GAMEPAD_BUTTON_UP) return false;
        const unsigned bit = e.gbutton.button == SDL_GAMEPAD_BUTTON_LEFT_STICK ? 1 : e.gbutton.button == SDL_GAMEPAD_BUTTON_RIGHT_STICK ? 2 : 0;
        unsigned& held = sticks[e.gbutton.which];
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_UP) { held &= ~bit; return false; }
        held |= bit;
        return bit && held == 3;
    }
    bool on_event(const SDL_Event& e) {
        const bool key = e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat;
        const bool sticks_now = both_sticks(e), f1 = key && e.key.key == SDLK_F1;
        if (!open) {
            if (!sticks_now && !f1 && !(key && e.key.key == SDLK_ESCAPE)) return false;
            start({});
            return true;
        }
        if (sticks_now || f1) { sticks.clear(); close(); return true; }
        const bool used = for_the_menu(e);
        if (used || e.type == SDL_EVENT_GAMEPAD_ADDED || e.type == SDL_EVENT_GAMEPAD_REMOVED) {
            std::lock_guard l(lock);
            if (events.size() < 512) events.push_back(e);
        }
        wake.notify_all();
        return used;
    }
    void tick(SDL_Window* window, uint64_t frame) {
        std::vector<std::function<void()>> todo;
        {
            std::lock_guard l(lock);
            SDL_GetWindowSizeInPixels(window, &width, &height);
            density = SDL_GetWindowPixelDensity(window);
            todo.swap(asked);
        }
        for (auto& f : todo) if (f) f();
        if (!script.empty() && frame >= script_frame && SDL_GetTicks() >= script_at) step(window);
    }
    // One step of the test script, through SDL's queue like a real key press.
    void step(SDL_Window* window) {
        const std::string k = script.front();
        script.erase(script.begin());
        script_at = SDL_GetTicks() + 250;
        if (k == "wait") return;
        if (k == "quit") { if (ctx.quit) ctx.quit(); return; }
        if (k.rfind("shot:", 0) == 0) {
            gpu::Image m;
            if (gpu::capture(&m, gpu::Capture::Window)) gpu::write_png(k.substr(5), m);
            return;
        }
        SDL_Event e{};
        if (k == "sticks") {
            for (const bool down : {true, false})
                for (const int b : {SDL_GAMEPAD_BUTTON_LEFT_STICK, SDL_GAMEPAD_BUTTON_RIGHT_STICK}) {
                    e = {};
                    e.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
                    e.gbutton.button = Uint8(b);
                    e.gbutton.down = down;
                    SDL_PushEvent(&e);
                }
            return;
        }
        if (!MenuUi::script_event(k, e)) { log("menu: unknown step %s", k.c_str()); return; }
        SDL_PushEvent(&e);
        if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) { e.type = SDL_EVENT_GAMEPAD_BUTTON_UP; e.gbutton.down = false; }
        else { e.type = SDL_EVENT_KEY_UP; e.key.down = false; }
        SDL_PushEvent(&e);
        (void)window;
    }
};

Overlay::Overlay(const OverlayContext& ctx) : impl_(new Impl(ctx)) {}
Overlay::~Overlay() { delete impl_; }
bool Overlay::on_event(const SDL_Event& e) { return impl_->on_event(e); }
bool Overlay::is_open() const { return impl_->open; }
void Overlay::open(const std::string& tab) { impl_->start(tab); }
void Overlay::tick(SDL_Window* window, uint64_t frame) { impl_->tick(window, frame); }

}  // namespace duke::app
