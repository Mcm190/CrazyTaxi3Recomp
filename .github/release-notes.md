Crazy Taxi 3: High Roller (original Xbox) as a native Windows and Linux program. No game code or data is included.

**You need your own dump of exactly this disc: Crazy Taxi 3: High Roller (USA) for the original Xbox, SE-004**, as an `.iso` or `.xiso` image, or a folder with the disc's files. Other regions and versions do not work; the launcher checks and tells you.

**New in 1.0.8**

- **New: "Unlock everything"**, under Cheats in the General options. It opens what the game otherwise unlocks for clearing Crazy X stages: all twelve cabbies in every city, the bike, the stroller and the carriage (press LT or RT while choosing a cabbie), Another Day, the maps, and every Crazy X stage. Nothing of this is written to your save, so switching it off brings everything back to how you left it. (#12)

**New in 1.0.7**

- **Fixed: the last digit of the clock in Crazy X stood alone towards the middle of the screen** in widescreen with the HUD at the edges, whenever there was a minute or more left. (#11)

**New in 1.0.6**

- **Fixed: the credits of the endings moved** between the left edge and the middle in widescreen, with the HUD at the edges. They stay at the left now, from the first line to the last. (#10)
- **Fixed: an ending could play without its music.** That happened when the game ended in the last seconds of a song, while the next one was already waiting. (#10)
- **Fixed: a crash with the message "Call to 000937F0, which is not translated"**, seen in the menus.

**New in 1.0.5**

- **5.1 surround sound**, the console's own mix, with the voices in the centre. It is used by itself when your sound device has six channels or more, and "Speakers" in the sound options picks it by hand. (#7)
- **Black boxes around the words on the loading and menu screens** on Intel graphics should be gone: the screen is now cleared in a way that leaves nothing behind. I don't have an Intel graphics card to check it on, so please tell me in #4.
- **The graphics card that stops responding** (#6): two things that Intel's driver may have tripped over are now done more carefully, one while drawing and one in handing the picture to DirectX 12. I couldn't make the crash happen here, so please tell me in #6 whether it still does.

![The sound options with the new choice of speakers](https://raw.githubusercontent.com/Mcm190/CrazyTaxi3Recomp/v1.0.5/docs/screenshots/options-sound.jpg)

**New in 1.0.4**

- **Smooth menus, letters and HUD.** The game drew them pixel by pixel for 640 x 480, which looked rough on anything finer. "Menu artwork: Original" in the graphics options brings the pixels back. (#4)
- **Louder music**, with a volume of its own in the sound options. The game itself plays it far below the engines; it now starts at 160 % of that, and 100 % is the console's level. (#4)
- **Fixed: a thin line at the top and left of the picture** at resolutions above 480p.
- **Less stutter on later starts**: what the game drew with before is made ready before it begins, behind a progress bar when that takes a while (after a new graphics driver, for example). It is now also remembered when the game crashes. The first session still has to compile things as they appear. (#4)
- When the graphics card stops responding (#6), `log.txt` now says more about it, among other things the driver's version.

**New in 1.0.3**

- **Fixed: a controller that was plugged in before the start worked in the launcher but not in the game.** (#5)
- **Fixed: heavy stutter in the intro and in every new scene the first time it is shown**, worst on slower PCs. The graphics driver compiled each new material while the game waited for it; that now happens in the background. (#4)

**New in 1.0.2**

- **Fixed: the game closed after a moment of black screen with an unchanged dump of the disc**, on Windows and Linux. The game asks the disc drive whether the disc is an original one, and got no answer. (#3)

**New in 1.0.1**

- **Fixed: on Windows the game closed about a second after starting**, with a black window and no message (code -1073741819, access violation), whatever the graphics card. (#1, #2)

Updating: the game is built from your disc once more. Your settings and saves stay.

- **Windows:** unzip `CrazyTaxi3Recomp-1.0.8-windows-x64.zip` and run `CrazyTaxi3Recomp.exe`.
- **Linux:** `chmod +x` the AppImage and run it.

Choose your disc image in the launcher. It builds the game from it once: about 15 seconds on a 16-thread PC, longer on slower ones. It needs a graphics card with Vulkan 1.3.

Press both sticks in (L3 + R3), or F1, in game for the PC options:

- 480p to 8K, windowed or fullscreen
- widescreen and ultrawide up to 32:9, with the HUD in the middle or at the edges
- 120 fps with blended in-between frames; on a PC that cannot keep up, the frame rate drops and the game keeps its speed
- 2x and 3x draw distance, and an FPS counter
- on Windows, display through Vulkan or DirectX 12
- keyboard, mouse and controller, every control can be changed
- a cheat that unlocks everything
- texture packs and mods as plain files

RecompLauncher setup is included.

**Known issues**

- The Windows version has been played by its developer in Wine and Proton only, not on a real Windows PC. If something goes wrong, `log.txt` and `setup.log` in the game's data folder (`%APPDATA%\Dukebox\crazytaxi3`) help to find out why.
- Testing so far was mostly scripted driving in all four modes. Not every Crazy X stage has been played.
- Mouse steering, texture packs, mods and displays faster than 60 Hz have not been tried on real hardware or with real packs yet.
- The game's flat menus and its films stay 4:3, with black at the sides.
