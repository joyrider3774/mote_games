# Tools

## The player's guide
`python tools/gen_guide.py` writes `docs/retrotime-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/retrotime-icon.png`, `retrotime-1.png`,
`retrotime-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.

## The pictures
`python tools/make_sprites.py` writes `src/Sprites.c` and `src/Sprites.h` from the original pictures in
`assets/.original` (see [assets/README.md](../assets/README.md)): it cuts out the frames the game uses, makes them
small enough for the 128x128 screen and writes them as 4 bits a pixel with every sheet's own colours.
`--preview sprites.png` also draws them all four times as big to look at. It is a copy of
retrotime_embedded's `tools/make_sprites.py`, writing C rather than C++.
