# Mote games for Thumby Color

Ports of my embedded game series to [Mote](https://github.com/austinio7116/mote), the native
game engine and console OS for the TinyCircuits Thumby Color. Each folder is one Mote game
project and builds for Mote only.

## Games

Each game below is a folder of this repository. The screenshots show the title screen and the
game itself, at twice the Thumby Color's 128x128. The pictures are kept in `docs/img/gallery/` with
the names and sizes Mote's gallery uses (`<id>-1.png`, `<id>-2.png` at 128x128 and a 120x120
`<id>-icon.png`), next to a player's guide per game, `docs/<id>-guide.html` (written by the game's own
`tools/gen_guide.py`, with the pictures embedded so the page stands alone), so both can be copied into the Mote repository's `docs/` as they are when a
game is submitted.

### Blips

Sokoban with dynamite: push boxes and blow them up to reach every coin. 69 levels from the Bips games, 2 skins, saved progress.

<img src="docs/img/gallery/blips-1.png" alt="Blips title screen" width="256"> <img src="docs/img/gallery/blips-2.png" alt="Blips in game" width="256">

- Folder: [blips](blips)
- README: [blips/README.md](blips/README.md)
- Guide: [docs/blips-guide.html](docs/blips-guide.html)
- Video: [blips/video/blips.mp4](blips/video/blips.mp4)
- Original: [blips_embedded](https://github.com/joyrider3774/blips_embedded)

### Blockdude

Pick up blocks and stack them to climb your way to the exit door. 25 levels in 2 packs, 5 skins, free view, saved progress.

<img src="docs/img/gallery/blockdude-1.png" alt="Blockdude title screen" width="256"> <img src="docs/img/gallery/blockdude-2.png" alt="Blockdude in game" width="256">

- Folder: [blockdude](blockdude)
- README: [blockdude/README.md](blockdude/README.md)
- Guide: [docs/blockdude-guide.html](docs/blockdude-guide.html)
- Video: [blockdude/video/blockdude.mp4](blockdude/video/blockdude.mp4)
- Original: [blockdude_embedded](https://github.com/joyrider3774/blockdude_embedded)

### Checkers

The classic board game against the computer: eight variants of the rules (English, Russian, Brazilian, Pool, Spanish, Czech, Thai and German draughts), giveaway on top of any of them, four difficulties, a jump heuristic (the computer also weighs which pieces can take or move), and the games won, lost and drawn at every difficulty saved.

<img src="docs/img/gallery/checkers-1.png" alt="Checkers title screen" width="256"> <img src="docs/img/gallery/checkers-2.png" alt="Checkers in game" width="256">

- Folder: [checkers](checkers)
- README: [checkers/README.md](checkers/README.md)
- Guide: [docs/checkers-guide.html](docs/checkers-guide.html)
- Video: [checkers/video/checkers.mp4](checkers/video/checkers.mp4)
- Original: [checkers_embedded](https://github.com/joyrider3774/checkers_embedded)

### Dynamate

A puzzle game by Björn Kalzen and Jonas Norberg: clear the coloured pieces by moving others into them. The original's 30 levels, the fewest moves of each saved.

<img src="docs/img/gallery/dynamate-1.png" alt="Dynamate title screen" width="256"> <img src="docs/img/gallery/dynamate-2.png" alt="Dynamate in game" width="256">

- Folder: [dynamate](dynamate)
- README: [dynamate/README.md](dynamate/README.md)
- Guide: [docs/dynamate-guide.html](docs/dynamate-guide.html)
- Video: [dynamate/video/dynamate.mp4](dynamate/video/dynamate.mp4)
- Original: [dynamate_embedded](https://github.com/joyrider3774/dynamate_embedded)

### Formula1

A Game & Watch style LCD racer: steer left and right to dodge the oncoming cars for as long as you can, with a saved high score.

<img src="docs/img/gallery/formula1-1.png" alt="Formula1 title screen" width="256"> <img src="docs/img/gallery/formula1-2.png" alt="Formula1 in game" width="256">

- Folder: [formula1](formula1)
- README: [formula1/README.md](formula1/README.md)
- Guide: [docs/formula1-guide.html](docs/formula1-guide.html)
- Video: [formula1/video/formula1.mp4](formula1/video/formula1.mp4)
- Original: [formula1_embedded](https://github.com/joyrider3774/formula1_embedded)

### Mazethingie

Find your way from the lower right to the exit through a freshly generated maze, 10x10 up to 30x30 rooms, a new one every game.

<img src="docs/img/gallery/mazethingie-1.png" alt="Mazethingie title screen" width="256"> <img src="docs/img/gallery/mazethingie-2.png" alt="Mazethingie in game" width="256">

- Folder: [mazethingie](mazethingie)
- README: [mazethingie/README.md](mazethingie/README.md)
- Guide: [docs/mazethingie-guide.html](docs/mazethingie-guide.html)
- Video: [mazethingie/video/mazethingie.mp4](mazethingie/video/mazethingie.mp4)
- Original: [mazethingie_embedded](https://github.com/joyrider3774/mazethingie_embedded)

### Puztrix

A Gravnic remake: tilt the board to slide every block at once and match the same kinds to clear them. 80 levels, high scores.

<img src="docs/img/gallery/puztrix-1.png" alt="Puztrix title screen" width="256"> <img src="docs/img/gallery/puztrix-2.png" alt="Puztrix in game" width="256">

- Folder: [puztrix](puztrix)
- README: [puztrix/README.md](puztrix/README.md)
- Guide: [docs/puztrix-guide.html](docs/puztrix-guide.html)
- Video: [puztrix/video/puztrix.mp4](puztrix/video/puztrix.mp4)
- Original: [puztrix_embedded](https://github.com/joyrider3774/puztrix_embedded)

### Puzzle Land

A remake of Game Boy puzzler Daedalian Opus: move, rotate and flip the pieces to fill each shape. 36 rooms with passwords.

<img src="docs/img/gallery/puzzleland-1.png" alt="Puzzle Land title screen" width="256"> <img src="docs/img/gallery/puzzleland-2.png" alt="Puzzle Land in game" width="256">

- Folder: [puzzleland](puzzleland)
- README: [puzzleland/README.md](puzzleland/README.md)
- Guide: [docs/puzzleland-guide.html](docs/puzzleland-guide.html)
- Video: [puzzleland/video/puzzleland.mp4](puzzleland/video/puzzleland.mp4)
- Original: [puzzleland_embedded](https://github.com/joyrider3774/puzzleland_embedded)

### RetroTime

8 retro based games in 3 game modes: Invaders, Brick Breaker, Toady, Snakey, Bubble Buster, Block Stacker, Color Invasion and Faster Dave, each with its own high scores.

<img src="docs/img/gallery/retrotime-1.png" alt="RetroTime title screen" width="256"> <img src="docs/img/gallery/retrotime-2.png" alt="RetroTime in game" width="256">

- Folder: [retrotime](retrotime)
- README: [retrotime/README.md](retrotime/README.md)
- Guide: [docs/retrotime-guide.html](docs/retrotime-guide.html)
- Video: [retrotime/video/retrotime.mp4](retrotime/video/retrotime.mp4)
- Original: [retrotime_embedded](https://github.com/joyrider3774/retrotime_embedded)

### Rubido

Peg solitaire: jump pegs over each other and remove as many as you can, on four difficulties, with saved high scores.

<img src="docs/img/gallery/rubido-1.png" alt="Rubido title screen" width="256"> <img src="docs/img/gallery/rubido-2.png" alt="Rubido in game" width="256">

- Folder: [rubido](rubido)
- README: [rubido/README.md](rubido/README.md)
- Guide: [docs/rubido-guide.html](docs/rubido-guide.html)
- Video: [rubido/video/rubido.mp4](rubido/video/rubido.mp4)
- Original: [rubido_embedded](https://github.com/joyrider3774/rubido_embedded)

### Sokoban

Classic Sokoban: push every box onto its spot. 19 level packs with nearly 2000 levels, 25-move undo, 2 skins, saved progress.

<img src="docs/img/gallery/sokoban-1.png" alt="Sokoban title screen" width="256"> <img src="docs/img/gallery/sokoban-2.png" alt="Sokoban in game" width="256">

- Folder: [sokoban](sokoban)
- README: [sokoban/README.md](sokoban/README.md)
- Guide: [docs/sokoban-guide.html](docs/sokoban-guide.html)
- Video: [sokoban/video/sokoban.mp4](sokoban/video/sokoban.mp4)
- Original: [sokoban_embedded](https://github.com/joyrider3774/sokoban_embedded)

### Waternet

Connect the pipes so the water flows: rotate, slide or both. 375 levels over 3 modes and 5 difficulties, endless random levels, 4 skins.

<img src="docs/img/gallery/waternet-1.png" alt="Waternet title screen" width="256"> <img src="docs/img/gallery/waternet-2.png" alt="Waternet in game" width="256">

- Folder: [waternet](waternet)
- README: [waternet/README.md](waternet/README.md)
- Guide: [docs/waternet-guide.html](docs/waternet-guide.html)
- Video: [waternet/video/waternet.mp4](waternet/video/waternet.mp4)
- Original: [waternet_embedded](https://github.com/joyrider3774/waternet_embedded)

### Worm

Hold A to climb, let go to fall: fly the worm as far as you can through an endless cave, in five game modes with 23 fixed levels.

<img src="docs/img/gallery/worm-1.png" alt="Worm title screen" width="256"> <img src="docs/img/gallery/worm-2.png" alt="Worm in game" width="256">

- Folder: [worm](worm)
- README: [worm/README.md](worm/README.md)
- Guide: [docs/worm-guide.html](docs/worm-guide.html)
- Video: [worm/video/worm.mp4](worm/video/worm.mp4)
- Original: [worm_embedded](https://github.com/joyrider3774/worm_embedded)

### Znax

Pick 4 same-coloured blocks as the corners of the biggest rectangle you can to clear it, against the clock. 2 timer modes, high scores.

<img src="docs/img/gallery/znax-1.png" alt="Znax title screen" width="256"> <img src="docs/img/gallery/znax-2.png" alt="Znax in game" width="256">

- Folder: [znax](znax)
- README: [znax/README.md](znax/README.md)
- Guide: [docs/znax-guide.html](docs/znax-guide.html)
- Video: [znax/video/znax.mp4](znax/video/znax.mp4)
- Original: [znax_embedded](https://github.com/joyrider3774/znax_embedded)

## Building

Every game is built the same way. With Mote Studio, open the game's folder as a project and press
Run (emulator) or Push & Launch (Thumby Color). With the `mote` command line tool from a Mote
checkout:

```
mote run <game>                  # build for the PC and start the emulator
mote build <game> --device       # also build build/<Name>.mote for the Thumby Color
mote push <game> --launch        # build and send it to a connected Thumby Color
```

Or copy a built `.mote` file into the `/mote/` folder of a Thumby Color running ThumbyOne.

To build every game at once into one folder (Linux, WSL, or an MSYS2 UCRT64 shell with
`mingw-w64-ucrt-x86_64-arm-none-eabi-gcc` installed):

```
tools/build.sh <mote checkout> dist            # all games
tools/build.sh <mote checkout> dist znax       # or just some
```

### One firmware with Mote and all the games

`dist/ThumbyColor_MoteGames.uf2` is the standalone Mote OS with every game already installed: flash
it to a Thumby Color (BOOTSEL, copy it onto the drive) or open it in a Thumby Color emulator. It is
made in two steps:

```
# 1. Mote OS from source (the prebuilt firmware_mote_os.uf2 in the Mote repository will not start
#    games, see the script), with Pico SDK 2.2.0 and a ThumbyOne checkout for its panel header
tools/build_mote_os.sh <mote checkout> <pico-sdk> <ThumbyOne checkout> dist/mote_os.uf2
# 2. the games written into Mote's game store inside that .uf2
python tools/make_firmware.py dist/mote_os.uf2 dist/ThumbyColor_MoteGames.uf2 dist/*.mote
```

Flashing it replaces whatever games the standalone Mote OS had in its store. Saves are kept.

The standalone Mote OS has 8 save slots that every game shares (ThumbyOne gives each game its own).
The games of this series keep their saves together in one of them, each in a record of its own, so
they never overwrite each other's progress. That slot is the one already holding their table, or else
the first empty one counting down from the last; a slot holding another game's save is never written
to, and with all 8 taken the games play on without saving.

### GitHub Actions

`.github/workflows/build.yml` only runs by hand: Actions > Build > Run workflow. It builds every
game (every folder with a `src/game.c`):

- each game's generators run with `--verify` first, so a picture or level edited in
  `assets/.original/` without regenerating its header fails the build;
- each game's `<Name>.mote` is an artifact of its own, and `mote-games` holds all of them;
- fill in the release tag when starting it (for example `v1.0.0`) and the run also publishes the
  `.mote` files as a GitHub release under that tag;
- Mote is pinned to the commit the games were ported and tested against (`MOTE_REF` in the
  workflow), because its headers are the ABI the modules are built for. Move it forward on
  purpose, after trying the games with that Mote.

## How the ports work

The embedded games were written in C++ against a small platform layer (`Platform.h`) with a
source file per device. Mote builds game modules in C, so each port:

- converts the game's own code from C++ to C, keeping its logic and comments;
- replaces all the device files with one Mote backend, `src/PlatformMote.c`: a 128x128 screen
  buffer and the drawing calls into it, the buttons (the bumpers are L and R), a square wave tone
  generator mixed into Mote's audio, the clock, a small heap for the game's `malloc` inside Mote's
  arena, and saving through the game's Mote save slot;
- keeps the game's original source art and levels in `assets/.original/` (the dot keeps
  `mote bake` from turning them into headers; see each `assets/README.md`) and the Python tools
  that generate `src/`'s image and level headers from them in `tools/` (see each
  `tools/README.md`; they need Pillow, and `--verify` checks `src/` is up to date), with a 60x60
  `icon.png` from the box art and a one-line `arcade_description.txt` for Mote's gallery;
- adds `src/game.c`, the Mote module, which runs the game at its own frame rate and copies each
  finished frame to the display from both cores.

Hold MENU for three seconds in any game for Mote's engine menu (volume, brightness, return to the
launcher).
