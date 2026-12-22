# Blips for Mote

A port of [Blips Embedded](https://github.com/joyrider3774/blips_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Blips is a remake of the DOS game Bips by Bryant Brownell, a sokoban style puzzle game with
exploding dynamite and coins to collect.

## Features
- 4 level packs from the original Bips games with 69 levels (Bips, Bips Gold, Bips Platinum and
  Bips Gold 2 Players), all built in
- Adapted graphics over the original gp2x game
- 2 skins to choose from (default and black & white)
- Sound can be switched on or off
- Free view mode, to look around levels that are bigger than the screen
- Progress per level pack, the options and the chosen skin are saved

## Playing the game
The aim of the game is to collect all the dollar coins in a level. You make pathways to them by
pushing boxes around, or by blowing them up by pushing them into the dynamite.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Menus, options, level packs and the level selector. In game: move the player. In free view: pan around the level |
| A | Confirm in menus, the level selector and questions. In 2 player levels: switch between the players |
| B | Back in the options and the level selector. In game: ask to quit to the level selector, or leave free view |
| Left bumper | Ask to restart the level |
| Right bumper | Enter or leave free view |
| A + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K`, B is `,` or `J`, the left
bumper is Left Shift and the right bumper is Space.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/blips              # build for the PC and start the emulator
mote build path/to/blips --device   # also build build/Blips.mote for the Thumby Color
mote push path/to/blips --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art and levels
The skin images and level packs are kept in `assets/.original/`; the Python tools in `tools/` turn
them into the headers in `src/`. See [tools/README.md](tools/README.md).

## Gameplay video
[video/blips.mp4](video/blips.mp4) shows level 1 of the first pack being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/blips-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.
  Mote needs its module to be `src/game.c`, and Windows does not tell `game.c` from the game's
  own `Game.cpp`, so that one became `src/Gameplay.c`.

## Credits
Game is a remake of dos bips game made by Bryant Brownell and based on the gp2x version i initially made

### Level authors
- Bryant Brownell
- Landon Brownell
- Caryn Brownell
- The PocoMan Team

### Graphics
- dollar coin - [kenney game assets all in 1](https://kenney.itch.io/kenney-game-assets) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- wall: [1001.com](https://opengameart.org/content/sokoban-pack) - [Attribution-ShareAlike 3.0 Unported](https://creativecommons.org/licenses/by-sa/3.0/)
- floor: [Kenney Sokoban tiles](https://opengameart.org/content/sokoban-100-tiles) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- player: [Kenney Sokoban tiles](https://opengameart.org/content/sokoban-100-tiles) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- box: [SpriteAttack boxes and crates](https://opengameart.org/content/boxes-and-crates-svg-and-pngs) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- dynamite: [GUI Icons by Rexard](https://www.gamedevmarket.net/asset/gui-icons-8656) - I Payed for this asset do not reuse !

## License
See [LICENSE](LICENSE).
