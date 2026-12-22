# Puztrix for Mote

A port of [Puztrix Embedded](https://github.com/joyrider3774/puztrix_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Puztrix is a remake of the Gravnic game from inside the NES Puzznic game.

## Features
- 80 levels of the original game
- High score saving
- Sound can be switched on or off
- The options are saved and are back the way you left them the next time

## Playing the game
In each level there are a number of blocks that need to be removed from the board. You do this
by moving all blocks at once in one of the four directions: any blocks of the same kind that end
up touching each other are removed. The level is done when all of the blocks are removed. Each
level has a maximum number of moves you can make, and you get 5 retries to complete the levels.
Once all retries have been used it is Game Over and you have to start a new game.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Select menus and options. While playing, move all blocks in that direction |
| A | Confirm in a menu. While playing, restart the level, which costs a retry |
| B | Back in a menu. While playing, go back to the title screen |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

The bumpers are not used by this game.

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/puztrix              # build for the PC and start the emulator
mote build path/to/puztrix --device   # also build build/Puztrix.mote for the Thumby Color
mote push path/to/puztrix --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art and levels
The image and level headers in `src/` are generated from `assets/.original/` by the Python scripts
in `tools/`. See [tools/README.md](tools/README.md) for which script makes which file and how to run
them.

## Gameplay video
[video/puztrix.mp4](video/puztrix.mp4) shows levels 1 to 3 being cleared, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/puztrix-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/Gameplay.c` is the game's own in-game screen, which was `game.cpp` in the original (its
  header is still `game.h`). It was renamed because `game.c` is the Mote module, and on a
  filesystem that ignores case (Windows) any other spelling of `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C. The
  board's classes became structs with functions (`CWorldParts_Move(WorldParts)` for what was
  `WorldParts->Move()`); the blocks (`CBox`) keep their virtual functions in a small table of
  function pointers, so they behave exactly as before.
- The screen buffer is kept from one frame to the next, so the game only paints the parts of
  the screen that changed (`PLATFORM_KEEPS_FRAME`), the way it does on the Game Boy Advance.

## Credits
Puztrix is a remake of the Gravnic game from inside the NES game Puzznic

The 80 levels are the original levels of Gravnic in Puzznic for the NES

The graphics are made by me, Willems Davy aka joyrider3774, using gimp

## License
See [LICENSE](LICENSE).
