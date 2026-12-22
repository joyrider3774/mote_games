# Header generators

The pictures the game draws are C headers in `src/images/default`, generated from the PNGs in
`assets/.original/skins/default` by the Python tools in this folder. They are adapted from the
[znax_embedded](https://github.com/joyrider3774/znax_embedded) repository's own `tools/`, so
that from this repository they read `assets/.original/` and write exactly the headers `src/` holds,
in the C form the port compiles: the width and height as `enum { name = N };` (so the static_asserts
in C can use them), the data as a `static const` array, CRLF line endings.

| Tool | Writes |
| ---- | ------ |
| `convert_skins.py` | every header in `src/images/default`, using the two below |
| `png2rle565.py` | the run length encoded `<name>_RLE565.h`: the full screen pictures (background, highscores, intro1, intro2, titlescreen), the menu and game type words (credits, credits1/2, fixedtimer1/2, highscores1/2, play1/2, relativetimer1/2, selectgame) and the ready, go and time over overlays |
| `png2rgb565.py` | the raw RGB565 little endian `<name>_RGB565_LE.h`: `blocks_RGB565_LE.h` (the block tiles, drawn a tile at a time) and `cursor_RGB565_LE.h` |

`png2rle565.py` and `png2rgb565.py` also run on their own, taking `[skins_dir] [images_dir]`.

Only the default full colour skin is converted, the one the Mote build uses (`FORCESKIN` -1). The
original repository's `black_white` and `default_4b` skins are kept in `assets/.original/skins` but
nothing in `src/` is made from them, so the one bit and four bit converters are not here.
`src/cardindex.h` (card builds only, `CARDIMAGES` is off on Mote) is copied as it was and has no
generator here. The game has no other generated data.

## Running

Needs Python 3 and Pillow (`pip install pillow`). The tools find their paths from where they are, so
they run from any folder:

```
python tools/convert_skins.py            # convert every image, overwriting the headers
python tools/convert_skins.py --verify   # convert into a temporary folder and compare with src/, write nothing
```

## Workflow

1. Edit a PNG in `assets/.original/skins/default` (same size; the game expects the sizes it has).
   RGB565 0x005F is the transparent colour of the menu words and overlays. (`credits.xcf` beside the
   PNGs is the GIMP source of `credits.png`; the tools read only the PNGs.)
2. Run `python tools/convert_skins.py` (`--verify` first shows which headers would change).
3. Rebuild the game (`mote build . --device`, or Run in Mote Studio).

## The player's guide
`python tools/gen_guide.py` writes `docs/znax-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/znax-icon.png`, `znax-1.png`,
`znax-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
