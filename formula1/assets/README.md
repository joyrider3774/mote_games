# Source assets

`.original/` holds the game's source art and data exactly as the
[formula1_embedded](https://github.com/joyrider3774/formula1_embedded) repository has them: the skins as
PNG (this game has no levels).

The headers in `src/` are generated from these by this game's own `tools/` (adapted from that
repository's `tools/*.py`, see [tools/README.md](../tools/README.md)), not by Mote's baker. The
folder name starts with a dot on purpose: `mote bake` and Mote Studio's Bake turn every image under
`assets/` into a `src/<name>.h`, and skip folders whose names start with a dot, so these never
overwrite the game's headers.
