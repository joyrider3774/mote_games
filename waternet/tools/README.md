# Header generators

These Python scripts turn the game's source art in `assets/.original/` into the C headers in `src/`
the game compiles. They are the original
[waternet_embedded](https://github.com/joyrider3774/waternet_embedded) repository's tools, adjusted
for this port: they read `assets/.original/skins`, write into `src/images`, and write the C form the
port uses (`static const` data) with CRLF line endings, so a regenerate gives exactly the files that
are there.

| Tool | Reads | Writes |
| ---- | ----- | ------ |
| `convert_skins.py` | `assets/.original/skins/<skin>/*.png` for the four skins `default`, `sonic`, `blackwhite`, `viaduct` | `src/images/<skin>/titlescreen_RLE565.h` and `congratsscreen_RLE565.h` (run length encoded RGB565), `src/images/<skin>/blocktiles_RGB565_LE.h`, `congratstiles_RGB565_LE.h` and `selectortiles_RGB565_LE.h` (raw RGB565); the `blackwhite` skin is written one bit a pixel instead |
| `png2rle565.py` | (helper used by `convert_skins.py`) | the run length encoded headers |
| `png2rgb565.py` | (helper used by `convert_skins.py`) | the raw RGB565 headers |
| `onebit.py` | (helper used by the two above) | the one bit a pixel headers of the `blackwhite` skin |

Only `assets/.original/skins` is converted, it is the set the headers in `src/images` come from (12
pixel wide tile sheets). `assets/.original/skins8x8` and `skins12x12` are other layouts the original
repository keeps; the Mote build does not use them and nothing here converts them.

## Running them

They need Python 3 and [Pillow](https://pypi.org/project/pillow/) (`pip install pillow`), and can be
run from any folder:

```
python tools/convert_skins.py            # rewrite src/images/<skin>/*.h
python tools/convert_skins.py --verify   # convert into a temporary folder and compare with
                                         # src/images, nothing is written
```

## Workflow
1. Edit a PNG in `assets/.original/skins/<skin>/` (keep its size, the transparent colour is
   magenta, 255,0,255).
2. Run `python tools/convert_skins.py`.
3. Rebuild the game (Mote Studio Run, or `mote build . --device`).

Do not use `mote bake` for these: it only bakes images directly under `assets/` (and `icon.png`),
and skips `assets/.original/` on purpose.

## The player's guide
`python tools/gen_guide.py` writes `docs/waternet-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/waternet-icon.png`, `waternet-1.png`,
`waternet-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
