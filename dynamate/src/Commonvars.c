#include "Platform.h"
#include "Commonvars.h"
#include "Defines.h"
#include "Gfx.h"

int GameState = GSIntro;
int framecount = 0;
uint8_t debugMode = 0;
uint8_t currButtons = 0, prevButtons = 0;

uint8_t level = 0;
uint8_t unlocked = 1;
uint8_t bestMoves[LEVELS];
uint8_t soundOn = 1;
uint8_t skin = (FORCESKIN < 0) ? SKIN_COLOR : FORCESKIN;

//RGB565, written out rather than asked of the display: these are set before the display exists.
//The colour skin's, until ApplySkin says otherwise; the browns of the original's sandy panel
uint16_t ColorWhite = 0xFFFF;
uint16_t ColorBlack = 0x0000;
uint16_t ColorGrey = 0x8410;   //128,128,128 the menu entries not picked
uint16_t ColorDark = 0x3186;   //48,48,48
uint16_t ColorText = 0xFFFF;
uint16_t ColorTitle = 0xFEA0;  //255,212,0
uint16_t ColorFrame = 0xC5CE;  //192,184,112 the sand of the original's panel
uint16_t ColorPanel = 0x30E2;  //48,28,16 the inside of the panels, dark brown

void ApplySkin(void)
{
	if (FORCESKIN >= 0)
		skin = FORCESKIN;
	const bool bw = (skin == SKIN_BLACKWHITE);
	Gfx_SetBlackWhite(bw);
	//Black & white shows a pixel white when its colour is brighter than mid grey and a pattern of
	//the two in between, which would turn the grey of the menu entries not picked into a pattern
	//nobody can read: everything of the menus and panels is white on black there
	ColorGrey = bw ? 0xFFFF : 0x8410;
	ColorDark = bw ? 0x0000 : 0x3186;
	ColorTitle = bw ? 0xFFFF : 0xFEA0;
	ColorFrame = bw ? 0xFFFF : 0xC5CE;
	ColorPanel = bw ? 0x0000 : 0x30E2;
}
