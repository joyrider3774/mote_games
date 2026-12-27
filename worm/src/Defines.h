#ifndef defines_h
#define defines_h

//the device comes first: the display library and SCREENBUFFER are device settings, see
//PlatformESPboy.h / PlatformSDL.h
#include "PlatformDevice.h"

//Frames a second. Everything that moves is worked out from it (see GRAVITY_FP, SPEED_STEP_FP and
//the frame counts below), so the game plays the same at another rate, only in bigger steps. It
//has to divide 30, the rate the sounds are written at. A build can set it itself
#ifndef FRAMERATE
#define FRAMERATE 30
#endif
//1 = every frame waits until 1/FRAMERATE of a second has passed, 0 = a frame starts as soon
//as the last one is done, to see how fast the game can go. Movement, animation, input
//repeat and music all count frames, so without the lock they run faster as well.
//A build can set it itself
#ifndef FPSLOCK
#define FPSLOCK 1
#endif
//1 = the debug header (frame rate, free heap and stack) is always shown, Up + Down does not
//hide it. 0 = it starts hidden and Up + Down shows and hides it. A build can set it itself
#ifndef FORCEDEBUG
#define FORCEDEBUG 0
#endif
//1 = the colours of an image are spread over the ones the buffer can hold, so that a shade it
//has no colour for is a pattern of the two it does instead of the nearer of them. 0 = every
//colour becomes the nearest one there is, which shows as bands across anything that shades.
//An 8 bpp buffer is RGB332 and drops 2 bits of red, 3 of green and 3 of blue, and a 1 bpp buffer
//keeps only black and white, so both have something to spread. A 16 bpp buffer holds every colour
//of the image as it is and is left alone. A build can set this itself, see DitherSpread in
//Platform.h
#ifndef DITHERING
#define DITHERING 0
#endif

#define WINDOW_WIDTH 128
#define WINDOW_HEIGHT 128
#define HALFWINDOWWIDTH 64
#define HALFWINDOWHEIGHT 64

#define GSGame 0
#define GSTitleScreen 1

//Movement is kept in fixed point with 8 bits of fraction, a pixel is FP_ONE: none of the small
//devices has floating point in hardware, and a worm that moved in whole pixels at 30 frames a
//second would climb and scroll in visible steps
#define FP_SHIFT 8
#define FP_ONE (1 << FP_SHIFT)

//The SDL3 game is 640x360 at 60 frames a second, this is 128x128 at 30. Everything is scaled by
//the height of the cave, 360 there and PLAY_HEIGHT here, so the cave, the worm's climb and its fall
//have the same shape as in the original; only the look ahead is shorter, the screen being square

//the score bar along the top, the cave fills the rest
#define HUD_HEIGHT 9
#define PLAY_TOP HUD_HEIGHT
#define PLAY_HEIGHT (WINDOW_HEIGHT - HUD_HEIGHT)

//where the worm flies, from the left. The original keeps it at 250 of 640; on a square screen it
//sits further left so that most of the width is cave still to come
#define PLAYER_X 24
//the worm's head and the width of its trail, the original's 5 pixels scaled down
#define PLAYER_SIZE 3

//0.20 pixels a frame per frame at 60 frames a second over a cave 360 high is 0.20 * 4 (half the
//frames, so twice the step twice over) * 119 / 360 = 0.264 at 30 frames a second, 68 in fixed
//point. A step per frame per frame grows with the square of the frame's length
#define GRAVITY_FP ((68 * 30 * 30 + (FRAMERATE * FRAMERATE) / 2) / (FRAMERATE * FRAMERATE))

//one tunnel speed step, 2 of them to start with as in the original: 1 pixel a frame at 60 frames
//over 360 is 0.66 pixel a frame at 30 frames over 119, 170 in fixed point, and twice that per
//frame at half the frames
#define SPEED_STEP_FP ((170 * 30 + FRAMERATE / 2) / FRAMERATE)
//a build can set it itself, to try the faster speeds without playing up to them
#ifndef START_TUNNEL_SPEED
#define START_TUNNEL_SPEED 2
#endif

//the cave: slices of TUNNEL_SECTION_WIDTH pixels, each up to TUNNEL_SPACER higher or lower than
//the one before it, with an opening of START_GAP that narrows to MIN_GAP in the modes that narrow
#define TUNNEL_SECTION_WIDTH 3
#define TUNNEL_SPACER 5
#define START_GAP 60
#define MIN_GAP 40
//the opening narrows by a pixel every this many slices
#define GAP_SHRINK_SECTIONS 10
//Slices kept: the screen's worth, the ones made ahead of it, and enough behind it for the cave to
//go back a frame when the worm crashes part way through one (see Step): at 15 frames a second and
//the fastest speeds a frame moves the cave more than 10 pixels, and a slice behind the screen that
//was already used again for the cave ahead would show at the left edge
#define MAX_SECTIONS 64

//the blocks in modes A and C, the original's 12x35 scaled
#define OBSTACLE_WIDTH 4
#define OBSTACLE_HEIGHT 12
#define OBSTACLE_SPACE_FROM_TUNNEL 3
//the distance from one block to the next: the original spreads 4 (mode A) or 2 (mode C) over 640
#define OBSTACLE_SPACING_A 53
#define OBSTACLE_SPACING_C 106
#define MAX_OBSTACLES 4

//the squares to collect in mode E, the original's 20x20
#define COLLECTIBLE_SIZE 6
#define COLLECTIBLE_SPACE_FROM_TUNNEL 10
#define COLLECTIBLE_SPACING 43
#define MAX_COLLECTIBLES 4

//the score at which a speeding mode goes up a step, doubled after every step
#define START_SPEED_TARGET 50

#define MAX_GAME_MODES 5
//the levels that each keep a high score of their own, 1 to MAX_LEVEL; the random levels above
//them share one more. Every level is the same cave on every device
#define MAX_LEVEL 23
#define HIGHSCORE_SLOTS (MAX_LEVEL + 1)
//the two choices before level 1 on the title screen
#define LEVEL_RND1 -1
#define LEVEL_RND2 0

//frames of READY and GO! before a game starts moving, the original's 60 at 60 frames a second
#define START_DELAY FRAMERATE

//frames between the steps of a held d-pad on the title screen, 4 at 30 frames a second
#define MenuSpeedTickVal (((FRAMERATE * 4) + 15) / 30 ? ((FRAMERATE * 4) + 15) / 30 : 1)

#endif
