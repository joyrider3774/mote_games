#include "Platform.h"
#include "Commonvars.h"
#include "Defines.h"
#include "Gfx.h"

int GameState = GSIntro;
int framecount = 0;
uint8_t debugMode = 0;
uint8_t currButtons = 0, prevButtons = 0;

uint8_t gameMode = GM_LIVES;
uint8_t activeGame = 0;
int32_t score = 0;
int32_t carouselScore = 0;
int32_t highScores[GAMES][MODES];
int32_t carouselHighScore = 0;
uint8_t soundOn = 1;

uint8_t skin = (FORCESKIN < 0) ? SKIN_COLOR : FORCESKIN;

//RGB565, written out rather than asked of the display: these are set before the display exists.
//The colour skin's, until ApplySkin says otherwise
uint16_t ColorWhite = 0xFFFF;
uint16_t ColorBlack = 0x0000;
uint16_t ColorGrey = 0x8410;   //128,128,128 the menu entries not picked
uint16_t ColorDark = 0x3186;   //48,48,48
uint16_t ColorText = 0xFFFF;
uint16_t ColorTitle = 0xFEA0;  //255,212,0
uint16_t ColorFrame = 0x2D7F;  //40,172,255
uint16_t ColorPanel = 0x0886;  //8,16,48 the inside of the menu frame
uint16_t ColorHud = 0x0000;

void ApplySkin(void)
{
	if (FORCESKIN >= 0)
		skin = FORCESKIN;
	const bool bw = (skin == SKIN_BLACKWHITE);
	Gfx_SetBlackWhite(bw);
	//Black & white shows a pixel white when its colour is brighter than mid grey and a pattern of
	//the two in between, which would turn the grey of the menu entries not picked into a pattern
	//nobody can read: everything of the menus and the score bar is white on black there
	ColorGrey = bw ? 0xFFFF : 0x8410;
	ColorDark = bw ? 0x0000 : 0x3186;
	ColorTitle = bw ? 0xFFFF : 0xFEA0;
	ColorFrame = bw ? 0xFFFF : 0x2D7F;
	ColorPanel = bw ? 0x0000 : 0x0886;
}
