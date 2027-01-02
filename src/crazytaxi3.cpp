// Crazy Taxi 3: High Roller. What this port tells Dukebox, and the few places where the game itself is changed.
#include <dukebox/app.h>
#include <dukebox/gpu.h>

#include <algorithm>
#include <cmath>

extern const unsigned char duke_port_icon[];
extern const unsigned duke_port_icon_size;

namespace {
using namespace duke;

// ---- the game's memory ----
constexpr u32 kLoader = 0x5E400, kSleep = 0xE0BB7, kLoaderWait = 0x5E745;
constexpr u32 kCityView = 0x2C100, kCityDistrict = 0x2C420, kPerspective = 0xA7700;
constexpr u32 kCityRange = 0x2219F4;      // float: how far away a piece may be
constexpr u32 kCityPieces = 0x2219F8;     // at most so many are drawn, the nearest ones
constexpr u32 kCityListed = 0x2219FC;     // pieces found so far
constexpr u32 kPreloadView = 0x2EE30, kPreloadPiece = 0x2EDB0;  // loads what a camera is about to see
constexpr u32 kCityListSize = 256, kCitySlots = 64;  // room in the list; pieces that fit in memory at a time
constexpr u32 kCitySin = 0x222E14, kCityCos = 0x222E1C;  // the angle between straight ahead and the edge of the view
constexpr u32 kMode = 0x2BA690, kState = 0x2BA694;  // 1: playing a city or a Crazy X stage; what of it is on
constexpr u32 kEndingState = 13;
constexpr u32 kStartEnding = 0x24E00;
constexpr u32 kMusic = 0x228718;          // the first of two players for the music: a pointer
constexpr u32 kMusicPaused = 0x72;        // byte in it
constexpr u32 kOpenStages = 0x5F3A0;      // ecx: the Crazy X menu, with a list of the stages
constexpr u32 kStageList = 0x34;          // in it: pointer to five bytes for each stage
constexpr u32 kStages = 25, kStageSize = 5, kStageCleared = 4;
constexpr u32 kRewards = 0x2C2B3C;        // 0 to 4: how many of the rows of stages are cleared, which opens everything else
constexpr u32 kLensFov = 0x103470;        // in the graphics object: radians, for its visibility tests

std::atomic<int> draw_distance{1};
std::atomic<bool> unlock_all{false};
std::atomic<bool> loaded{false};
float city_range;  // the game's own
int own_view;      // frames in which the city is drawn no farther than on the console

float widening() { return std::max(1.0f, gpu::picture_shape.load() * 0.75f); }

// ---- the HUD on a wide picture ----
constexpr u32 kHud = 0x56820, kHudMoney = 0x556B0, kHudGear = 0x528D0, kDrawImages = 0xAC3C0;
constexpr u32 kCards = 0x2BB5C4, kDigits = 0x2BB5F4, kLetters = 0x2BB5B8;  // image queues: pointers to them
bool driving;       // the HUD is part of this frame
u32 images;         // the queue being drawn
float line_end, line_top;  // of the line of text so far
int line_place;            // and where it goes, all of it

int place_image(float left, float top, float right, float bottom) {
    if (!driving || !images) return -1;
    // The credits scroll up at the left, over a replay that has no HUD: all of them go there, whatever their height.
    if (r32(kMode) == 1 && r32(kState) == kEndingState) return images == r32(kLetters) || right - left < 400 ? gpu::kPlaceLeft : -1;
    if (images == r32(kDigits)) return right <= 290 && bottom <= 140 ? gpu::kPlaceLeft : -1;          // the time; 10'00"00 in Crazy X ends at 272
    if (images == r32(kCards)) return right <= 200 && right - left < 200 ? gpu::kPlaceLeft : -1;       // where to go
    if (images == r32(kLetters)) {  // letter by letter
        if (std::abs(left - line_end) >= 8 || std::abs(top - line_top) >= 2) {
            line_place = left < 80 && top > 255 && bottom < 310 ? gpu::kPlaceLeft   // the name of where to go
                         : left >= 400 && bottom <= 140         ? gpu::kPlaceRight  // the score in Crazy X
                                                                : -1;
        }
        line_end = right; line_top = top;
        return line_place;
    }
    return -1;
}

void start_hud() {
    hook(kHud, [](DukeCtx* c) { driving = true; original(kHud)(c); });
    for (const u32 f : {kHudMoney, kHudGear})
        hook(f, [f](DukeCtx* c) { gpu::hud_place = gpu::kPlaceRight; original(f)(c); gpu::hud_place = -1; });
    hook(kDrawImages, [](DukeCtx* c) { images = c->r[DUKE_ECX]; line_end = -100; original(kDrawImages)(c); images = 0; });
    gpu::hud_place_box = place_image;
    gpu::on_frame = [](DukeCtx*, u64) { driving = false; if (own_view > 0) own_view--; };
}

void start(const app::Settings&) {
    start_hud();

    // The game starts a thread that loads the menus, cities' lists and sounds, then sleeps for twelve seconds and
    // hopes that was enough. Wait for the thread instead.
    hook(kLoader, [](DukeCtx* c) { original(kLoader)(c); loaded = true; });
    hook(kSleep, [](DukeCtx* c) {
        if (r32(c->r[DUKE_ESP]) != kLoaderWait) { original(kSleep)(c); return; }
        while (!loaded) sleep_until(now_ns() + 5000000);
        ret(c, 0, 1);
    });

    // Two players take turns with the music of a city; the next song waits in the idle one, paused, for the last seconds of
    // the one before. A game that ended just then left the first player paused, and the ending played its song in silence.
    hook(kStartEnding, [](DukeCtx* c) {
        if (const u32 player = r32(kMusic)) wr<u8>(player + kMusicPaused, 0);
        original(kStartEnding)(c);
    });

    // Everything the game has to unlock follows from which Crazy X stages are cleared. It works that out from the records
    // in the save when it starts, and looks at it again whenever the menu opens. Say here that all are, and leave the
    // records alone. (The game has a cheat of its own that writes them, for a controller in the fourth port.)
    hook(kOpenStages, [](DukeCtx* c) {
        if (unlock_all) {
            const u32 stages = r32(c->r[DUKE_ECX] + kStageList);
            for (u32 i = 0; i < kStages; i++) wr<u8>(stages + i * kStageSize + kStageCleared, 1);
            w32(kRewards, 4);
        }
        original(kOpenStages)(c);
    });

    // The city: pieces nearer than a range, within an angle, and of those the nearest few. A wider picture needs a
    // larger angle and more pieces; a longer draw distance needs a longer range and more pieces.
    hook(kCityView, [](DukeCtx* c) {
        original(kCityView)(c);
        const float wide = widening();
        // Pieces come from the disc one by one. Before a camera jumps, the game loads what it will see into slots that
        // it knows to be free, so there the distant pieces have to go.
        const int far = own_view > 0 ? 1 : draw_distance.load();
        city_range = rd<float>(kCityRange);
        if (far > 1) wr(kCityRange, city_range * float(far));
        if (far > 1 || wide > 1) w32(kCityPieces, std::min(u32(float(r32(kCityPieces)) * wide * float(far)), kCitySlots - 6));
        if (wide > 1) {
            const float a = std::min(std::atan2(rd<float>(kCitySin), rd<float>(kCityCos) / wide) + 0.03f, 1.5f);
            wr(kCitySin, std::sin(a));
            wr(kCityCos, std::cos(a));
        }
    });
    for (const u32 f : {kPreloadView, kPreloadPiece}) hook(f, [f](DukeCtx* c) { own_view = 20 * 60; original(f)(c); });
    hook(kCityDistrict, [](DukeCtx* c) {
        // (district, lists, …): the list's pieces that pass are added to one of 256 entries, which the game knows
        // to be enough for its own range.
        u32 n = 0;
        for (u32 at = r32(arg(c, 1) + 4 * arg(c, 0)); r32(at) != ~0u && n < 1000; at += 4) n++;
        const float range = rd<float>(kCityRange);
        const bool full = r32(kCityListed) + n > kCityListSize;
        if (full) wr(kCityRange, city_range);
        original(kCityDistrict)(c);
        if (full) wr(kCityRange, range);
    });
    hook(kPerspective, [](DukeCtx* c) {
        // The visibility test for things in the city compares the angle to them with the whole vertical field of
        // view, which covers pictures up to about 21:9.
        const u32 lens = c->r[DUKE_ECX] + kLensFov;
        const float fov = rd<float>(c->r[DUKE_ESP] + 4) * 3.14159265f / 180;
        if (draw_distance > 1) wr(c->r[DUKE_ESP] + 16, rd<float>(c->r[DUKE_ESP] + 16) * float(draw_distance.load()));
        original(kPerspective)(c);
        if (widening() > 1) wr(lens, std::max(rd<float>(lens), std::atan(std::tan(fov / 2) * gpu::picture_shape.load()) * 1.03f));
    });
}
void apply(const app::Settings& s) {
    draw_distance = std::clamp(s.get_int("draw_distance", 1), 1, 3);
    unlock_all = s.get_bool("unlock_all", false);
}

const app::PortInfo port = [] {
    app::PortInfo p;
    p.id = "crazytaxi3";
    p.title = "Crazy Taxi 3";
    p.window = "Crazy Taxi 3: High Roller";
    p.version = PORT_VERSION;
    p.disc_name = "Crazy Taxi 3: High Roller (USA) for the original Xbox";
    p.homepage = "https://github.com/Mcm190/CrazyTaxi3Recomp#readme";
    p.players = 1;
    p.mouse_steering = true;
    p.draw_distance = true;
    p.hud_edges = true;
    p.music_volume = 160;  // the game itself keeps it far below the engines, even with its own setting at the top
    p.cheats = {{"unlock_all", "Unlock everything", 
                 "All twelve cabbies in every city, the bike, the stroller and the carriage (press LT or RT while choosing a cabbie), Another Day, the maps, and every Crazy X stage.\n\n"
                 "Nothing of this is written to your save. To switch it on while playing, go back to the title screen once; off counts from the next start of the game."}};
    p.start = start;
    p.apply = apply;
    p.controls[input::LStickLeft] = "Steer left";
    p.controls[input::LStickRight] = "Steer right";
    p.controls[input::RT] = "Accelerate";
    p.controls[input::LT] = "Brake";
    p.controls[input::A] = "Reverse gear";
    p.controls[input::B] = "Drive gear";
    p.controls[input::Y] = "Crazy Hop";
    p.controls[input::Start] = "Pause";
    p.icon = duke_port_icon;
    p.icon_size = duke_port_icon_size;
    return p;
}();

}  // namespace

int main(int argc, char** argv) { return app::main(argc, argv, port); }
