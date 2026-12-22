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

### Adding level packs
Level packs are built into the game. To add one, put its `.sok` file in
`assets/.original/levelpacks`, run `python tools/convert_levelpacks.py` and build the game again.
The tool writes the pack into `src/Levelpacks.h` and also updates the pack table in
`src/CLevelPackFile.c` and the pack list and `MaxLevelPacks` in `src/Defines.h`, so nothing has to
be edited by hand. The saved progress takes 4 bytes per pack: the 128 bytes the game saves hold up
to 28 packs, and the build stops with an error if the packs no longer fit (raise
`PLATFORM_STORAGE_SIZE` in `src/Platform.h` then).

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

## Gameplay video
[video/sokoban.mp4](video/sokoban.mp4) shows level 1 of the 696_1 pack being solved, with sound, recorded in Mote
Studio's emulator and cropped to the Thumby Color's screen (512x512, twice its 128x128).

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/sokoban-guide.html`, see
[tools/README.md](tools/README.md).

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

### Graphics
- wall (adapted): [1001.com](https://opengameart.org/content/sokoban-pack) - [Attribution-ShareAlike 3.0 Unported](https://creativecommons.org/licenses/by-sa/3.0/)
- floor (adapted): [Kenney Sokoban tiles](https://opengameart.org/content/sokoban-100-tiles) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- player (adapted): [Kenney Sokoban tiles](https://opengameart.org/content/sokoban-100-tiles) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)
- box (adapted): [SpriteAttack boxes and crates](https://opengameart.org/content/boxes-and-crates-svg-and-pngs) - [CC0 1.0 Universal](https://creativecommons.org/publicdomain/zero/1.0/)

### Level (pack) Authors
The Game uses Levels created by different Authors almost all levelpacks are loaded through level set sok files. 

I used the sok files available for download on http://sokobano.de/en/levels.php as they contained the Authors as well as the title of the levels and comments in the files.
I implemented a parser for these levels so they can now be used with the game.

Back when i initially created the game for the gp2x i had my own format and this is still used when people create their own levels (inside the game). One such level pack that
is still available like this is the "pimpernel" level pack.

Below you can find all authors and details for the different .sok files that is supplied with this game.

#### 696.sok
- Author: Dries de Clercq

#### Minicosmos.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Microcosmos.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Nabokosmos.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Picokosmos.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Cosmopoly.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Myriocosmos.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### Cosmonotes.sok
- Author: Aymeric du Peloux
- Homepage:  https://aymericdupeloux.wixsite.com/sokoban

#### GRIGoRusha 2001.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### GRIGoRusha 2002.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### GRIGoRusha Remodel Club.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### GRIGoRusha Special.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### GRIGoRusha Star.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### GRIGoRusha Sun.sok
- Author: Evgeniy Grigoriev (GRIGoRusha)
- Homepage:  http://grigr.narod.ru/

#### SokEvo.sok
- Author: Lee J Haywood
- Homepage:  https://ljhaywood.uk/games/sokoban/

#### SokHard.sok
- Author: Lee J Haywood
- Homepage:  https://ljhaywood.uk/games/sokoban/

#### SokWhole.sok
- Author: Lee J Haywood
- Homepage:  https://ljhaywood.uk/games/sokoban/

#### LOMA.sok
- Author: Lee J Haywood
- Homepage:  https://ljhaywood.uk/games/sokoban/

#### Erim Sever Collection.sok
- Author: Erim Sever
- Homepage: https://web.archive.org/web/20191029215423/http://www.erimsever.com/e_sokoban.htm

## License
See [LICENSE](LICENSE).
