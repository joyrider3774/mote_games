#ifndef COMMONVARS_H
#define COMMONVARS_H

#include <stdint.h>
#include "Defines.h"

extern int GameState;
extern int framecount;
extern uint8_t debugMode;
extern uint8_t currButtons, prevButtons;

//the mode and the game being played or picked in the menus
extern uint8_t gameMode;
extern uint8_t activeGame;
//the score of the game being played and the Retro Carousel's running total
extern int32_t score;
extern int32_t carouselScore;
//the high scores, one per game and mode, and the best Retro Carousel total
extern int32_t highScores[GAMES][MODES];
extern int32_t carouselHighScore;
//1 = sound on
extern uint8_t soundOn;
//the skin in use, SKIN_COLOR or SKIN_BLACKWHITE (see FORCESKIN in Defines.h)
extern uint8_t skin;
//puts the skin to use: the pictures and the colours below
void ApplySkin(void);
//colour in the colour skin, blackWhite in the black & white one: a game's backgrounds that would
//be a busy pattern there behind the sprites
#define SKIN_COLOR_OF(colour, blackWhite) ((skin == SKIN_BLACKWHITE) ? (uint16_t)(blackWhite) : (uint16_t)(colour))

//The colours the menus and the score bar are drawn in, RGB565. ApplySkin makes them white on black
//for the black & white skin
extern uint16_t ColorWhite;
extern uint16_t ColorBlack;
extern uint16_t ColorGrey;
extern uint16_t ColorDark;
extern uint16_t ColorText;
extern uint16_t ColorTitle;
extern uint16_t ColorFrame;
extern uint16_t ColorPanel;
extern uint16_t ColorHud;

//true on the frame a button went down
#define PRESSED(b) ((currButtons & (b)) && !(prevButtons & (b)))
#define HELD(b) (currButtons & (b))

#endif
