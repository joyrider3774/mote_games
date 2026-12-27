# Worm for Mote

A port of [Worm Embedded](https://github.com/joyrider3774/worm_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Worm is a remake of the classic copter / worm game: hold a button to climb, let go to fall, and fly
as far as you can through a cave that never ends. It is the 128x128 version of my
[SDL3 Worm](https://github.com/joyrider3774/worm), with the same five game modes and fixed levels.

## Features
- Five game modes, each with its own high scores
- 23 fixed levels that are the same cave every time, each keeping its own high score per mode
- Rnd1 picks one of the 23 levels at random, Rnd2 a random level above them that shares one high score
- High score saving and loading
- Sound

## Playing the game
Hold A to make the worm climb and let go to let it fall: it keeps the speed it had, so it is steered
with short presses rather than by holding. Don't touch the walls of the cave or the blocks in it.
Every slice of cave you pass is a point.

## Game modes
- **A**: the cave narrows, blocks to fly around, a constant slower speed
- **B**: the cave keeps its size, no blocks, the speed goes up
- **C**: the cave keeps its size, fewer blocks, the speed goes up
- **D**: the cave narrows, no blocks, the speed goes up
- **E**: collect the yellow squares, missing one ends the game; the cave keeps its size and the speed stays the same

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| A | Start a game, hold to climb |
| D-pad left / right | Choose the game mode on the title screen |
| D-pad up / down | Choose the level on the title screen |
| B | Back to the title screen |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/worm              # build for the PC and start the emulator
mote build path/to/worm --device   # also build build/Worm.mote for the Thumby Color
mote push path/to/worm --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/worm.mp4](video/worm.mp4) shows a bot flying a game of mode A (blocks, a narrowing cave) and one of
mode B (speeding up), with sound, recorded in Mote Studio's emulator and cropped to the Thumby Color's
screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/worm-guide.html`, see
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
Worm was created by Willems Davy. The game was made possible after watching this youtube movie: [https://www.youtube.com/watch?v=W-3okcjOFnY](https://www.youtube.com/watch?v=W-3okcjOFnY)

## License
See [LICENSE](LICENSE).
