# Crazy Taxi 3 Recompiled 

A static recompilation of **Crazy Taxi 3: High Roller** (Sega, original Xbox, 2002) for Windows and Linux. The game's x86 code is translated to C and compiled for your PC, on your PC, from your own disc. Its graphics are drawn natively with Vulkan: there is no emulator, no emulated graphics chip and no JIT in it.

It is built with **[Dukebox](https://github.com/Mcm190/Dukebox), our own bespoke toolchain** for original Xbox games, written from scratch: the translator, the runtime, the Vulkan renderer, the sound, and the launcher with its menus. A copy is in [`dukebox/`](dukebox).

![The West Coast freeway at 21:9](docs/screenshots/freeway-21x9.jpg)

**No game code or data is in this repository or in any build of it.** You need your own dump of the disc. 

## The version you need

Exactly this one: **Crazy Taxi 3: High Roller (USA) for the original Xbox, SE-004**.

| | |
|---|---|
| System | original Xbox (not the Xbox 360, PC or arcade games) | 
| Region | USA / North America (NTSC-U) |
| Title ID | `SE-004` (`0x53450004`) |
| Program | built 2002-06-25 |
| SHA-1 of the game's program (`.xbe`) | `fa036543a52d63ccce5f88d785e80f6be8e81258` |
| Formats | a disc image, `.iso` or `.xiso`, or a folder with the disc's files |

European, Japanese and changed versions do not work. The launcher checks your disc and tells you if it is the wrong one.

## Download

Get the latest version from [Releases](../../releases/latest).

- **Windows:** unzip the `.zip` and run `CrazyTaxi3Recomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher, or drop it on the window. The game is built from it once: about 15 seconds on a 16-thread PC, longer on slower ones. You need a graphics card with Vulkan 1.3. Nothing else has to be installed.

![The launcher](docs/screenshots/launcher.jpg)

![The game being built from your disc](docs/screenshots/building.jpg)

## Screenshots

Ultrawide widens the view instead of stretching it. At 21:9:

![The West Coast at 21:9](docs/screenshots/west-coast-21x9.jpg)

![Glitter Oasis at 21:9](docs/screenshots/glitter-oasis-21x9.jpg)

![Small Apple at 21:9](docs/screenshots/small-apple-21x9.jpg)

![Crazy X at 21:9](docs/screenshots/crazy-x-21x9.jpg)

At 32:9, with the HUD out at the edges:

![Driving at 32:9 with the HUD at the edges](docs/screenshots/drive-32x9.jpg)

![Up the steps at 32:9](docs/screenshots/steps-32x9.jpg)

Pressing both sticks in (L3 + R3) opens the PC options at any time. Everything there counts at once:

![Graphics options over the game: resolution, aspect ratio, HUD, frame rate, draw distance](docs/screenshots/options-graphics.jpg)

The game's own demo, at 21:9:

![Over a bus](docs/screenshots/demo-jump.jpg)

![Under the freeway](docs/screenshots/demo-underpass.jpg)

![Three wheels in the air](docs/screenshots/demo-plate.jpg)

![Glitter Oasis at night](docs/screenshots/demo-oasis.jpg)

![Drifting](docs/screenshots/demo-drift.jpg)

Menus:

| | |
|---|---|
| ![Mode selection](docs/screenshots/mode-select.jpg) | ![Choosing Axel](docs/screenshots/cabbie.jpg) |
| ![Controls, for keyboard, mouse and controller](docs/screenshots/options-controls.jpg) | ![Sound options](docs/screenshots/options-sound.jpg) |

## Features

- Native game code and a native Vulkan renderer that takes the place of the game's Direct3D 8.
- Real resolutions: 480p (the original), 720p, 1080p, 1440p, 4K, 8K, or whatever the window has. Windowed or fullscreen.
- Aspect ratios: 4:3 (the original), 16:10, 16:9, 21:9, 32:9, or whatever the window has. The game's flat menus and its films stay 4:3.
- HUD in the middle, as on the console, or out at the edges.
- Menus, letters and HUD smoothed on finer pictures, or pixel by pixel as on the console.
- The console's 5.1 surround mix on sound devices with six channels or more, stereo on the others.
- Volume of the music apart from everything else.
- The game's own 60 fps, or 120 with blended in-between frames on faster displays. If your PC cannot keep up, the frame rate drops and the game keeps its speed.
- Draw distance: original, 2x or 3x. The demo and other scenes with sudden camera cuts keep the original.
- Controllers with rumble, keyboard, and mouse steering. Every control can be changed.
- A cheat that unlocks everything: all cabbies in every city, the bike, the stroller and the carriage, Another Day, the maps and every Crazy X stage. It is in the General options and leaves your save alone.
- Texture packs, and mods as plain files.
- On Windows, the picture can go to the screen through Vulkan or DirectX 12. The game is drawn with Vulkan either way; DirectX 12 adds a copy and a wait to every picture.
- For [RecompLauncher](recomplauncher.json): easy setup, with the settings above.

## Controls

| | Controller | Keyboard and mouse |
|---|---|---|
| Accelerate | RT | W, left mouse button |
| Brake | LT | S, right mouse button |
| Steer | left stick | A, D |
| Drive gear | B | left Shift |
| Reverse gear | A | Space |
| Crazy Hop | Y | Q |
| Pause | Start | Enter |
| **PC options** | **L3 + R3** | **F1 or Escape** |
| Fullscreen | | Alt+Enter or F11 |

## Known issues

- The Windows version has been played by its developer in Wine and Proton only, not on a real Windows PC. If something goes wrong, `log.txt` and `setup.log` in the game's data folder (`%APPDATA%\Dukebox\crazytaxi3`) help to find out why.
- Testing so far was mostly scripted driving in all four modes. Not every Crazy X stage has been played.
- Mouse steering, texture packs, mods and displays faster than 60 Hz have not been tried on real hardware or with real packs yet.
- On Intel HD Graphics 620 the graphics driver has stopped responding in Small Apple ([#6](https://github.com/Mcm190/CrazyTaxi3Recomp/issues/6)). 1.0.5 does two things more carefully that may have caused it, but nobody has tried it on that card yet.

## Building from source

You need CMake, Ninja, a C++20 compiler, `glslangValidator` or `glslc`, and the libraries SDL 3 needs to build.

```sh
dukebox/tools/fetch.sh linux
dukebox/tools/fetch.sh sdl          # not needed if your system has SDL 3
cmake -S . -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDUKE_ZIG_DIR="$PWD/build/zig" -DCMAKE_PREFIX_PATH="$PWD/build/linux-deps"
cmake --build build/linux
build/linux/CrazyTaxi3Recomp/CrazyTaxi3Recomp
```

For Windows, cross-compiled from Linux:

```sh
dukebox/tools/fetch.sh windows
cmake -S . -B build-win -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$PWD/dukebox/cmake/zig-windows.cmake"
cmake --build build-win
```

## How it works

| Folder | What |
|---|---|
| `src/` | the port: widescreen, HUD, draw distance, cheats |
| `config/` | the translator's configuration for this disc |
| `launcher/` | the launcher's colours and picture |
| `dukebox/` | the toolchain: translator, runtime, renderer, sound, input, launcher and menus |

On the first start, the translator turns the program on your disc into C, and the compiler that comes with this port (zig) makes a native library of it for your processor. The game's calls to Direct3D and DirectSound go to Dukebox's own renderer and mixer. Dukebox's [README](dukebox/README.md) has the details, and [how to port another game](dukebox/docs/porting.md).

## Credits

- **Sega** and **Hitmaker**: the original game.
- Dukebox stands on SDL 3, zig, Zydis, XbSymbolDatabase, volk, Vulkan Memory Allocator, FreeType, xxHash, toml++ and the Inter typeface. Licences: [dukebox/THIRD_PARTY_NOTICES.md](dukebox/THIRD_PARTY_NOTICES.md).

Licensed under the GPL, version 3 ([LICENSE](LICENSE)). Crazy Taxi is a trademark and copyright of Sega. This is an unofficial fan project, not affiliated with or endorsed by Sega or Microsoft. Screenshots are shown for identification only.
