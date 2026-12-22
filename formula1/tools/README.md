# Header generators

The pictures the game draws are C headers in `src/images/default`, generated from the PNGs in
`assets/.original/skins/default` by the Python tools in this folder. They are adapted from the
[formula1_embedded](https://github.com/joyrider3774/formula1_embedded) repository's own `tools/`, so
that from this repository they read `assets/.original/` and write exactly the headers `src/` holds,
in the C form the port compiles (`static const` data, CRLF line endings).

| Tool | Writes |
| ---- | ------ |
| `convert_skins.py` | `src/images/default/<name>_RGB565_LE.h` for every PNG in `assets/.original/skins/default` (background, bigfont, enemy, lcdfont, player) |
| `png2rgb565.py` | the RGB565 little endian header format itself; `convert_skins.py` uses it. Run on its own it takes `[skins_dir] [images_dir]` |

Only the default full colour skin is converted, the one the Mote build uses (`FORCESKIN` -1). The
original repository's `black_white` and `default_4b` skins are kept in `assets/.original/skins` but
nothing in `src/` is made from them, so the one bit and four bit converters are not here.
`src/cardindex.h` (card builds only, `CARDIMAGES` is off on Mote) is copied as it was and has no
generator here.

## Running

Needs Python 3 and Pillow (`pip install pillow`). The tools find their paths from where they are, so
they run from any folder:

```
python tools/convert_skins.py            # convert every image, overwriting the headers
python tools/convert_skins.py --verify   # convert into a temporary folder and compare with src/, write nothing
```

## Workflow

1. Edit a PNG in `assets/.original/skins/default` (same size; the game expects the sizes it has).
2. Run `python tools/convert_skins.py` (`--verify` first shows which headers would change).
3. Rebuild the game (`mote build . --device`, or Run in Mote Studio).

## The player's guide
`python tools/gen_guide.py` writes `docs/formula1-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/formula1-icon.png`, `formula1-1.png`,
`formula1-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
