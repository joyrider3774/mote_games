# Source assets

`.original/` holds the pictures the game is made from exactly as the
[dynamate_embedded](https://github.com/joyrider3774/dynamate_embedded) repository has them in its `assets/`: in
`aka/` the [Gamebuino AKA version](https://github.com/joyrider3774/dynamate_aka)'s pieces and background, which
the colour skin is made from, and in `playdate/` the [Playdate version](https://github.com/joyrider3774/dynamate_playdate)'s,
which the black & white skin follows.

`src/Sprites.c` and `src/Sprites.h` are generated from these by this game's own `tools/make_sprites.py` (see
[tools/README.md](../tools/README.md)), a copy of that repository's generator, not by Mote's baker. The folder name
starts with a dot on purpose: `mote bake` and Mote Studio's Bake turn every image under `assets/` into a
`src/<name>.h`, and skip folders whose names start with a dot, so these never overwrite the game's pictures.
