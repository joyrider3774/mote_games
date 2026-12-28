# Tools

## The player's guide
`python tools/gen_guide.py` writes `docs/checkers-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/checkers-icon.png`, `checkers-1.png`,
`checkers-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.

## The pictures
`python tools/make_sprites.py` writes `src/Sprites.c` and `src/Sprites.h` from the pictures in
`assets/.original` (see [assets/README.md](../assets/README.md)): the Playdate version's squares and pieces made 16
pixels big for the 8x8 board (the kings' crowns drawn again so they show), the marks drawn over them, the wood of
the menus, and the black & white skin's pictures in the style of the Playdate version's own.
`--preview tiles.png` also draws them all to look at. It is a copy of checkers_embedded's `tools/make_tiles.py`,
writing C rather than C++.
