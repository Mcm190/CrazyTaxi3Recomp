// Everything between the player and a ported game: the launcher, building the game code from the player's own disc,
// settings, the menu over the running game, and the main loop. A port describes itself with a PortInfo and calls
// main():
//
//     static const duke::app::PortInfo port = {...};
//     int main(int argc, char** argv) { return duke::app::main(argc, argv, port); }
#pragma once
#include <dukebox/input.h>
#include <dukebox/runtime.h>

#include <map>
#include <string>
#include <vector>

namespace duke::app {

// `key = value` lines in <data folder>/settings.ini. Any thread.
class Settings {
public:
    void load(const std::string& file);
    bool save() const;  // through a second file, so a crash never leaves half of one
    std::string get(const std::string& key, const std::string& def = {}) const;
    bool get_bool(const std::string& key, bool def) const;
    int get_int(const std::string& key, int def) const;
    float get_float(const std::string& key, float def) const;
    void set(const std::string& key, const std::string& value);
    const std::string& file() const { return file_; }
    std::string folder() const;

private:
    std::string file_;
    std::map<std::string, std::string> values_;
};

struct PortInfo {
    const char* id = "";         // file names: <id>.toml beside the program, <id>_game.so built from the disc
    const char* title = "";      // "Crazy Taxi 3: High Roller"
    const char* window = "";     // the window's title
    const char* version = "";
    const char* disc_name = "";  // which release it needs, in words
    const char* homepage = "";   // where its read-me is, when none lies beside the program
    unsigned players = 1;
    bool widescreen = true;      // the view may be widened to the window's shape
    bool hud_edges = false;      // the port says which draws belong to the screen's edges (gpu::hud_place)
    bool draw_distance = false;  // the port reads the setting `draw_distance` (1 to 3)
    bool mouse_steering = false; // offer mouse movement as the left stick
    const char* controls[input::kControls] = {};  // what a control does in this game, or null
    const unsigned char* icon = nullptr;          // PNG
    unsigned icon_size = 0;
    void (*bindings)(input::Bindings* defaults) = nullptr;  // change the default controls
    // Once the game's code and data are in memory, before it runs: install hooks here.
    void (*start)(const Settings& settings) = nullptr;
    // After the player applied changes in the menu, and once before `start`.
    void (*apply)(const Settings& settings) = nullptr;
};

int main(int argc, char** argv, const PortInfo& port);
void control(const std::string& fifo);  // development: commands from a script (control.cpp)

}  // namespace duke::app
