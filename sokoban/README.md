# Sokoban for Mote

A port of [Sokoban Embedded](https://github.com/joyrider3774/sokoban_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Sokoban is a remake of the classic sokoban game. You as the player need to push boxes to specific
locations in the level. Once all boxes are pushed to the correct spots the level is finished.

## Features
- 24 built in level packs, made from ascii (.sok) level sets
- Max 25x16 level size, levels that are too big are left out
- Undo system for the last 25 moves
- 2 skins to choose from (default and black & white)
- Sound can be switched on or off
- Free view mode to look around levels that are bigger than the screen
- Progress per level pack, the options and the chosen skin are saved

## Playing the game
Sokoban starts at a main menu, where you choose the level pack you wish to play with left and
right when the level pack name is selected (it is between "<>" signs). If you are new to Sokoban,
play the "SokWhole" level pack first since its levels are not so hard to solve. When a level pack
is loaded the level selector shows up, where you pick the level you wish to play if it has been
unlocked yet. Solving the last unlocked level unlocks the next one.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Select menus, options, level packs or levels. Move the player in game, pan around the level in free view |
| A | Confirm in menus, level selector and questions asked. Hold it in game to undo moves |
| B | Back in options and level selector, ask to quit to the level selector in game, leave free view |
| Left bumper | Ask to restart the level |
| Right bumper | Enter or leave free view |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K`, B is `,` or `J`, the left
bumper is Left Shift and the right bumper is Space.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/sokoban              # build for the PC and start the emulator
mote build path/to/sokoban --device   # also build build/Sokoban.mote for the Thumby Color
mote push path/to/sokoban --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art and levels
The skin images and level packs are kept in `assets/.original/`; the Python tools in `tools/` turn
them into the headers in `src/`. See [tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
  The game's own `Game.cpp` (the in game state) is `src/Gameplay.c` here: on a case insensitive
  file system `Game.c` and `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The level packs (`src/Levelpacks.h`) and the art (`src/images2`) are const data, so they stay
  in the module's flash.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.

## Credits
Game is an adaptation from the gp2x version i (willems davy, aka joyrider3774) initially made many years ago

## License
See [LICENSE](LICENSE).
