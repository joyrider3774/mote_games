# Formula 1 Game & Watch for Mote

A port of [Formula 1 Game & Watch Embedded](https://github.com/joyrider3774/formula1_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Formula 1 Game & Watch is a small, fictive formula 1 game & watch style LCD game with high score
keeping. The game was first made over a decade ago for a small retro game competition, after which
it was ported to the gp2x. This version is based on the gp2x version, with high scores added.

## Features
- Game & Watch style LCD racing in full colour (the default skin, RGB565)
- The high score is saved

## Playing the game
The aim of the game is to avoid hitting the other traffic coming down the screen, by moving your
car at the bottom left or right.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad left | Move the car left |
| D-pad right or B | Move the car right |
| Any button | Start a new game at the start or game over screen |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K`, B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/formula1              # build for the PC and start the emulator
mote build path/to/formula1 --device   # also build build/Formula1.mote for the Thumby Color
mote push path/to/formula1 --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/formula1.mp4](video/formula1.mp4) shows a while of driving, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/formula1-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.
  Mote needs its module to be `src/game.c`, which is the name the game's own `game.cpp` had, so
  that one became `src/Gameplay.c` (its header is still `game.h`).
- Only the default skin's RGB565 pictures (`src/images/default`) are built in, as on the Thumby
  Color's own build; the four bit and one bit picture code is there but not used.

## Regenerating the art
The headers in `src/images/default` are generated from the PNGs in `assets/.original/skins` by
`python tools/convert_skins.py` (Python 3 + Pillow); see [tools/README.md](tools/README.md).

## Credits
- Graphics are made by me willems davy aka joyrider3774 using gimp
- Thanks to Roman for sending me an [espboy](https://www.espboy.com/)

## License
See [LICENSE](LICENSE).
