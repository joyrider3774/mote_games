# Tools

## The player's guide
`python tools/gen_guide.py` writes `docs/dynamate-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/dynamate-icon.png`, `dynamate-1.png`,
`dynamate-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.

## The pictures
`python tools/make_sprites.py` writes `src/Sprites.c` and `src/Sprites.h` from the pictures in
`assets/.original` (see [assets/README.md](../assets/README.md)): the AKA version's pieces made 8 pixels big
for the 16x16 field (a few symbols drawn again by hand where they do not survive that), the floor, the cursor
and the balls of the title, and the black & white skin's pieces in the Playdate version's style.
`--preview pieces.png` also draws them all to look at. It is a copy of dynamate_embedded's
`tools/make_tiles.py`, writing C rather than C++.
