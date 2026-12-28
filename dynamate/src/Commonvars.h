#ifndef COMMONVARS_H
#define COMMONVARS_H

#include <stdint.h>
#include "Defines.h"

extern int GameState;
extern int framecount;
extern uint8_t debugMode;
extern uint8_t currButtons, prevButtons;

//the level picked or being played, 0 to LEVELS - 1
extern uint8_t level;
//levels that can be played, the first ones up to this; one more opens with every level solved
extern uint8_t unlocked;
//the fewest moves every level was solved in, 0 when it was not solved yet
extern uint8_t bestMoves[LEVELS];
//1 = sound on
extern uint8_t soundOn;
//the skin in use, SKIN_COLOR or SKIN_BLACKWHITE (see FORCESKIN in Defines.h)
extern uint8_t skin;
//puts the skin to use: the pictures and the colours below
void ApplySkin(void);

//The colours the menus and the panels are drawn in, RGB565. ApplySkin makes them white on black
//for the black & white skin
extern uint16_t ColorWhite;
extern uint16_t ColorBlack;
extern uint16_t ColorGrey;
extern uint16_t ColorDark;
extern uint16_t ColorText;
extern uint16_t ColorTitle;
extern uint16_t ColorFrame;
extern uint16_t ColorPanel;

//true on the frame a button went down
#define PRESSED(b) ((currButtons & (b)) && !(prevButtons & (b)))
#define HELD(b) (currButtons & (b))

#endif
