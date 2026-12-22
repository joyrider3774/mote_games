# Rubido for Mote

A port of [Rubido Embedded](https://github.com/joyrider3774/rubido_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Rubido is a little chinese checkers or solitaire game with four difficulties. Select a peg on the
board and jump over another peg to land on an empty spot: the peg you jumped over is removed from
the board. Play in such a way that only one peg remains on the board at the end. Depending on the
difficulty this has to be in the middle of the board or can be anywhere, and you can jump only
horizontally and vertically or diagonally as well.

## Difficulties
- Very Easy: jump vertically, horizontally and diagonally, the last peg can be anywhere
- Easy: jump vertically, horizontally and diagonally, the last peg must end in the middle
- Hard: jump vertically and horizontally only, the last peg can be anywhere
- Very Hard: jump vertically and horizontally only, the last peg must end in the middle

## Features
- Four difficulties
- Music and sound effects
- The best number of pegs left per difficulty is saved

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Up and down in the main menu, left and right in the difficulty screen. In game: move the peg selector |
| A | Confirm in the menu and the difficulty selector. In game: select the peg under the selector, or deselect it when a peg was already selected |
| B | Return to the title screen |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/rubido              # build for the PC and start the emulator
mote build path/to/rubido --device   # also build build/Rubido.mote for the Thumby Color
mote push path/to/rubido --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/rubido.mp4](video/rubido.mp4) shows the first 12 jumps of a game on Very Easy, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/rubido-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The game is built with its full colour default skin (`src/images/default`), the same as the
  Thumby Color's own build.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.

## Regenerating the art
The headers in `src/images/default` are generated from the PNGs in `assets/.original/skins` by
`python tools/convert_skins.py` (Python 3 + Pillow); see [tools/README.md](tools/README.md).

## Credits
- Graphics are made by me willems davy aka joyrider3774 using gimp
- Thanks to Roman for sending me an [espboy](https://www.espboy.com/)

## License
See [LICENSE](LICENSE).
