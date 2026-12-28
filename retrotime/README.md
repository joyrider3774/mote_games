# RetroTime for Mote

A port of [RetroTime Embedded](https://github.com/joyrider3774/retrotime_embedded) to
[Mote](https://github.com/austinio7116/mote), the native game engine and console OS for the
TinyCircuits Thumby Color. This version builds for Mote only.

RetroTime is a collection of 8 retro based games, each playable in 3 game modes. It is the 128x128
version of my [RetroTime](https://github.com/joyrider3774/RetroTime): every game laid out again for a
square screen, with the original's pictures made small enough for it.

## Features
- 8 games: Invaders, Brick Breaker, Toady, Snakey, Bubble Buster, Block Stacker, Color Invasion and Faster Dave
- 3 game modes: Retro Carousel, Lives Mode and Time Attack
- A high score for every game in every mode, and the best Retro Carousel total, saved
- A pause menu in every game with the game's help
- Two skins, picked in Options: colour, and black & white made from the Playdate version's pictures
- Short sounds for every game

## Game modes
- **Retro Carousel**: all 8 games for 2 minutes each, one after the other. Dying takes points off the score, the aim is the highest total over all games
- **Lives Mode**: one game with a few lives, the game is over when there are none left
- **Time Attack**: one game for 5 minutes. Dying takes points off the score

## The games
- **Invaders** (based on Space Invaders): shoot the rows of enemies before they reach your asteroids
- **Brick Breaker** (based on Breakout): bounce the ball off the paddle into the blocks, hold A to move faster
- **Toady** (based on Frogger): keep moving up, ride the plants over the water and collect the fruit
- **Snakey** (based on Snake): eat the food to grow, a longer snake scores more per bite
- **Bubble Buster** (based on Pang): shoot the bubbles, they split into smaller ones
- **Block Stacker** (based on Tetris): make full rows; A rotates, Up drops
- **Color Invasion** (based on Ram-It): shoot the coloured bars back before they reach the cannon's rail
- **Faster Dave** (based on Fast Eddie): collect the magic balls, jump over the enemies, the key on top can be reached after 9 balls

## Controls

| Thumby Color | Action |
| ------------ | ------ |
| D-pad | Move, pick in the menus |
| A | Shoot, jump, rotate or speed up, depending on the game; confirm in the menus |
| B | Pause menu in a game, back in the menus |
| D-pad up | Drop a piece in Block Stacker |
| (A) + Left + Down | Show or hide the debug info |
| MENU (hold 3 s) | Mote's engine menu: volume, brightness, return to the launcher |

In the Mote emulator the d-pad is the arrow keys, A is `.` or `K` and B is `,` or `J`.

## Building

Mote Studio: open this folder as a project and press Run, or Push & Launch for the device.

The `mote` command line tool, from a Mote checkout:

```
mote run path/to/retrotime              # build for the PC and start the emulator
mote build path/to/retrotime --device   # also build build/RetroTime.mote for the Thumby Color
mote push path/to/retrotime --launch    # build and send it to a connected Thumby Color
```

`icon.png` is the launcher icon, `mote bake` turns it into `src/icon.h`.

## Gameplay video
[video/retrotime.mp4](video/retrotime.mp4) shows the intro and then a little of each of the 8 games, played by a bot,
with sound, at 512x512 (four times the game's 128x128). It was recorded from the embedded version's libretro build,
which runs the same game code.

## Player's guide
`python tools/gen_guide.py` writes the guide for Mote's gallery, `docs/retrotime-guide.html`, see
[tools/README.md](tools/README.md).

## How the port works
- `src/game.c` is the Mote module. It calls the game's `Game_Setup` once and `Game_Loop` every
  frame at the game's own 30 frames a second, and copies the finished frame to the display.
  The game's own `Game.cpp` (what every game shares) is `src/Gameplay.c` here: on a case
  insensitive file system `Game.c` and `game.c` would be the same file.
- `src/PlatformMote.c` is everything the game needs from the device: a 128x128 screen buffer,
  the buttons, a square wave tone generator, the clock and saving through Mote's save slot.
- The rest is the game itself, converted from C++ to C, since Mote builds game modules in C. Its
  `Gfx.c` puts every frame together from what the games say is on screen and only writes the 8x8
  tiles that changed into the screen buffer.
- `src/Sprites.c` is made by `tools/make_sprites.py` from the original RetroTime's pictures in
  `assets/.original` (see [assets/README.md](assets/README.md)).

## Credits
RetroTime was created by Willems Davy (joyrider3774), originally as a competition entry for Fuze 4 on the Nintendo Switch, in collaboration with Wireframe magazine.

- Block Stacker's code is heavily inspired by [this video](https://youtu.be/8OK8_tHeCIA) of javidx9 (One Lone Coder)
- Snakey is based on an edureka article (by Wajiha Urooj) about making a snake game in python
- Brick Breaker's ball and block collision comes from Wireframe magazine issue 11
- Toady's water and grass tiles were made by Willems Davy
- All other pictures come from free and paid asset packs, each under its own license, listed in the [embedded version's credits](https://github.com/joyrider3774/retrotime_embedded#pictures-used)
- The font is the classic 5x7 GLCD font of Adafruit_GFX (BSD license)

## License
See [LICENSE](LICENSE). The code is MIT; the pictures are not, see the credits above.
