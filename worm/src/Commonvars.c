#include "Platform.h"
#include "Commonvars.h"
#include "Defines.h"

int GameState = GSTitleScreen;
int framecount = 0;
int frameUpStart = 0, frameDownStart = 0, frameLeftStart = 0, frameRightStart = 0;
int gameMode = 0;
int selLevel = LEVEL_RND1;
uint16_t highScores[MAX_GAME_MODES][HIGHSCORE_SLOTS];
//RGB565, written out rather than asked of the display: these are set before the display exists
uint16_t ColorWhite = 0xFFFF;
uint16_t ColorBlack = 0x0000;
#if SCREENBUFFER == 1
//A 1 bpp buffer shows anything darker than mid grey as clear: the magenta worm, the dark green
//border and the grey menu would vanish into the black, so everything that has to show is white
uint16_t ColorText = 0xFFFF;
uint16_t ColorGrey = 0xFFFF;
uint16_t ColorWall = 0xFFFF;
uint16_t ColorBorder = 0xFFFF;
uint16_t ColorWorm = 0xFFFF;
uint16_t ColorObstacle = 0xFFFF;
uint16_t ColorCollectible = 0xFFFF;
#else
uint16_t ColorText = 0xFAEB;         //255,92,92, the original's text
uint16_t ColorGrey = 0x8410;         //128,128,128
uint16_t ColorWall = 0x07E0;         //0,255,0
uint16_t ColorBorder = 0x0200;       //0,66,0
uint16_t ColorWorm = 0xF81F;         //255,0,255
uint16_t ColorObstacle = 0x07FF;     //0,255,255
uint16_t ColorCollectible = 0xFFE0;  //255,255,0
#endif
uint8_t debugMode = 0;
uint8_t TitleRedraw = 1;
uint8_t currButtons = 0, prevButtons = 0;
