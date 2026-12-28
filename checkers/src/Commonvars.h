#ifndef COMMONVARS_H
#define COMMONVARS_H

#include <stdint.h>
#include "Defines.h"

extern int GameState;
extern int framecount;
extern uint8_t debugMode;
extern uint8_t currButtons, prevButtons;

//the difficulty, DIFF_VERYEASY to DIFF_VERYHARD, and the computer's jump heuristic (see Ai.h)
extern uint8_t difficulty;
extern uint8_t jumpHeuristic;
//the rules played, a VARIANT_ of Board.h, and giveaway (whoever loses all their pieces wins) on or off
extern uint8_t variant;
extern uint8_t giveaway;
//the games won, lost and drawn at every difficulty
extern uint16_t gamesWon[DIFFICULTIES];
extern uint16_t gamesLost[DIFFICULTIES];
extern uint16_t gamesDrawn[DIFFICULTIES];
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
