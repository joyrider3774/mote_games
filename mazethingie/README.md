# Mazethingie for Mote

A port of [Mazethingie Embedded](https://github.com/joyrider3774/mazethingie_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Mazethingie is a maze generator / game. I initially developed it to learn how to generate mazes
for the levels in Waternet.

## Features
- Every maze is generated on the spot, no two are the same
- Maze width and height can be set from 10 up to 30 rooms
- The maze size can also be changed while playing, which generates a new maze
- Saves the chosen maze size

## Playing the game
You are the little box, always starting in the lower right corner of the maze, and you need to
try and reach the exit in the top left of the mazes you generated.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad up / down | Select menu, move player |
| D-pad left / right | Change maze width / height in the menu, move player |
| A | Confirm in menu, back to the title screen after solving a maze |
| B | Back to the title screen |
| (Hold) A + D-pad | Increase or decrease the maze width & height while playing |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/mazethingie              # build for the PC and start the emulator
mote build path/to/mazethingie --device   # also build build/Mazethingie.mote for the Thumby Color
mote push path/to/mazethingie --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/mazethingie.mp4](video/mazethingie.mp4) shows a 30x30 maze being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/mazethingie-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
  The game's own `Game.cpp` (the in game state) is `src/Gameplay.c` here: on a case insensitive
  file system `Game.c` and `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.

## Credits
Mazethingie was created by Willems Davy.

## License
See [LICENSE](LICENSE).
