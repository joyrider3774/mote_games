#ifndef COMMONVARS_H
#define COMMONVARS_H

#include <stdint.h>
#include "Defines.h"

extern int GameState;
extern int framecount;
extern uint8_t debugMode;
//set to have the title screen drawn again in full the next time it runs
extern uint8_t TitleRedraw;
extern uint8_t currButtons, prevButtons;
extern int frameUpStart, frameDownStart, frameLeftStart, frameRightStart;

//the mode (0 = A .. 4 = E) and the level picked on the title screen: LEVEL_RND1, LEVEL_RND2 or 1 to
//MAX_LEVEL
extern int gameMode;
extern int selLevel;
//the high scores, one per mode and level, slot 0 shared by every random level above MAX_LEVEL
extern uint16_t highScores[MAX_GAME_MODES][HIGHSCORE_SLOTS];

extern uint16_t ColorWhite;
extern uint16_t ColorBlack;
extern uint16_t ColorText;
extern uint16_t ColorGrey;
extern uint16_t ColorWall;
extern uint16_t ColorBorder;
extern uint16_t ColorWorm;
extern uint16_t ColorObstacle;
extern uint16_t ColorCollectible;

#endif
