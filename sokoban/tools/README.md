# Header generators

These tools turn the source art and level packs in `assets/.original/` into the headers in
`src/`. They come from the [sokoban_embedded](https://github.com/joyrider3774/sokoban_embedded)
repository's `tools/`, adjusted for this port: they read `assets/.original/`, write into `src/`,
and write the C form the port compiles (`static const` arrays, CRLF line endings), so running
them on unchanged assets leaves `src/` byte for byte as it is.

| Tool | Reads | Writes |
| ---- | ----- | ------ |
| `convert_skins.py` | `assets/.original/skins2/<skin>/*.png` | `src/images2/<skin>/*_RLE565.h` (full screen pictures) and `*_RGB565_LE.h` (tiles) |
| `convert_levelpacks.py` | `assets/.original/levelpacks/*.sok` | `src/Levelpacks.h`, and the blocks between `//>>> written by tools/convert_levelpacks.py` and `//<<<` in `src/Defines.h` and `src/CLevelPackFile.c` |
| `png2rle565.py` | | helper of `convert_skins.py`: the run length encoded RGB565 format of the full screen pictures |
| `png2rgb565.py` | | helper of `convert_skins.py`: the raw RGB565 format of the tiles |
| `onebit.py` | | helper of both: the one bit a pixel format of the black & white skin |

Only the 8x8 tile image set (`skins2` -> `src/images2`, IMAGESET 2) is converted, since that
is the one the Mote build uses; `assets/.original/skins` (16x16 tiles) is not used, nor is
`assets/.original/levelpacks.zip`.

The block `convert_levelpacks.py` writes into `src/Defines.h` holds the `LEVELPACKS` switch, the
part count of the busiest level of each pack (`LP_PARTS_<pack>`, counted from the level text with
`NrOfCols` and `NrOfRows` read from `Defines.h`) and `LEVELPACKMAXPARTS`, which sizes the pool of
world parts. Mote builds every pack in, so `LEVELPACKMAXPARTS` names the pack with the busiest
level of all, and an `#error` stops a build that leaves packs out. The block in
`src/CLevelPackFile.c` is the table of built in packs the game reads them through.

## Running them

They need Python 3 and, for the skins, [Pillow](https://pypi.org/project/pillow/)
(`pip install pillow`). They run from any folder:

```
python tools/convert_skins.py                 # regenerate src/images2
python tools/convert_levelpacks.py            # regenerate src/Levelpacks.h and the blocks in src/Defines.h and src/CLevelPackFile.c
python tools/convert_skins.py --verify        # compare what they would write with src/, write nothing
python tools/convert_levelpacks.py --verify
```

## Workflow

1. Edit a PNG under `assets/.original/skins2/` or a level pack under `assets/.original/levelpacks/`
   (keep the file names: the game refers to the headers and packs by name).
2. Run the tool for it.
3. Rebuild (`mote build . --device`, or Run in Mote Studio).

## The player's guide
`python tools/gen_guide.py` writes `docs/sokoban-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/sokoban-icon.png`, `sokoban-1.png`,
`sokoban-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
