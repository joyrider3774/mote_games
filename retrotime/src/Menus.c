#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "Texts.h"
#include "SaveData.h"
#include "Game.h"
#include "Menus.h"

// ===========================================================================
// The menus, laid out like the Playdate version's: a frame with the title over it and the entries
// in it, the one picked white and the others grey, without the original's games playing behind
// ===========================================================================

//which menu shows
#define MENU_MAIN 0
#define MENU_MODE 1
#define MENU_GAME 2
#define MENU_SCORES 3
#define MENU_HELP 4
#define MENU_OPTIONS 5
#define MENU_CREDITS 6

#define MAIN_ITEMS 5
static const char* const mainItems[MAIN_ITEMS] = { "Start", "High Scores", "Help", "Options", "Credits" };
//sound, the skin when there are two to pick from, resetting the high scores
#define OPTION_ITEMS ((FORCESKIN < 0) ? 3 : 2)
#define OPTION_RESET (OPTION_ITEMS - 1)

static uint8_t menu = MENU_MAIN;
static uint8_t mainSel = 0;
static uint8_t optionSel = 0;
//frames the current menu has shown, for the text that scrolls by itself
static uint32_t menuTicks = 0;
//frames "Scores reset" still shows
static uint8_t resetFrames = 0;

static uint16_t introTicks = 0;

//the results
static bool newHigh = false;
static bool newCarouselHigh = false;
static uint8_t resultFrames = 0;

#define LINE_H 9
#define MAX_LINES 40

void DrawScrollText(int16_t x, int16_t y, int16_t w, int16_t h, const char* text, uint32_t ticks, uint16_t color)
{
	uint16_t starts[MAX_LINES];
	uint8_t lens[MAX_LINES];
	char line[24];
	uint8_t maxChars = (uint8_t)((uint16_t)(w + 1) / 6u);
	if (maxChars > sizeof(line) - 1)
		maxChars = sizeof(line) - 1;
	const uint8_t n = WrapText(text, maxChars, starts, lens, MAX_LINES);
	const int16_t total = (int16_t)(n * LINE_H);
	int16_t offset = 0;
	if (total > h)
	{
		//still at the top for 2 seconds, a pixel every other frame up to the end, 2 seconds there
		const uint32_t range = (uint32_t)(total - h);
		const uint32_t pause = 2 * LOGIC_RATE;
		const uint32_t t = ticks % (pause + range * 2 + pause);
		if (t < pause)
			offset = 0;
		else if (t < pause + range * 2)
			offset = (int16_t)((t - pause) >> 1);
		else
			offset = (int16_t)range;
	}
	Gfx_Clip(x, y, w, h);
	for (uint8_t i = 0; i < n; i++)
	{
		const int16_t ly = (int16_t)(y + i * LINE_H - offset);
		if ((ly + LINE_H <= y) || (ly >= y + h))
			continue;
		memcpy(line, &text[starts[i]], lens[i]);
		line[lens[i]] = '\0';
		Gfx_Text(x, ly, line, color, 0);
	}
	Gfx_NoClip();
}

void GoToTitleScreen(void)
{
	StopSound();
	GameState = GSTitleScreen;
	menu = MENU_MAIN;
	menuTicks = 0;
}

static void SetMenu(uint8_t m)
{
	menu = m;
	menuTicks = 0;
}

// ===========================================================================
// The intro
// ===========================================================================

//as long as the original's two pages of 75 frames
#define INTRO_PAGE (LOGIC_RATE * 5)

void Intro(void)
{
	Gfx_BeginFrame(ColorBlack);
	//the original's two pages, on one
	TextC(16, "Willems Davy", ColorWhite);
	TextC(26, "presents", ColorGrey);
	Gfx_TextOutlined(5, 44, "RETRO TIME", ColorTitle, ColorBlack, GFX_SCALE2);
	TextC(72, "8 retro based games", ColorWhite);
	TextC(84, "in 3 game modes", ColorWhite);
	introTicks += LOGIC_STEPS;
	if ((introTicks >= INTRO_PAGE) || PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
		GoToTitleScreen();
	Gfx_EndFrame();
	ProcessSound();
}

// ===========================================================================
// The title screen and its menus
// ===========================================================================

static void DrawFrame(const char* title)
{
	Gfx_TextOutlined(5, 4, "RETRO TIME", ColorTitle, ColorBlack, GFX_SCALE2);
	DrawPanel(2, 22, 124, 104);
	if (title)
		TextC(27, title, ColorTitle);
}

static void DrawHint(const char* hint)
{
	TextC(116, hint, ColorGrey);
}

void DrawList(const char* const* entries, uint8_t count, uint8_t sel, int16_t y, int16_t spacing)
{
	for (uint8_t i = 0; i < count; i++)
	{
		const int16_t ly = (int16_t)(y + i * spacing);
		TextC(ly, entries[i], (i == sel) ? ColorWhite : ColorGrey);
		if (i == sel)
			Gfx_Text((int16_t)(HALFWINDOWWIDTH - (Gfx_TextWidth(entries[i], 0) >> 1) - 10), ly, ">", ColorTitle, 0);
	}
}

//the two buttons step a value that goes round from 0 to count - 1 down and up
static bool Step(uint8_t* value, uint8_t count, uint8_t down, uint8_t up)
{
	if (MenuRepeat(down))
		*value = (uint8_t)((*value + count - 1u) % count);
	else if (MenuRepeat(up))
		*value = (uint8_t)((*value + 1u) % count);
	else
		return false;
	return true;
}

#define Cycle(v, n) Step((v), (n), BUTTON_LEFT, BUTTON_RIGHT)
#define UpDown(v, n) Step((v), (n), BUTTON_UP, BUTTON_DOWN)

static void ScoreLine(int16_t y, const char* label, int32_t value, uint16_t color)
{
	char num[12];
	IntToStr(num, value);
	Gfx_Text(10, y, label, color, 0);
	Gfx_Text((int16_t)(118 - Gfx_TextWidth(num, 0)), y, num, color, 0);
}

void TitleScreen(void)
{
	Gfx_BeginFrame(ColorBlack);
	menuTicks += LOGIC_STEPS;
	switch (menu)
	{
		case MENU_MODE:
		{
			DrawFrame("Game Mode");
			DrawList(modeNames, MODES, gameMode, 40, 11);
			DrawScrollText(8, 76, 112, 36, modeHelp[gameMode], menuTicks, ColorText);
			DrawHint("A:select B:back");
			if (UpDown(&gameMode, MODES))
			{
				PlaySound(sndSelect);
				menuTicks = 0;
			}
			if (PRESSED(BUTTON_B))
			{
				PlaySound(sndBack);
				SetMenu(MENU_MAIN);
			}
			else if (PRESSED(BUTTON_A))
			{
				PlaySound(sndConfirm);
				if (gameMode == GM_CAROUSEL)
				{
					//the carousel plays every game from the first
					carouselScore = 0;
					StartGame(0);
				}
				else
					SetMenu(MENU_GAME);
			}
			break;
		}
		case MENU_GAME:
		{
			char text[24];
			DrawFrame(modeNames[gameMode]);
			TextC(40, gameNames[activeGame], ColorWhite);
			Gfx_Text(8, 40, "<", ColorTitle, 0);
			Gfx_Text(115, 40, ">", ColorTitle, 0);
			strcpy(text, "High Score ");
			IntToStr(&text[11], highScores[activeGame][gameMode]);
			TextC(61, text, ColorTitle);
			DrawScrollText(8, 73, 112, 39, gameHelp[activeGame], menuTicks, ColorText);
			DrawHint("A:play B:back");
			if (Cycle(&activeGame, GAMES))
			{
				PlaySound(sndSelect);
				menuTicks = 0;
			}
			if (PRESSED(BUTTON_B))
			{
				PlaySound(sndBack);
				SetMenu(MENU_MODE);
			}
			else if (PRESSED(BUTTON_A))
			{
				PlaySound(sndConfirm);
				StartGame(activeGame);
			}
			break;
		}
		case MENU_SCORES:
		{
			DrawFrame("High Scores");
			TextC(40, gameNames[activeGame], ColorWhite);
			Gfx_Text(8, 40, "<", ColorTitle, 0);
			Gfx_Text(115, 40, ">", ColorTitle, 0);
			ScoreLine(54, "Carousel", highScores[activeGame][GM_CAROUSEL], ColorText);
			ScoreLine(65, "Lives", highScores[activeGame][GM_LIVES], ColorText);
			ScoreLine(76, "Time Attack", highScores[activeGame][GM_TIMEATTACK], ColorText);
			TextC(92, "Carousel total", ColorTitle);
			{
				char num[12];
				IntToStr(num, carouselHighScore);
				TextC(102, num, ColorWhite);
			}
			DrawHint("B:back");
			if (Cycle(&activeGame, GAMES) || PRESSED(BUTTON_A))
			{
				if (PRESSED(BUTTON_A))
					activeGame = (uint8_t)((activeGame + 1u) % GAMES);
				PlaySound(sndSelect);
			}
			if (PRESSED(BUTTON_B))
			{
				PlaySound(sndBack);
				SetMenu(MENU_MAIN);
			}
			break;
		}
		case MENU_HELP:
		case MENU_CREDITS:
		{
			DrawFrame((menu == MENU_HELP) ? "Help" : "Credits");
			DrawScrollText(8, 38, 112, 76, (menu == MENU_HELP) ? helpText : creditsText, menuTicks, ColorText);
			DrawHint("A/B:back");
			if (PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
			{
				PlaySound(sndBack);
				SetMenu(MENU_MAIN);
			}
			break;
		}
		case MENU_OPTIONS:
		{
			const char* items[3] = { soundOn ? "Sound: On" : "Sound: Off",
				(skin == SKIN_BLACKWHITE) ? "Skin: B&W" : "Skin: Color", "Reset Scores" };
			if (OPTION_ITEMS == 2)
				items[1] = items[2];
			DrawFrame("Options");
			DrawList(items, OPTION_ITEMS, optionSel, 48, 14);
			if (resetFrames)
			{
				resetFrames--;
				TextC(98, "Scores reset", ColorTitle);
			}
			DrawHint("A:select B:back");
			if (UpDown(&optionSel, OPTION_ITEMS))
				PlaySound(sndSelect);
			const bool toggle = PRESSED(BUTTON_LEFT) || PRESSED(BUTTON_RIGHT) || PRESSED(BUTTON_A);
			if (toggle && (optionSel == 0))
				soundOn = soundOn ? 0 : 1;
			if (toggle && (optionSel == 1) && (optionSel != OPTION_RESET))
			{
				skin = (skin == SKIN_BLACKWHITE) ? SKIN_COLOR : SKIN_BLACKWHITE;
				ApplySkin();
			}
			if (toggle && (optionSel != OPTION_RESET))
				PlaySound(sndSelect);
			if (PRESSED(BUTTON_B))
			{
				PlaySound(sndBack);
				saveSaveState();
				SetMenu(MENU_MAIN);
			}
			else if (PRESSED(BUTTON_A) && (optionSel == OPTION_RESET))
			{
				PlaySound(sndConfirm);
				resetHighScores();
				resetFrames = 2 * FRAMERATE;
			}
			break;
		}
		default:
		{
			DrawFrame(NULL);
			DrawList(mainItems, MAIN_ITEMS, mainSel, 38, 14);
			DrawHint("A:select");
			if (UpDown(&mainSel, MAIN_ITEMS))
				PlaySound(sndSelect);
			if (PRESSED(BUTTON_A))
			{
				PlaySound(sndConfirm);
				switch (mainSel)
				{
					case 0: SetMenu(MENU_MODE); break;
					case 1: SetMenu(MENU_SCORES); break;
					case 2: SetMenu(MENU_HELP); break;
					case 3: SetMenu(MENU_OPTIONS); optionSel = 0; break;
					default: SetMenu(MENU_CREDITS); break;
				}
			}
			break;
		}
	}
	if (GameState == GSTitleScreen)
		Gfx_EndFrame();
	ProcessSound();
}

// ===========================================================================
// The results after a game
// ===========================================================================

void InitSubScore(void)
{
	resultFrames = 0;
	newHigh = false;
	newCarouselHigh = false;
	if (gameMode == GM_CAROUSEL)
	{
		carouselScore += score;
		if (carouselScore > carouselHighScore)
		{
			carouselHighScore = carouselScore;
			newCarouselHigh = true;
		}
	}
	if (score > highScores[activeGame][gameMode])
	{
		highScores[activeGame][gameMode] = score;
		newHigh = true;
	}
	if (newHigh || newCarouselHigh)
		saveSaveState();
	PlaySoundPriority(sndScore);
}

static void ResultLine(int16_t y, const char* label, int32_t value, bool medal)
{
	ScoreLine(y, label, value, medal ? ColorTitle : ColorText);
	if (medal)
		//right after the label, inside the panel
		Gfx_Text((int16_t)(10 + Gfx_TextWidth(label, 0) + 4), y, "*", ColorTitle, 0);
}

void SubScoreScreen(void)
{
	Gfx_BeginFrame(ColorBlack);
	DrawActiveGame();
	DrawHud();
	//the game stays a moment before the results cover it
	if (resultFrames < FRAMERATE / 2)
		resultFrames++;
	else
	{
		const bool last = (gameMode != GM_CAROUSEL) || (activeGame == GAMES - 1);
		DrawPanel(4, 14, 120, 108);
		TextC(19, ((gameMode == GM_CAROUSEL) && last) ? "Final Results" : "Results", ColorTitle);
		TextC(31, gameNames[activeGame], ColorWhite);
		TextC(41, modeNames[gameMode], ColorGrey);
		ResultLine(55, "Score", score, false);
		ResultLine(65, newHigh ? "New High" : "High Score", highScores[activeGame][gameMode], newHigh);
		if (gameMode == GM_CAROUSEL)
		{
			ResultLine(80, "Total", carouselScore, false);
			ResultLine(90, newCarouselHigh ? "New Best" : "Best Total", carouselHighScore, newCarouselHigh);
		}
		if ((gameMode == GM_CAROUSEL) && !last)
		{
			char text[24];
			strcpy(text, "A: ");
			strcat(text, gameNames[activeGame + 1]);
			TextC(111, text, ColorGrey);
		}
		else
			TextC(111, "A: title screen", ColorGrey);
		if (PRESSED(BUTTON_A))
		{
			PlaySound(sndConfirm);
			if (!last)
				StartGame((uint8_t)(activeGame + 1));
			else
				GoToTitleScreen();
		}
	}
	if (GameState == GSSubScore)
		Gfx_EndFrame();
	ProcessSound();
}
