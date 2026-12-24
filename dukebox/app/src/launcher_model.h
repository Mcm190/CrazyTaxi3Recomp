// The launcher's logic, without any UI: the settings it edits (as a draft applied on Apply), checking
// the disc, the mods folder.
#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "frontend.h"

namespace duke::app {

// ---- settings draft ------------------------------------------------------------------------
// A value changes when the player presses Apply (or Start Game), never on click.
// The draft holds what the player picked; `pending(key)` marks rows that differ from the file.
class Draft {
public:
    explicit Draft(Settings& s) : s_(s) {}

    // The draft value, else the saved value, else `def`.
    std::string get(const std::string& key, const std::string& def = {}) const;
    int get_int(const std::string& key, int def) const;
    bool get_bool(const std::string& key, bool def) const;
    void set(const std::string& key, const std::string& value);

    bool pending(const std::string& key) const;
    bool any_pending() const;
    // Writes the draft into the settings and saves the file. False if the save failed (the values
    // are still applied in memory for this run).
    bool apply();
    void revert() { changes_.clear(); }

private:
    Settings& s_;
    std::map<std::string, std::string> changes_;
};

// ---- option tables -------------------------------------------------------------------------
struct Choice {
    std::string value, label;
};

// Index of `value` in `choices` (0 if absent), and the value `step` places further, wrapping.
std::size_t choice_index(const std::vector<Choice>& choices, const std::string& value);
std::string cycle(const std::vector<Choice>& choices, const std::string& value, int step);

// ---- the game ------------------------------------------------------------------------------
// What <id>.toml says about the program this port was made for.
struct GameInfo {
    std::string id, prefer, error;  // error: the file can't be used
    std::uint64_t code_hash = 0;
    std::vector<std::string> sections;
};
GameInfo load_game_info(const std::filesystem::path& toml);

enum class DiscStatus { None, Verified, WrongGame, Unreadable };
struct DiscCheck {
    DiscStatus status = DiscStatus::None;
    std::string path, xbe, detail;  // the matching executable's name; what is wrong with the image
};
// Looks for an executable with the right code on the disc. Discs may hold several: the one with the text
// `prefer` in it wins. `program` receives its bytes.
DiscCheck check_disc(const std::string& image, const GameInfo& game, std::vector<std::uint8_t>* program = nullptr);
inline bool disc_playable(const DiscCheck& c) { return c.status == DiscStatus::Verified; }

// ---- texture packs ---------------------------------------------------------------------------
// `texture_pack` is a directory, "off", or empty (= <settings dir>/textures when it exists).
bool texture_pack_on(const std::string& value);
std::filesystem::path texture_pack_dir(const std::string& value,
                                       const std::filesystem::path& config_dir);

// ---- mods ------------------------------------------------------------------------------------
struct ModEntry {
    std::string name;
    bool enabled = false;
};
// Every subfolder of `mods_dir`: the enabled ones first, in `setting` order ("a,b": first wins),
// then the rest alphabetically. Names in the setting with no folder are dropped.
std::vector<ModEntry> list_mods(const std::filesystem::path& mods_dir, const std::string& setting);
std::string mods_setting(const std::vector<ModEntry>& mods);  // enabled names in list order
std::vector<std::string> split_list(const std::string& s);    // "a, b" -> {"a","b"}

}  // namespace duke::app
