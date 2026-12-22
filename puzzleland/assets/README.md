# Source assets

`.original/` holds the game's source art and data exactly as the
[puzzleland_embedded](https://github.com/joyrider3774/puzzleland_embedded) repository has them: the skins as
PNG, and the level packs and other files the game is built from.

The headers in `src/` are generated from these by this game's own `tools/` (the original
repository's generators, adjusted for this port, see [tools/README.md](../tools/README.md)), not by
Mote's baker. The folder name starts with a dot on purpose: `mote bake` and Mote Studio's
Bake turn every image under `assets/` into a `src/<name>.h`, and skip folders whose names start
with a dot, so these never overwrite the game's headers.
