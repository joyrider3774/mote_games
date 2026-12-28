# Checkers for Mote

A port of [Checkers Embedded](https://github.com/joyrider3774/checkers_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

Checkers is the well known board game against the computer, with four difficulties, a jump heuristic, eight variants of the rules and giveaway.
It is the 128x128 version of my [Playdate Checkers](https://github.com/joyrider3774/checkers_playdate), with the
board taking the whole screen.

## Features
- Eight variants of the rules, picked after Play or in Options: English draughts / American checkers (the Playdate version's), Russian, Brazilian, Pool checkers, Spanish, Czech, Thai and German draughts, and giveaway on top of any of them (whoever loses all their pieces wins)
- 4 difficulties: how many turns the computer looks ahead after its own
- A stronger computer player than the Playdate version's: it deepens its search a turn at a time within a time limit, follows the takes there are to make past its depth, guards its back row, trades down when ahead, hunts down the other side's pieces with its kings in an ending, and picks between equally good moves at random
- The jump heuristic: the computer also weighs how many pieces of each side can take or move
- The games won, lost and drawn at every difficulty, saved with the options
- The rules of the variant chosen on four pages that slide in, from the title screen (up and down go through the variants there), the game menu or straight from a game
- Two skins, picked in Options: the Playdate version's colour pictures, and black & white ones like its own
- Short sounds

## Playing the game
You are white, at the bottom of the board, and move first. Move the cursor with the d-pad and pick one of your
pieces with A: the squares it can go to are marked, and A on one of them moves it there. Then the computer
thinks and makes its move, which stays marked on the board.

After Play you pick the variant (left / right) and giveaway (up / down). In all of them you must take a piece
whenever you can, and after a take take again with the same piece while it can; take all the other side's pieces
or leave it no move to win (to lose, with giveaway on). The variants differ in whether men take backwards,
whether kings fly (move and take any distance along a diagonal), which take has to be made and what happens to a
man reaching the far row while taking; the rules pages and the
[Checkers Embedded README](https://github.com/joyrider3774/checkers_embedded) have them all.

**Giveaway** (poddavki, antidraughts) can be turned on for any variant: the same moves, but whoever loses all
their pieces, or has no move left, wins. Taking stays compulsory, so the trick is making the other side take.

## Options
Options on the title screen, saved with the scores:
- **CPU**: the difficulty, Very Easy to Very Hard. The computer looks 1 to 4 turns ahead after its own,
  deepening a turn at a time within its time limit, and past that it follows the takes there are to make.
- **Jump Heur.** (the jump heuristic, on at first): how the computer weighs a position. It always counts the
  pieces and kings each side has, how far the men got and where the kings stand; with the jump heuristic on it
  also counts every piece of each side that can take (3 points each) or, when none can, every piece that can
  move (1 point each). So it steers towards positions where it has takes and moves to make and you have few,
  and away from ones that give you takes. Off, it goes by the pieces and where they stand alone and plays a
  plainer game.
- **Sound**: on or off.
- **Skin**: the colour pictures or the black & white ones.
- **Rules**: the variant, also picked after Play.
- **Giveaway**: on or off, also picked after Play. The computer then plays to lose its pieces.
- **Reset Scores**: clears the games won, lost and drawn.

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Move the cursor, pick in the menus, change the rules page or an option; after Play left / right pick the variant and up / down turn giveaway on or off; on the rules pages from the title screen up / down go through the variants |
| A | Pick a piece, then move it to a marked square; confirm in the menus |
| B | Drop the piece picked, or the game menu; back in the menus |
| A + B | The rules, straight from a game |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/checkers              # build for the PC and start the emulator
mote build path/to/checkers --device   # also build build/Checkers.mote for the Thumby Color
mote push path/to/checkers --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/checkers.mp4](video/checkers.mp4) shows the rules pages (up / down going through the variants), the variant and giveaway screen after Play and a game against the computer, with sound, at
512x512 (four times the game's 128x128). It was recorded from the embedded version's libretro build, which runs
the same game code.

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/checkers-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
  The game's own `Game.cpp` (a game being played) is `src/Gameplay.c` here: on a case
  insensitive file system `Game.c` and `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer,
  the buttons, a square wave tone generator, the clock and saving through Mote's save slot.
- `src/Board.c` is the rules of the eight variants and `src/Ai.c` the computer player, the Playdate version's search and board value made stronger
  with its lists of moves in one buffer rather than in vectors.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C. Its
  `Gfx.c` puts every frame together from what the game says is on screen and only writes the 8x8
  tiles that changed into the screen buffer.
- `src/Sprites.c` is made by `tools/make_sprites.py` from the pictures in `assets/.original`
  (see [assets/README.md](assets/README.md)).

## Credits
- Checkers for 128x128 screens, and the Playdate and GP2X versions it comes from, by Willems Davy (joyrider3774)
- The pictures are the Playdate version's, made by Willems Davy using Gimp
- The sounds are tones made for this version
- The font is the classic 5x7 GLCD font of Adafruit_GFX (BSD license)

## License
MIT, see [LICENSE](LICENSE).
