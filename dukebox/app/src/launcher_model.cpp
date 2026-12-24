#include "launcher_model.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <stdexcept>

#include <toml++/toml.hpp>


namespace duke::app {

// ---- Draft -----------------------------------------------------------------------------------

std::string Draft::get(const std::string& key, const std::string& def) const {
    const auto it = changes_.find(key);
    if (it != changes_.end())
        return it->second;
    return s_.get(key, def);
}

int Draft::get_int(const std::string& key, int def) const {
    const std::string v = get(key);
    if (v.empty())
        return def;
    char* end = nullptr;
    const long n = std::strtol(v.c_str(), &end, 0);
    return end && *end == '\0' ? static_cast<int>(n) : def;
}

bool Draft::get_bool(const std::string& key, bool def) const {
    const std::string v = get(key);
    if (v == "true" || v == "1" || v == "on" || v == "yes")
        return true;
    if (v == "false" || v == "0" || v == "off" || v == "no")
        return false;
    return def;
}

void Draft::set(const std::string& key, const std::string& value) {
    // Back to the saved value: no longer a change.
    if (value == s_.get(key, "\x01"))
        changes_.erase(key);
    else
        changes_[key] = value;
}

bool Draft::pending(const std::string& key) const { return changes_.count(key) != 0; }

bool Draft::any_pending() const { return !changes_.empty(); }

bool Draft::apply() {
    for (const auto& [k, v] : changes_) s_.set(k, v);
    changes_.clear();
    return s_.save();
}

// ---- options ---------------------------------------------------------------------------------

std::size_t choice_index(const std::vector<Choice>& choices, const std::string& value) {
    for (std::size_t i = 0; i < choices.size(); ++i)
        if (choices[i].value == value)
            return i;
    return 0;
}

std::string cycle(const std::vector<Choice>& choices, const std::string& value, int step) {
    if (choices.empty())
        return value;
    const long n = static_cast<long>(choices.size());
    long i = static_cast<long>(choice_index(choices, value)) + step;
    i = ((i % n) + n) % n;
    return choices[static_cast<std::size_t>(i)].value;
}

// ---- the game --------------------------------------------------------------------------------

GameInfo load_game_info(const std::filesystem::path& file) {
    GameInfo g;
    try {
        std::ifstream in(file, std::ios::binary);
        if (!in) throw std::runtime_error(str(file.filename()) + " is missing");
        const toml::table t = toml::parse(in);
        g.id = t["game"]["id"].value_or(std::string());
        g.prefer = t["game"]["prefer"].value_or(std::string());
        g.code_hash = std::strtoull(t["game"]["code_hash"].value_or(std::string()).c_str(), nullptr, 16);
        if (const toml::array* a = t["code"]["sections"].as_array())
            for (const auto& s : *a) g.sections.push_back(s.value_or(std::string()));
        if (!g.code_hash || g.sections.empty()) g.error = str(file.filename()) + " does not name its game";
    } catch (const std::exception& e) { g.error = e.what(); }
    return g;
}

// The translator's hash of an executable's code sections (translator/src/xbe.cpp), 0 when it is not one.
static std::uint64_t code_hash(const std::vector<std::uint8_t>& f, const std::vector<std::string>& wanted) {
    auto rd = [&](std::size_t at) -> std::uint32_t { std::uint32_t v = 0; if (at + 4 <= f.size()) std::memcpy(&v, &f[at], 4); return v; };
    if (f.size() < 0x178 || std::memcmp(f.data(), "XBEH", 4) != 0) return 0;
    const std::uint32_t base = rd(0x104), count = rd(0x11C), headers = rd(0x120) - base;
    std::uint64_t h = 0xcbf29ce484222325ull;
    for (std::uint32_t i = 0; i < count && i < 256; ++i) {
        const std::size_t s = std::size_t(headers) + i * 56;
        const std::uint32_t vsize = rd(s + 8), raw = rd(s + 12), raw_size = rd(s + 16), name = rd(s + 20) - base;
        std::string n;
        for (std::size_t c = name; c < f.size() && f[c] && n.size() < 64; ++c) n += char(f[c]);
        if (std::find(wanted.begin(), wanted.end(), n) == wanted.end()) continue;
        const std::uint32_t size = std::min(vsize, raw_size);
        if (std::uint64_t(raw) + size > f.size()) return 0;
        for (std::uint32_t b = 0; b < size; ++b) h = (h ^ f[raw + b]) * 0x100000001b3ull;
    }
    return h;
}

DiscCheck check_disc(const std::string& image, const GameInfo& game, std::vector<std::uint8_t>* program) {
    DiscCheck c;
    c.path = image;
    std::string err;
    const auto disc = open_disc(image, &err);
    if (!disc) {
        c.status = DiscStatus::Unreadable;
        c.detail = err.empty() ? "That file can't be read." : err;
        return c;
    }
    c.status = DiscStatus::WrongGame;
    for (const auto& e : disc->root.children) {
        if (e.dir || e.name.size() < 4 || SDL_strcasecmp(e.name.c_str() + e.name.size() - 4, ".xbe") != 0) continue;
        std::vector<std::uint8_t> f;
        if (!disc->read_file(e.name, &f) || code_hash(f, game.sections) != game.code_hash) continue;
        const bool best = !game.prefer.empty() && std::search(f.begin(), f.end(), game.prefer.begin(), game.prefer.end()) != f.end();
        if (c.status == DiscStatus::Verified && !best) continue;
        c.status = DiscStatus::Verified;
        c.xbe = e.name;
        if (program) *program = std::move(f);
        if (best) break;
    }
    return c;
}

// ---- texture packs ---------------------------------------------------------------------------

bool texture_pack_on(const std::string& v) { return !(v == "off" || v == "none" || v == "false"); }

std::filesystem::path texture_pack_dir(const std::string& v, const std::filesystem::path& config_dir) {
    if (!texture_pack_on(v) || v.empty())
        return config_dir / "textures";
    return from_u8(v);
}

// ---- mods ------------------------------------------------------------------------------------

std::vector<std::string> split_list(const std::string& s) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (at <= s.size()) {
        std::size_t comma = s.find(',', at);
        if (comma == std::string::npos)
            comma = s.size();
        std::string item = s.substr(at, comma - at);
        const auto b = item.find_first_not_of(" \t");
        const auto e = item.find_last_not_of(" \t");
        if (b != std::string::npos)
            out.push_back(item.substr(b, e - b + 1));
        at = comma + 1;
    }
    return out;
}

std::vector<ModEntry> list_mods(const std::filesystem::path& mods_dir, const std::string& setting) {
    std::vector<std::string> folders;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(mods_dir, ec), end; !ec && it != end;
         it.increment(ec)) {
        std::error_code ec2;
        if (it->is_directory(ec2))
            folders.push_back(str(it->path().filename()));
    }
    std::sort(folders.begin(), folders.end());
    std::vector<ModEntry> out;
    for (const auto& name : split_list(setting)) {
        const bool exists = std::find(folders.begin(), folders.end(), name) != folders.end();
        const bool dup = std::any_of(out.begin(), out.end(),
                                     [&](const ModEntry& m) { return m.name == name; });
        if (exists && !dup)
            out.push_back({name, true});
    }
    for (const auto& name : folders)
        if (std::none_of(out.begin(), out.end(), [&](const ModEntry& m) { return m.name == name; }))
            out.push_back({name, false});
    return out;
}

std::string mods_setting(const std::vector<ModEntry>& mods) {
    std::string out;
    for (const auto& m : mods) {
        if (!m.enabled)
            continue;
        if (!out.empty())
            out += ",";
        out += m.name;
    }
    return out;
}

}  // namespace duke::app
