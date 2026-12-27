#include <stdio.h>
#include <string.h>
#include "Commonvars.h"
#include "SaveData.h"
#include "Game.h"
#include "Titlescreen.h"
#include "GameFuncs.h"

//two lines on what each mode is, as the original's list of game modes
static const char* const modeText[MAX_GAME_MODES][2] = {
	{ "Cave narrows",    "Blocks, slow" },
	{ "Fixed cave",      "Speeds up" },
	{ "2 blocks",        "Speeds up" },
	{ "Cave narrows",    "Speeds up" },
	{ "Collect squares", "Miss one: over" },
};

static void LevelName(char* out, size_t size, int lvl)
{
	if (lvl == LEVEL_RND1)
		snprintf(out, size, "Rnd1");
	else if (lvl == LEVEL_RND2)
		snprintf(out, size, "Rnd2");
	else
		snprintf(out, size, "%d", lvl);
}

//the menu's box over the cave
#define BOX_X 6
#define BOX_Y (PLAY_TOP + 5)
#define BOX_W (WINDOW_WIDTH - 12)
#define BOX_H 106
#define TEXT_X (BOX_X + 5)
//the lines that change, each padded to this many characters so a shorter one covers a longer one
#define LINE_CHARS 18

//one line of the menu that changes, printed with its own black background: it is never cleared
//first, so nothing blinks on a device that draws straight to its display
static void PrintLine(int y, const char* text, uint16_t color)
{
	//padded by hand: the CHGame links a cut down snprintf that knows no "*" width
	char padded[LINE_CHARS + 1];
	size_t n = strlen(text);
	if (n > LINE_CHARS)
		n = LINE_CHARS;
	memcpy(padded, text, n);
	memset(padded + n, ' ', LINE_CHARS - n);
	padded[LINE_CHARS] = '\0';
	tftPrint(TEXT_X, y, padded, color, ColorBlack, 1);
}

//the parts of the menu that follow the mode and the level
static void DrawTitleValues()
{
	char text[24], lvl[8];
	int y = BOX_Y + 25;
	snprintf(text, sizeof(text), "Mode : < %c >", 'A' + gameMode);
	PrintLine(y, text, ColorText);
	y += 9;
	LevelName(lvl, sizeof(lvl), selLevel);
	snprintf(text, sizeof(text), "Level: < %s >", lvl);
	PrintLine(y, text, ColorText);
	y += 9;
	//the random choices show the score the levels above MAX_LEVEL share, RND1's levels each keep their own
	int slot = (selLevel <= LEVEL_RND2) ? 0 : selLevel;
	if (selLevel == LEVEL_RND1)
		snprintf(text, sizeof(text), "Best : per level");
	else
		snprintf(text, sizeof(text), "Best : %d", (int)highScores[gameMode][slot]);
	PrintLine(y, text, ColorText);
	y += 12;
	PrintLine(y, modeText[gameMode][0], ColorGrey);
	y += 9;
	PrintLine(y, modeText[gameMode][1], ColorGrey);
}

//the box and what never changes in it
static void DrawTitleFrame()
{
	Gfx_fillRect(BOX_X, BOX_Y, BOX_W, BOX_H, ColorBlack);
	Gfx_drawRect(BOX_X + 1, BOX_Y + 1, BOX_W - 2, BOX_H - 2, ColorText);
	tftPrint((WINDOW_WIDTH - 4 * 12 + 2) / 2, BOX_Y + 5, "WORM", ColorWall, ColorWall, 2);
	int y = BOX_Y + 76;
	tftPrint(TEXT_X, y, "A: play, hold A to", ColorText, ColorText, 1);
	y += 9;
	tftPrint(TEXT_X, y, "climb, let go to", ColorText, ColorText, 1);
	y += 9;
	tftPrint(TEXT_X, y, "fall. Dpad: choose", ColorText, ColorText, 1);
}

//the cave of what is picked, around the menu's box: it is never drawn under the box
static void DrawBackground()
{
	ResetGame(false);
	SetPlayfieldHole(BOX_X, BOX_Y, BOX_W, BOX_H);
	DrawPlayfield();
	ClearPlayfieldHole();
	DrawHud(true);
}

void TitleScreen()
{
	ProcessSound();
	bool changed = false;
	bool caveChanged = false;

	if (currButtons & BUTTON_LEFT)
	{
		if (!(prevButtons & BUTTON_LEFT))
			frameLeftStart = framecount;
		if ((unsigned)(framecount - frameLeftStart) % MenuSpeedTickVal == 0)
		{
			gameMode = (int)((unsigned)(gameMode + MAX_GAME_MODES - 1) % MAX_GAME_MODES);
			changed = caveChanged = true;
		}
	}

	if (currButtons & BUTTON_RIGHT)
	{
		if (!(prevButtons & BUTTON_RIGHT))
			frameRightStart = framecount;
		if ((unsigned)(framecount - frameRightStart) % MenuSpeedTickVal == 0)
		{
			gameMode = (int)((unsigned)(gameMode + 1) % MAX_GAME_MODES);
			changed = caveChanged = true;
		}
	}

	//the levels run RND1, RND2, 1 .. MAX_LEVEL and round again. The key repeats below divide unsigned:
	//a signed division is libgcc's __divsi3 on the Gamebuino META, which its web emulators get wrong
	if (currButtons & BUTTON_UP)
	{
		if (!(prevButtons & BUTTON_UP))
			frameUpStart = framecount;
		if ((unsigned)(framecount - frameUpStart) % MenuSpeedTickVal == 0)
		{
			selLevel = (selLevel >= MAX_LEVEL) ? LEVEL_RND1 : selLevel + 1;
			changed = caveChanged = true;
		}
	}

	if (currButtons & BUTTON_DOWN)
	{
		if (!(prevButtons & BUTTON_DOWN))
			frameDownStart = framecount;
		if ((unsigned)(framecount - frameDownStart) % MenuSpeedTickVal == 0)
		{
			selLevel = (selLevel <= LEVEL_RND1) ? MAX_LEVEL : selLevel - 1;
			changed = caveChanged = true;
		}
	}

	if ((currButtons & BUTTON_A) && !(prevButtons & BUTTON_A))
	{
		ResetGame(true);
		GameState = GSGame;
		return;
	}

	//Only drawn again when something on it changed, and then only what changed: cleared and drawn
	//every frame, it flickers on a device that draws straight to the display. Coming back from a
	//game the crash is left behind the menu, the cave of the new pick only replaces it once the pick
	//changes. The debug header is drawn over the top of the screen, so once that is turned off the
	//score bar and the box are drawn again to take it away
	static uint8_t drawnDebug = 0;
	static bool firstTime = true;
	bool frame = TitleRedraw || firstTime || (drawnDebug && !debugMode);
	if (firstTime || caveChanged)
		DrawBackground();
	else if (drawnDebug && !debugMode)
		DrawHud(true);
	if (frame)
		DrawTitleFrame();
	if (frame || changed)
		DrawTitleValues();
	firstTime = false;
	TitleRedraw = 0;
	drawnDebug = debugMode;
}
