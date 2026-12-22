# Waternet for Mote

A port of [Waternet Embedded](https://github.com/joyrider3774/waternet_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Waternet is a puzzle game first written for old consoles and handhelds like the Game Boy (Color),
Game Gear, Master System, Analogue Pocket and Mega Duck.

## Features
- 3 game modes (Rotate, Slide, RoSlid)
- 5 difficulties per game mode (very easy, easy, normal, hard, very hard)
- 25 levels per difficulty
- Unlimited random levels mode, per game mode
- 4 skins to choose from (default, black & white, viaduct and sonic)
- Help screens for every game mode
- Music and sound can be switched on or off
- Autosaves progress, options and the chosen skin

## Playing the Game
The aim of the game, in any game mode, is always to connect all pipes so that water can flow
through them from the water point source. How you do that depends on the game mode, and the help
section in the main menu explains the rules of each one. There are 375 levels, spread over 3 game
modes each with 5 difficulties, and a random difficulty that generates never ending, random levels
for the game mode you chose.

### Rotate Mode
Connect all the pipes by pressing A on a pipe, which rotates that single pipe.

### Slide Mode
Connect all the pipes by pressing A on the arrows of a row or column. The row or column moves all
its pipes in the direction the arrow points at.

### RoSlid Mode
Slide mode and Rotate mode together: A on an arrow slides the row or column, A on a pipe rotates
the pipe.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Select menus, options or levels to play, in random mode left or right creates a new level. While playing, move the selector around |
| A | Confirm in a menu and the level selector, rotate or slide while playing, continue to the next level when a level is solved |
| B | Back in a menu and the level selector. While playing, pause the game (A resumes, B quits to the level selector). Hold it when a level is solved to see the solved level |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/waternet              # build for the PC and start the emulator
mote build path/to/waternet --device   # also build build/Waternet.mote for the Thumby Color
mote push path/to/waternet --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art
The image headers in `src/images/` are generated from `assets/.original/` by the Python scripts in
`tools/`. See [tools/README.md](tools/README.md) for which script makes which file and how to run
them.

## Gameplay video
[video/waternet.mp4](video/waternet.mp4) shows level 1 of Rotate on Very Easy being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/waternet-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.
- The original's `game.cpp` (the level being played) is `src/Gameplay.c` here, with its header
  still `src/game.h`: Mote needs `src/game.c` for the module, and on Windows' case insensitive
  file system the two names would be the same file.
- Every skin is built in, as on the Thumby Color's own build. The game draws into a screen buffer
  that is kept from frame to frame, so the band renderer (`src/bandrender.c`) the original uses
  on devices without a buffer is not built in.

## Credits
The Game Concept is based on net and netslide games from the [simon tatham's puzzle collections](https://www.chiark.greenend.org.uk/~sgtatham/puzzles/)
The viaduct skin is based on the "FP_Aquaeduct" skin from the gp2x colored version created by Fusion Power
The sonic skin is based on the "FP_Brixx" skin from the gp2x colored version, which was a small tribute to Sonic 2 "Emerald Hill" Stage and also created by Fusion Power

## License
See [LICENSE](LICENSE).
