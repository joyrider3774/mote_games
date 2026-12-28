# Source assets

`.original/` holds the pictures the game is made from exactly as the
[retrotime_embedded](https://github.com/joyrider3774/retrotime_embedded) repository has them in its `assets/`: the
original [RetroTime](https://github.com/joyrider3774/RetroTime)'s pictures this game uses, in the same folders, with
each folder's `credits.txt`, and in `playdate/` the [Playdate version](https://github.com/joyrider3774/retrotime_playdate)'s
black and white pictures the black & white skin is made from.

`src/Sprites.c` and `src/Sprites.h` are generated from these by this game's own `tools/make_sprites.py` (see
[tools/README.md](../tools/README.md)), a copy of that repository's generator, not by Mote's baker. The folder name
starts with a dot on purpose: `mote bake` and Mote Studio's Bake turn every image under `assets/` into a
`src/<name>.h`, and skip folders whose names start with a dot, so these never overwrite the game's pictures.

The pictures are not under the code's MIT license: every one keeps the license of the asset pack it comes from, see
the `credits.txt` beside it and "Pictures used" in retrotime_embedded's README.
