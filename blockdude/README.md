# Blockdude for Mote

A port of [Blockdude Embedded](https://github.com/joyrider3774/blockdude_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Blockdude is a remake of the TI calculator game by Brandon Sterner and of the Blockman game
by Soleau Software. Move the player to the exit door by picking up blocks and placing them so
you can climb your way there.

## Features
- 21 levels from Blockman by Soleau Software and 4 levels by me, in 2 level packs
- 5 skins to choose from
- Sound can be switched on or off
- Free view mode, to look around levels that are bigger than the screen
- Progress per level pack, the options and the chosen skin are saved

## Playing the game
The aim of the game, in any level, is to move the player to the exit door. You need to make a
path to the door by picking up blocks and placing them on strategic spots so you can reach it.
The player automatically climbs onto a block or ground one step higher if you keep moving left or
right in front of it.

If the level is bigger than the screen can show, press the right bumper to enter free view and pan
around the level with the d-pad. Press B or the right bumper again to go back to the player.

After you solve a level, the next level of that level pack is unlocked.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Menus and level selector. In game: move left or right, up picks up or drops a block. In free view: pan around the level |
| A | Confirm. In game: pick up or drop a block |
| B | Back. In game: ask to quit to the level selector, or leave free view |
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
mote run path/to/blockdude              # build for the PC and start the emulator
mote build path/to/blockdude --device   # also build build/Blockdude.mote for the Thumby Color
mote push path/to/blockdude --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Regenerating the art and levels
The skin images and level packs are kept in `assets/.original/`; the Python tools in `tools/` turn
them into the headers in `src/`. See [tools/README.md](tools/README.md).

## Gameplay video
[video/blockdude.mp4](video/blockdude.mp4) shows level 1 being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/blockdude-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer
  and the drawing calls into it, the buttons, a square wave tone generator, the clock, a small
  heap for the game's `malloc`, and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C.

## Credits
The Blockdude game idea was created by Soleau Software for the dos blockman game and Brandon Sterner for the Ti Calculator based game. I don't know who invented the idea first.

The Game uses 21 levels from the Soleau Software blockman dos game. At The time i had created the gp2x version i had gotten approval to use these levels

The game has 5 skins using tilesets created by different people / games
- Default Skin: Based on a Remake of the flatskin made for the gp2x version by Fusion Power
- Tech Skin: Based on a skin made for the gp2x version by fusion power
- Ti Skin: Based on the assets from the Ti calculator game by brandon Sterner 
- Kenney skin: Based on the 1 bit platformer pack https://kenney-assets.itch.io/1-bit-platformer-pack - https://www.kenney.nl
- Flat Skin: Based on the flash game created by Klas Kroon and Kris Katiesen, i had gotten permission at the time of creating the gp2x version to use these assets

## License
See [LICENSE](LICENSE).
