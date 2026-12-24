// The program a port is: settings, launcher, building the game code, the game's window and its main loop.
//
//   PROGRAM                      the launcher, then the game
//   PROGRAM --no-launcher        straight into the game with the disc chosen before
//   PROGRAM --rom FILE           with this disc
//   PROGRAM --prepare --rom FILE check the disc and build the game code without a window, then exit
//                                (prints "progress <0-1> <text>"; for launchers such as RecompLauncher)
//   --data DIR                   settings, saves and the built game code in DIR instead of the user's folder
//   --window / --fullscreen      this time only
//   --library FILE               game code built elsewhere (development)
//   --screenshot FILE [--tab T]  pictures of the launcher's screens (development)
// Exit codes: 0 fine, 1 failed, 2 wrong disc, 5 the game stopped with an error.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <dukebox/app.h>
#include <dukebox/audio.h>
#include <dukebox/gpu.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <thread>

#include "builder.h"
#include "menu_ui.h"

namespace duke::app {
namespace fs = std::filesystem;
namespace {

struct Args {
    std::vector<std::string> all;
    bool flag(const std::string& f) const { return std::find(all.begin(), all.end(), f) != all.end(); }
    std::string value(const std::string& f) const {
        for (size_t i = 0; i < all.size(); i++) {
            if (all[i] == f && i + 1 < all.size()) return all[i + 1];
            if (all[i].rfind(f + "=", 0) == 0) return all[i].substr(f.size() + 1);
        }
        return {};
    }
};

fs::path default_data(const PortInfo& port) {
#ifdef _WIN32
    const wchar_t* base = _wgetenv(L"APPDATA");
    return fs::path(base ? base : L".") / "Dukebox" / port.id;
#else
    if (const char* x = std::getenv("XDG_CONFIG_HOME"); x && *x) return fs::path(x) / "dukebox" / port.id;
    const char* home = std::getenv("HOME");
    return fs::path(home ? home : ".") / ".config" / "dukebox" / port.id;
#endif
}

[[noreturn]] void leave(int code) {  // guest threads are in the middle of things: no destructors
    std::fflush(nullptr);
    std::_Exit(code);
}

void apply(const Settings& s, const PortInfo& port) {
    gpu::settings.render_scale = float(std::clamp(s.get_int("scale", 2), 1, 12));
    gpu::settings.expanded = port.widescreen && s.get("aspect", "expanded") != "original";
    gpu::settings.hud_edges = port.hud_edges && s.get("hud_layout", "center") == "edges";
    const std::string fps = s.get("fps", "auto");
    gpu::settings.in_between = fps == "120" ? 2 : fps == "60" ? 0 : 1;
    gpu::settings.vsync = s.get_bool("vsync", true);
    gpu::settings.anisotropy = s.get("filtering", "16") == "original" ? 1 : 16;
    audio::settings.volume = float(std::clamp(s.get_int("volume", 100), 0, 100)) / 100;
    audio::settings.reverb = s.get_bool("reverb", true);
    audio::settings.soft_clip = s.get("clip", "soft") != "hard";
    input::settings.rumble = float(std::clamp(s.get_int("rumble", 100), 0, 100)) / 100;
    const std::string mouse = s.get("mouse", "off");
    input::settings.mouse = mouse == "steer" && port.mouse_steering ? input::Settings::Steer : mouse == "look" ? input::Settings::Look : input::Settings::Off;
    input::settings.mouse_speed = float(std::clamp(s.get_int("mouse_speed", 100), 10, 200)) / 100;
    if (port.apply) port.apply(s);
}

// The console shows 59.94 frames a second. A display within half a percent of that, or of a multiple, sets the pace.
void match_display(SDL_Window* w, const Settings& s) {
    constexpr double kConsole = 60000.0 / 1001;
    u64 period = 16683333;
    const SDL_DisplayMode* m = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(w));
    if (m && s.get("frame_timing", "display") != "exact") {
        const double hz = m->refresh_rate_denominator ? double(m->refresh_rate_numerator) / m->refresh_rate_denominator : double(m->refresh_rate);
        for (int n = 1; n <= 4; n++)
            if (std::abs(hz / n / kConsole - 1) < 0.005) period = u64(std::llround(1e9 * n / hz));
    }
    gpu::set_frame_period(period);
}

// Frame rate and speed in the corner, in SDL's built-in letters.
struct Counter {
    u64 at = 0, frames = 0, pictures = 0, clock = 0;
    bool shown = false;
    void tick(SDL_Window* w, bool on) {
        if (!on) { if (shown) gpu::set_overlay(1, {}, 0, 0); shown = false; at = 0; return; }
        const u64 now = SDL_GetTicksNS();
        if (at && now - at < 500000000) return;
        const auto s = gpu::stats();
        const double t = double(now - at) * 1e-9;
        const u64 clock_now = now_ns();
        if (at) {
            char line[64];
            std::snprintf(line, sizeof line, "%.0f fps  %.0f%%", double(s.pictures - pictures) / t, double(clock_now - clock) * 1e-7 / t);
            int ww = 0, wh = 0;
            SDL_GetWindowSizeInPixels(w, &ww, &wh);
            draw(line, std::max(1, int(std::lround(wh / 480.0))));
        }
        at = now; frames = s.frames; pictures = s.pictures; clock = clock_now;
    }
    void draw(const char* text, int scale) {
        const int n = int(std::strlen(text)), w = (n * 8 + 8) * scale, h = 14 * scale;
        SDL_Surface* surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_ABGR8888);
        SDL_Renderer* r = surface ? SDL_CreateSoftwareRenderer(surface) : nullptr;
        if (r) {
            SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
            SDL_RenderClear(r);
            SDL_SetRenderScale(r, float(scale), float(scale));
            SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
            SDL_RenderDebugText(r, 4, 3, text);
            SDL_RenderPresent(r);
            std::vector<u32> px(size_t(w) * size_t(h));
            for (int y = 0; y < h; y++) std::memcpy(&px[size_t(y) * size_t(w)], static_cast<u8*>(surface->pixels) + y * surface->pitch, size_t(w) * 4);
            gpu::set_overlay(1, std::move(px), w, h, 8 * scale, 8 * scale);
            shown = true;
        }
        SDL_DestroyRenderer(r);
        SDL_DestroySurface(surface);
    }
};

int run_game(const Args& args, const PortInfo& port, Settings& settings, const fs::path& program_dir, const fs::path& data, const fs::path& library, const GameInfo& info, const std::string& image) {
    auto failed = [&](const std::string& why) {
        log("%s", why.c_str());
        if (!SDL_WasInit(SDL_INIT_VIDEO)) SDL_Init(SDL_INIT_VIDEO);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, port.title, why.c_str(), nullptr);
        return 1;
    };
    std::string e;
    const DukeGameEntry entry = load_game_library(library, &e);
    if (!entry) return failed("The game code can't be loaded (" + e + ").\n" + str(library));
    if (!memory_init(&e)) return failed(e);
    std::vector<u8> xbe;
    const DiscCheck check = check_disc(image, info, &xbe);
    if (check.status == DiscStatus::Unreadable) return failed("The disc image can't be read: " + check.detail + "\n" + image);
    if (check.status != DiscStatus::Verified) { failed(std::string("That is a different game or release. This needs ") + port.disc_name + "."); return 2; }
    auto disc = open_disc(image, &e);
    std::vector<std::string> mods, replaced;
    for (const ModEntry& m : list_mods(data / "mods", settings.get("mods"))) if (m.enabled) mods.push_back(str(data / "mods" / from_u8(m.name)));
    if (!mods.empty()) {
        disc = add_mods(std::move(disc), mods, &replaced);
        log("mods: %zu folders, %zu files", mods.size(), replaced.size());
    }
    set_disc(std::move(disc));
    set_hdd(str(data / "hdd"));
    Program p;
    if (e = load_xbe(xbe, &p); !e.empty()) return failed(e);
    bind_game(entry());

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return failed(SDL_GetError());
    const bool full = !args.flag("--window") && (args.flag("--fullscreen") || settings.get_bool("fullscreen", false));
    int w = settings.get_int("window_w", 1280), h = settings.get_int("window_h", 720);
    if (const std::string size = args.value("--size"); !size.empty()) std::sscanf(size.c_str(), "%dx%d", &w, &h);
    SDL_Window* window = SDL_CreateWindow(port.window, std::max(w, 320), std::max(h, 240), SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_FULLSCREEN : 0));
    if (!window) return failed(std::string("No window: ") + SDL_GetError());
    set_icon(window, port);
    gpu::settings.validation = args.flag("--validate");
    gpu::settings.cache_dir = str(data / "cache");
    std::error_code ec;
    fs::create_directories(data / "cache", ec);
    const std::string textures = settings.get("texture_pack");
    gpu::settings.texture_dir = texture_pack_on(textures) ? str(texture_pack_dir(textures, data)) : "";
    gpu::settings.texture_dump = settings.get_bool("dump_textures", false) ? str(data / "texture_dump") : "";
    apply(settings, port);
    if (!gpu::start(window, &e) || !gpu::install_d3d8(&e) || !audio::start(&e) || !input::start(&e)) return failed(e);
    input::set_bindings(read_bindings(port, str(data)));
    match_display(window, settings);
    on_fatal = [&](const std::string& why) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, port.title, (why + "\n\nThe log is " + str(data / "log.txt")).c_str(), nullptr);
    };
    if (port.start) port.start(settings);
#ifndef _WIN32
    if (const std::string fifo = args.value("--control"); !fifo.empty()) control(fifo);
#endif

    std::atomic<bool> quit{false};
    OverlayContext oc;
    oc.settings = &settings;
    oc.port = &port;
    oc.program = program_dir;
    oc.quit = [&] { quit = true; };
    oc.bindings_changed = [&] { input::set_bindings(read_bindings(port, str(data))); };
    oc.applied = [&] {
        apply(settings, port);
        match_display(window, settings);
        SDL_SetWindowFullscreen(window, settings.get_bool("fullscreen", false));
    };
    Overlay overlay(oc);
    Counter counter;
    std::thread([&] { run(p); log("the game ended"); quit = true; }).detach();

    u64 moved = 0;
    bool cursor = true;
    while (!quit) {
        // Woken by events, and often enough for the mouse and controllers to feel immediate.
        SDL_Event ev;
        bool any = SDL_WaitEventTimeout(&ev, 2);
        for (; any; any = SDL_PollEvent(&ev)) {
            switch (ev.type) {
            case SDL_EVENT_QUIT: quit = true; continue;
            case SDL_EVENT_KEY_DOWN:
                if ((ev.key.key == SDLK_RETURN && (ev.key.mod & SDL_KMOD_ALT)) || ev.key.key == SDLK_F11) {
                    if (!ev.key.repeat) SDL_SetWindowFullscreen(window, !(SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN));
                    continue;
                }
                break;
            case SDL_EVENT_MOUSE_MOTION: moved = SDL_GetTicks(); break;
            case SDL_EVENT_WINDOW_RESIZED:
                if (!(SDL_GetWindowFlags(window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))) { settings.set("window_w", std::to_string(ev.window.data1)); settings.set("window_h", std::to_string(ev.window.data2)); }
                break;
            case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED: match_display(window, settings); break;
            default: break;
            }
            if (!overlay.on_event(ev)) input::event(ev);
            else if (ev.type == SDL_EVENT_GAMEPAD_ADDED || ev.type == SDL_EVENT_GAMEPAD_REMOVED) input::event(ev);
        }
        input::update();
        overlay.tick(window, gpu::stats().frames);
        counter.tick(window, settings.get_bool("show_fps", false));
        // The mouse belongs to the game while it steers; otherwise it hides when left alone.
        const bool grab = input::settings.mouse != input::Settings::Off && !overlay.is_open() && (SDL_GetWindowFlags(window) & SDL_WINDOW_INPUT_FOCUS);
        if (grab != SDL_GetWindowRelativeMouseMode(window)) SDL_SetWindowRelativeMouseMode(window, grab);
        const bool show = overlay.is_open() || SDL_GetTicks() - moved < 2000;
        if (show != cursor) { cursor = show; if (show) SDL_ShowCursor(); else SDL_HideCursor(); }
    }
    settings.save();
    input::settings.blocked = true;
    stop();
    audio::shutdown();
    gpu::shutdown();
    leave(0);
}

}  // namespace

int main(int argc, char** argv, const PortInfo& port) {
    Args args;
    for (int i = 1; i < argc; i++) args.all.push_back(argv[i]);
    if (args.flag("--version")) { std::printf("%s %s\n", port.title, port.version); return 0; }
    const char* base = SDL_GetBasePath();
    const fs::path program = from_u8(base ? base : "./");
    const std::string data_arg = args.value("--data");
    const fs::path data = fs::absolute(data_arg.empty() ? default_data(port) : from_u8(data_arg));
    std::error_code ec;
    fs::create_directories(data, ec);
    log_to(str(data / "log.txt"));
    log("%s %s", port.title, port.version);
    Settings settings;
    settings.load(str(data / "settings.ini"));
    const GameInfo info = load_game_info(program / (std::string(port.id) + ".toml"));
    const Builder builder(port, program, data);
    const std::string library = args.value("--library");
    std::string rom = args.value("--rom");

    if (args.flag("--prepare")) {
        auto wrong = [](const std::string& why) { std::printf("wrong-input game %s\n", why.c_str()); std::fflush(stdout); return 2; };
        auto say = [](float f, const std::string& t) { std::printf("progress %.3f %s\n", double(f), t.c_str()); std::fflush(stdout); };
        if (rom.empty()) rom = settings.get("disc");
        if (rom.empty()) return wrong("No disc image was given.");
        if (!info.error.empty()) { std::printf("%s\n", info.error.c_str()); return 1; }
        say(0, "Checking your disc");
        rom = str(fs::absolute(from_u8(rom)));
        const DiscCheck c = check_disc(rom, info);
        if (c.status == DiscStatus::Unreadable) return wrong("That disc image can't be read. Use an .iso of your disc, or a folder with its files.");
        if (c.status != DiscStatus::Verified) return wrong(std::string("That's a different game or release. This needs ") + port.disc_name + ".");
        settings.set("disc", rom);
        settings.save();
        if (!builder.up_to_date()) {
            BuildProgress p;
            std::thread t([&] { builder.build(rom, p); });
            for (float last = -1; !p.finished; std::this_thread::sleep_for(std::chrono::milliseconds(100)))
                if (p.fraction - last >= 0.005f) say(last = p.fraction, p.text());
            t.join();
            if (!p.error.empty()) { std::printf("%s\n", p.error.c_str()); return 1; }
        }
        say(1, "Ready");
        return 0;
    }

    if (!rom.empty()) settings.set("disc", str(fs::absolute(from_u8(rom))));
    static std::unique_ptr<BuildProgress> progress;
    LaunchContext lc;
    lc.settings = &settings;
    lc.port = &port;
    lc.program = program;
    lc.screenshot = from_u8(args.value("--screenshot"));
    lc.tab = args.value("--tab");
    if (const std::string size = args.value("--size"); !size.empty()) std::sscanf(size.c_str(), "%dx%d", &lc.width, &lc.height);
    lc.prepare_needed = [&] { return library.empty() && !builder.up_to_date(); };
    lc.prepare_start = [&](const std::string& disc) {
        progress = std::make_unique<BuildProgress>();
        std::thread([&builder, disc, p = progress.get()] { builder.build(disc, *p); }).detach();
    };
    lc.prepare_status = [] {
        PrepareStatus s;
        s.fraction = progress->fraction;
        s.text = progress->text();
        s.finished = progress->finished;
        if (s.finished) s.error = progress->error;
        return s;
    };
    const bool skip = args.flag("--no-launcher") && !settings.get("disc").empty();
    if (skip && lc.prepare_needed()) lc.prepare_disc = settings.get("disc");
    if (!skip || !lc.prepare_disc.empty()) {
        std::string e;
        switch (run_launcher(lc, &e)) {
        case Outcome::Quit: return 0;
        case Outcome::Start: break;
        case Outcome::Error:
            log("launcher: %s", e.c_str());
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, port.title, e.c_str(), nullptr);
            return 1;
        }
    }
    return run_game(args, port, settings, program, data, library.empty() ? builder.library() : from_u8(library), info, settings.get("disc"));
}

}  // namespace duke::app
