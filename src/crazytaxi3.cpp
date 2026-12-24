// Crazy Taxi 3: High Roller. What this port tells Dukebox, and the few places where the game itself is changed.
#include <dukebox/app.h>
#include <dukebox/gpu.h>

extern const unsigned char duke_port_icon[];
extern const unsigned duke_port_icon_size;

namespace {
using namespace duke;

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
    p.controls[input::LStickLeft] = "Steer left";
    p.controls[input::LStickRight] = "Steer right";
    p.controls[input::RT] = "Accelerate";
    p.controls[input::LT] = "Brake";
    p.controls[input::Start] = "Pause";
    p.icon = duke_port_icon;
    p.icon_size = duke_port_icon_size;
    return p;
}();

}  // namespace

int main(int argc, char** argv) { return app::main(argc, argv, port); }
