# Source assets

`.original/` holds the game's source art and data exactly as the
[sokoban_embedded](https://github.com/joyrider3774/sokoban_embedded) repository has them: the skins as
PNG, and the level packs and other files the game is built from.

The headers in `src/` (`src/images2/`, `src/Levelpacks.h` and the level pack blocks in
`src/Defines.h` and `src/CLevelPackFile.c`) are generated from these by this game's own `tools/`
(see [tools/README.md](../tools/README.md)), adjusted copies of that repository's generators, not
by Mote's baker. The folder name starts with a dot on purpose: `mote bake` and Mote Studio's Bake
turn every image under `assets/` into a `src/<name>.h`, and skip folders whose names start with
a dot, so these never overwrite the game's headers.
