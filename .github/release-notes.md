Crazy Taxi 3: High Roller (original Xbox) as a native Windows and Linux program. No game code or data is included.

**You need your own dump of exactly this disc: Crazy Taxi 3: High Roller (USA) for the original Xbox, SE-004**, as an `.iso` or `.xiso` image, or a folder with the disc's files. Other regions and versions do not work; the launcher checks and tells you.

- **Windows:** unzip `CrazyTaxi3Recomp-1.0.0-windows-x64.zip` and run `CrazyTaxi3Recomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher. It builds the game from it once: about 15 seconds on a 16-thread PC, longer on slower ones. It needs a graphics card with Vulkan 1.3.

Press both sticks in (L3 + R3), or F1, in game for the PC options:

- 480p to 8K, windowed or fullscreen
- widescreen and ultrawide up to 32:9, with the HUD in the middle or at the edges
- 120 fps with blended in-between frames; on a PC that cannot keep up, the frame rate drops and the game keeps its speed
- 2x and 3x draw distance, and an FPS counter
- on Windows, display through Vulkan or DirectX 12
- keyboard, mouse and controller, every control can be changed
- texture packs and mods as plain files

RecompLauncher setup is included.

**Known issues**

- The Windows version has been played in Proton (Vulkan and DirectX 12), but not on a real Windows PC yet. If setup fails, `setup.log` in the game's data folder says why.
- Testing so far was mostly scripted driving in all four modes. Not every Crazy X stage has been played.
- Rumble, mouse steering, texture packs, mods and displays faster than 60 Hz have not been tried on real hardware or with real packs yet.
- The game's flat menus and its films stay 4:3, with black at the sides.
