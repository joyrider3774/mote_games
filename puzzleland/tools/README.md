# Header generators

These Python scripts turn the game's source art and levels in `assets/.original/` into the C headers
in `src/` the game compiles. They are the original
[puzzleland_embedded](https://github.com/joyrider3774/puzzleland_embedded) repository's tools,
adjusted for this port: they read `assets/.original/`, write into `src/`, and write the C form the
port uses (`static const` data, image sizes as `enum`s) with LF line endings, so a regenerate gives
exactly the files that are there.

| Tool | Reads | Writes |
| ---- | ----- | ------ |
| `convert_skins.py` | `assets/.original/skins/default/*.png` | `src/images/default/*_RLE565.h` (full screen pictures, stage blocks and sprites, run length encoded RGB565) and `src/images/default/*_RGB565_LE.h` (the block and border tiles, raw RGB565) |
| `png2rle565.py` | (helper used by `convert_skins.py`) | the run length encoded headers |
| `png2rgb565.py` | (helper used by `convert_skins.py`) | the raw RGB565 headers |
| `convert_levels.py` | `assets/.original/levelpacks/puzzleland/*.lev` | `src/levels.h`, and the block between `//>>>` and `//<<<` in `src/defines.h` (`LEVELCOUNT` and the `FIRSTLEVEL` / `MAXLEVELS` macros) |
| `fix_transparency.py` | `assets/.original/skins/default/*.png` | the same PNGs: puts pixels smeared away from the magenta transparent key back to exactly 255,0,255 (`--check` only reports) |

Only the default skin is converted: the Mote build uses it alone (`FORCESKIN` -1 in `src/defines.h`).
`assets/.original/skins/black_white` is kept as the original repository has it, but nothing here
converts it.

## Running them

They need Python 3 and [Pillow](https://pypi.org/project/pillow/) (`pip install pillow`), and can be
run from any folder:

```
python tools/convert_skins.py            # rewrite src/images/default/*.h
python tools/convert_levels.py           # rewrite src/levels.h and the block in src/defines.h
python tools/convert_skins.py --verify   # convert in memory / a temporary folder and compare
python tools/convert_levels.py --verify  # with src/, nothing is written
```

## Workflow
1. Edit a PNG in `assets/.original/skins/default/` (keep its size, the transparent colour is
   magenta, 255,0,255; `python tools/fix_transparency.py` cleans up a smeared key) or a `.lev`
   file in `assets/.original/levelpacks/puzzleland/`.
2. Run the matching tool.
3. Rebuild the game (Mote Studio Run, or `mote build . --device`).

Do not use `mote bake` for these: it only bakes images directly under `assets/` (and `icon.png`),
and skips `assets/.original/` on purpose.

## The player's guide
`python tools/gen_guide.py` writes `docs/puzzleland-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/puzzleland-icon.png`, `puzzleland-1.png`,
`puzzleland-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
