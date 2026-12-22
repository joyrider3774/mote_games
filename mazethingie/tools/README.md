# Tools

## The player's guide
`python tools/gen_guide.py` writes `docs/mazethingie-guide.html` at the root of the repository, the guide
Mote's gallery links to. Its text is in the script (from this game's README); the Credits section is
read from `README.md`. The icon and screenshots (`docs/img/gallery/mazethingie-icon.png`, `mazethingie-1.png`,
`mazethingie-2.png`) are embedded in the page, so the HTML file is all there is to publish. It finds the
repository root by itself, both in the mote_games repository and inside the Mote repository's
`games/` folder.
