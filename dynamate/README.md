# Dynamate for Mote

A port of [Dynamate Embedded](https://github.com/joyrider3774/dynamate_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Dynamate is a puzzle game by Björn Kalzen and Jonas Norberg, first made for the Amiga in 1995: clear every level
of its coloured pieces by sending other pieces into them. It is the 128x128 version of my
[Playdate Dynamate](https://github.com/joyrider3774/dynamate_playdate), with the original's 30 levels on a field
that takes the whole screen.

## Features
- The original's 30 levels, each opening when the one before it is solved
- The fewest moves every level was solved in, saved
- The rules of the original's side panel on four pages that slide in, from the title screen, the game menu or straight from a level
- The level's name, moves and stones left slide in when it starts and after every move
- Two skins, picked in Options: the Gamebuino AKA version's colour pieces, and black & white ones like the Playdate version's
- Short sounds

## Playing the game
Clear the level of its coloured pieces. A piece blows up when another piece is moved into it the right way: green
into blue, blue into red, red into green, any of them into yellow, and black into anything. A movable piece (a ball
on its own) slides until it runs into something; a stuck one (in a grey ring) never moves. A piece that blows up
another keeps going, so one piece can clear a whole row.

The teleporters send a sliding piece to their twin, the one-way pieces only let it by in their direction, the turn
pieces turn it and the colour piece changes its colour. Sliding into a skull, out of the field or round in a loop
fails the level, and so do more than 200 moves.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Move the cursor, pick in the menus, change the level or the rules page |
| A + direction | Move the piece under the cursor that way |
| A | Confirm in the menus |
| B | Game menu in a level, back in the menus |
| A + B | The rules, straight from a level |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/dynamate              # build for the PC and start the emulator
mote build path/to/dynamate --device   # also build build/Dynamate.mote for the Thumby Color
mote push path/to/dynamate --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/dynamate.mp4](video/dynamate.mp4) shows the rules pages and the first three levels being solved, with sound,
at 512x512 (four times the game's 128x128). It was recorded from the embedded version's libretro build, which runs
the same game code.

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/dynamate-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
  The game's own `Game.cpp` (a level being played) is `src/Gameplay.c` here: on a case
  insensitive file system `Game.c` and `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer,
  the buttons, a square wave tone generator, the clock and saving through Mote's save slot.
- `src/dynamate_base.c` and `src/dynamate_levels.h` are the original's engine and levels by Björn Kalzen
  and Jonas Norberg, as the Playdate version has them.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C. Its
  `Gfx.c` puts every frame together from what the game says is on screen and only writes the 8x8
  tiles that changed into the screen buffer.
- `src/Sprites.c` is made by `tools/make_sprites.py` from the pictures in `assets/.original`
  (see [assets/README.md](assets/README.md)).

## Credits
- Dynamate was created by Björn Kalzen and Jonas Norberg, who made the Dynamate engine and the levels - [https://www.audjoo.com/old/software/dynamate/](https://www.audjoo.com/old/software/dynamate/)
- This 128x128 version, and the Playdate and GP2X versions it comes from, by Willems Davy (joyrider3774)
- The pieces are made from the Gamebuino AKA version's, a modified version of the graphics Flavor made for the GP32 version
- The black & white pieces follow the Playdate version's
- The font is the classic 5x7 GLCD font of Adafruit_GFX (BSD license)

## License
LGPL 2.1, see [LICENSE](LICENSE), the license of the Playdate version this one is based on.
