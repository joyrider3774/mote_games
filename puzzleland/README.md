# Puzzle Land for Mote

A port of [Puzzle Land Embedded](https://github.com/joyrider3774/puzzleland_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Puzzle Land is a remake of the Game Boy game Daedalian Opus, known as Puzzle Road in Japan. The
gameplay and the levels are the same, the graphics and the sounds are not. It is a tribute to a
game I spent endless hours playing as a child.

## Features
- 36 rooms
- Faithful Game Boy remake
- A password for every room, and a room selector that takes one back
- Sound can be switched on or off
- The options are saved and are back the way you left them the next time

## Playing the Game
Every room gives you a shape and a handful of pieces. The aim is to move the pieces into place so
that the shape is filled completely. Pick a piece up, move it, rotate it and flip it until it
fits, and drop it where it belongs. A room that is filled hands you the password of the next one,
so the game can be picked up again later from the title screen's password entry.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Select menus, options and rooms. While playing, move the hand around, and move the piece that is held |
| A | Confirm in a menu. While playing, pick the piece under the hand up, or drop the piece that is held |
| B | Back in a menu. While playing, HOLD it and press up to rotate the piece, left to flip it vertically and right to flip it horizontally |
| Left bumper | While playing, restart the room |
| Right bumper | Back to the title screen |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K`, B is `,` or `J`, the left
bumper is Left Shift and the right bumper is Space.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/puzzleland              # build for the PC and start the emulator
mote build path/to/puzzleland --device   # also build build/Puzzleland.mote for the Thumby Color
mote push path/to/puzzleland --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art and levels
The image and level headers in `src/` are generated from `assets/.original/` by the Python scripts
in `tools/`. See [tools/README.md](tools/README.md) for which script makes which file and how to run
them.

## Gameplay video
[video/puzzleland.mp4](video/puzzleland.mp4) shows room 1 being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/puzzleland-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.
- The original's `game.cpp` (the room being played) is `src/Gameplay.c` here, with its header
  still `src/game.h`: Mote needs `src/game.c` for the module, and on Windows' case insensitive
  file system the two names would be the same file.
- The game draws into a screen buffer that is kept from frame to frame, so the band renderer
  (`src/bandrender.c`) the original uses on devices without a buffer is not built in.

## Credits
Puzzle Land is a remake of Daedalian Opus for the Game Boy by Vic Tokai Inc., 1990

Yann R. Fernandez aka Ryf made the main character, the fairy, the shadow and the clouds

The rest of the graphics are made by me, Willems Davy aka joyrider3774, using gimp

## License
See [LICENSE](LICENSE).
