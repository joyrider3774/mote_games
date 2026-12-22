# Znax for Mote

A port of [Znax Embedded](https://github.com/joyrider3774/znax_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Select the 4 blocks of the same colour at the corners of a rectangle, as big as you can. All the
blocks in that rectangle are erased and replaced by new ones. Keep doing this until the time runs
out and try to get the highest score you can.

## Game modes
- Fixed Timer: you get no extra time for clearing blocks, only points, so you try to get the
  highest score in the time given
- Relative Timer: clearing blocks gives you points and extra time as well, so you try to keep
  gaining time to play longer and score higher

## Features
- High scores per game mode, saved
- Shorter games than the original gp2x game
- In the Relative Timer mode you gain less time for clearing blocks than in the original gp2x
  game, which prevents endless games

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Select in the menus. In game: move the cursor |
| A | Confirm in the menus. In game: select a block |
| B | Back in the menus, the game type selector and the game |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/znax              # build for the PC and start the emulator
mote build path/to/znax --device   # also build build/Znax.mote for the Thumby Color
mote push path/to/znax --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/znax.mp4](video/znax.mp4) shows a few rectangles being made, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/znax-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot (328 bytes, the high scores).
- The game draws into that screen buffer, which is kept from one frame to the next, so the band
  renderer (`src/bandrender.c`) that the devices without a screen buffer use is not built in.
- The game is built with its full colour default skin (`src/images/default`), the same as the
  Thumby Color's own build.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.

## Credits
Game Remake Created by Willems Davy, Original game by Nick Kouvaris. The original flash game is still available on [wayback machine](https://web.archive.org/web/20090220141735/http://lightforce.freestuff.gr/znax.php)

### Graphics
All Graphics were made by Willems Davy initially for the gp2x version in jasc paint shop pro 7. The graphics have been adapted for the espboy handheld resolution using gimp.

## Regenerating the art
The headers in `src/images/default` are generated from the PNGs in `assets/.original/skins` by
`python tools/convert_skins.py` (Python 3 + Pillow); see [tools/README.md](tools/README.md).

## License
See [LICENSE](LICENSE).
