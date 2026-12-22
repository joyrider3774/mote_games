# Mote games

Ports of my embedded game series to [Mote](https://github.com/austinio7116/mote), the native
game engine and console OS for the TinyCircuits Thumby Color. Each folder is one Mote game
project and builds for Mote only.

| Folder | Game | Original |
| ------ | ---- | -------- |
| [blips](blips) | Blips | [blips_embedded](https://github.com/joyrider3774/blips_embedded) |
| [blockdude](blockdude) | Blockdude | [blockdude_embedded](https://github.com/joyrider3774/blockdude_embedded) |
| [formula1](formula1) | Formula1 | [formula1_embedded](https://github.com/joyrider3774/formula1_embedded) |
| [mazethingie](mazethingie) | Mazethingie | [mazethingie_embedded](https://github.com/joyrider3774/mazethingie_embedded) |
| [puztrix](puztrix) | Puztrix | [puztrix_embedded](https://github.com/joyrider3774/puztrix_embedded) |
| [puzzleland](puzzleland) | Puzzleland | [puzzleland_embedded](https://github.com/joyrider3774/puzzleland_embedded) |
| [rubido](rubido) | Rubido | [rubido_embedded](https://github.com/joyrider3774/rubido_embedded) |
| [sokoban](sokoban) | Sokoban | [sokoban_embedded](https://github.com/joyrider3774/sokoban_embedded) |
| [waternet](waternet) | Waternet | [waternet_embedded](https://github.com/joyrider3774/waternet_embedded) |
| [znax](znax) | Znax | [znax_embedded](https://github.com/joyrider3774/znax_embedded) |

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
