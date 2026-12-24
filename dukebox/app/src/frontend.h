// The launcher's window and the menu over the running game. Both show MenuUi (menu_ui.h).
#pragma once
#include <SDL3/SDL.h>
#include <dukebox/app.h>

#include <filesystem>
#include <functional>
#include <string>

namespace duke::app {

inline std::string str(const std::filesystem::path& p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
inline std::filesystem::path from_u8(const std::string& s) { return std::filesystem::path(std::u8string(s.begin(), s.end())); }

struct PrepareStatus { float fraction = 0; std::string text; bool finished = false; std::string error; };

struct LaunchContext {
    Settings* settings = nullptr;
    const PortInfo* port = nullptr;
    std::filesystem::path program;     // the folder with frontend/, builder/ and <id>.toml
    std::filesystem::path screenshot;  // write pictures of the screens and end
    std::string tab;                   // first screen: launcher or settings/<general|controls|graphics|sound|mods>
    int width = 1280, height = 720;
    std::string prepare_disc;          // only build the game from this disc, showing how far it is
    std::function<bool()> prepare_needed;
    std::function<void(const std::string& disc)> prepare_start;
    std::function<PrepareStatus()> prepare_status;
};
enum class Outcome { Start, Quit, Error };
Outcome run_launcher(const LaunchContext& ctx, std::string* error);
void set_icon(SDL_Window* window, const PortInfo& port);

struct OverlayContext {
    Settings* settings = nullptr;
    const PortInfo* port = nullptr;
    std::filesystem::path program;
    std::function<void()> applied, bindings_changed, quit;  // called by tick(), on the window's thread
};
class Overlay {
public:
    explicit Overlay(const OverlayContext& ctx);
    ~Overlay();
    bool on_event(const SDL_Event& e);  // true: the menu's, not the game's
    bool is_open() const;
    void open(const std::string& tab = {});
    void tick(SDL_Window* window, uint64_t frame);  // every turn of the main loop

private:
    struct Impl;
    Impl* impl_;
};

}  // namespace duke::app
