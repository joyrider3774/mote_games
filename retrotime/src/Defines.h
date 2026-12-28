#ifndef defines_h
#define defines_h

//the device comes first: the display library and SCREENBUFFER are device settings, see
//PlatformESPboy.h / PlatformSDL.h
#include "PlatformDevice.h"

//Frames a second that are drawn. The games' own steps are always LOGIC_RATE a second: everything
//that moves and every wait counts them, written for 30. A device that can not draw 30 frames a
//second draws 15 instead, every one of them after two of the games' steps, so the games play the
//same, only drawn half as often (the Game Boy Advance, see platforms/gba/CMakeLists.txt). It has
//to divide LOGIC_RATE. A build can set it itself
#ifndef FRAMERATE
#define FRAMERATE 30
#endif
#define LOGIC_RATE 30
//the games' steps for every frame drawn
#define LOGIC_STEPS (LOGIC_RATE / FRAMERATE)
#if (LOGIC_STEPS * FRAMERATE) != LOGIC_RATE
#error "FRAMERATE has to divide LOGIC_RATE: 30 or 15"
#endif
//1 = every frame waits until 1/FRAMERATE of a second has passed, 0 = a frame starts as soon
//as the last one is done, to see how fast the game can go. Movement, animation, input
//repeat and sound all count frames, so without the lock they run faster as well.
//A build can set it itself
#ifndef FPSLOCK
#define FPSLOCK 1
#endif
//1 = the debug header (frame rate, free heap and stack) is always shown, A + Left + Down does not
//hide it. 0 = it starts hidden and A + Left + Down shows and hides it. A build can set it itself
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

//The states Main.cpp switches between: the intro, the menus, a game being played and the results
//after one
#define GSIntro 0
#define GSTitleScreen 1
#define GSGame 2
#define GSSubScore 3

//Movement is kept in fixed point with 8 bits of fraction, a pixel is FP_ONE: none of the small
//devices has floating point in hardware, and things moving in whole pixels at 30 frames a second
//would move in visible steps
#define FP_SHIFT 8
#define FP_ONE (1 << FP_SHIFT)

//the score bar along the top, every game plays in the rest
#define HUD_HEIGHT 8
#define PLAY_TOP HUD_HEIGHT
#define PLAY_HEIGHT (WINDOW_HEIGHT - HUD_HEIGHT)

//the three ways to play, as the original
#define MODES 3
#define GM_CAROUSEL 0
#define GM_LIVES 1
#define GM_TIMEATTACK 2

//the games, in the order the Retro Carousel plays them
#define GAMES 8
#define GAME_INVADERS 0
#define GAME_BREAKOUT 1
#define GAME_TOADY 2
#define GAME_SNAKEY 3
#define GAME_BUBBLES 4
#define GAME_BLOCKS 5
#define GAME_COLORS 6
#define GAME_DAVE 7

//Seconds a game lasts in the timed modes: 2 minutes each in the Retro Carousel, 5 in Time Attack
#define CAROUSEL_SECONDS 120
#define TIMEATTACK_SECONDS 300

//The skins: the colour pictures, and the black & white ones made from the Playdate version's
#define SKIN_COLOR 0
#define SKIN_BLACKWHITE 1
//FORCESKIN: -1 = both skins are in the game and picked in the options, n = only skin n is used. A
//1 bpp buffer shows two colours, so it takes the black & white skin on its own. The CHGame's 50944
//bytes of flash, full with the 8 games, keep the colour skin only. A build can set it
#if !defined(FORCESKIN)
  #if SCREENBUFFER == 1
  #define FORCESKIN SKIN_BLACKWHITE
  #elif defined(PLATFORM_CHGAME)
  #define FORCESKIN SKIN_COLOR
  #else
  #define FORCESKIN -1
  #endif
#endif
//1 when the black & white skin's pictures and drawing are in the build
#define BLACKWHITE_SKIN (FORCESKIN != SKIN_COLOR)

//frames a d-pad direction is held in the menus before it repeats, and frames between the repeats:
//0.4 seconds and 0.13 seconds whatever the frame rate
#define MENU_REPEAT_DELAY ((12 * FRAMERATE) / 30)
#define MENU_REPEAT_RATE ((4 * FRAMERATE) / 30)

#endif
