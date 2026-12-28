#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "SaveData.h"
#include "Sprites.h"
#include "dynamate_base.h"
#include "Levels.h"
#include "Game.h"
#include "Menus.h"

// ===========================================================================
// The menus, laid out like the Playdate version's: a panel with the entries in it, the one picked
// white and the others grey. The level select shows the level itself behind the panels, as the
// Playdate version does
// ===========================================================================

// ---------------------------------------------------------------------------
// What the menus are drawn with
// ---------------------------------------------------------------------------

void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h)
{
	Gfx_Rect(x, y, w, h, ColorPanel);
	Gfx_Frame(x, y, w, h, ColorFrame);
	Gfx_Frame((int16_t)(x + 2), (int16_t)(y + 2), (int16_t)(w - 4), (int16_t)(h - 4), ColorDark);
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

bool ListInput(uint8_t* sel, uint8_t count)
{
	if (MenuRepeat(BUTTON_UP))
		*sel = (uint8_t)((*sel + count - 1u) % count);
	else if (MenuRepeat(BUTTON_DOWN))
		*sel = (uint8_t)((*sel + 1u) % count);
	else
		return false;
	return true;
}

#define LINE_H 9
#define MAX_LINES 24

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

int16_t Approach(int16_t pos, int16_t target)
{
	//no division of a signed number: the distance is worked out without its sign
	if (pos < target)
	{
		const uint16_t d = (uint16_t)(target - pos);
		return (int16_t)(pos + ((d >> 2) ? (d >> 2) : 1));
	}
	if (pos > target)
	{
		const uint16_t d = (uint16_t)(pos - target);
		return (int16_t)(pos - ((d >> 2) ? (d >> 2) : 1));
	}
	return pos;
}

// ---------------------------------------------------------------------------
// The rules: the original's panel on the right of the field, a page at a time
// ---------------------------------------------------------------------------

//a piece twice as big, fixed (frame 0) or movable (frame 1)
static void Piece(const GfxSheet* sheet, uint8_t frame, int16_t x, int16_t y)
{
	Gfx_Sprite(sheet, frame, x, y, GFX_SCALE2);
}

//"a -> b": a moving piece blows up the one it runs into, and itself. NULL is any piece
static void Rule(int16_t x, int16_t y, const GfxSheet* from, const GfxSheet* to)
{
	if (from)
		Piece(from, 1, (int16_t)(x + 34), y);
	else
		Gfx_Text((int16_t)(x + 33), (int16_t)(y + 4), "ANY", ColorText, 0);
	Gfx_Text((int16_t)(x + 57), (int16_t)(y + 4), "->", ColorTitle, 0);
	if (to)
		Piece(to, 0, (int16_t)(x + 76), y);
	else
		Gfx_Text((int16_t)(x + 75), (int16_t)(y + 4), "ANY", ColorText, 0);
}

//a special piece (or two), what it does next to it
static void Special(int16_t x, int16_t y, const GfxSheet* a, const GfxSheet* b, const char* text)
{
	Piece(a, 0, (int16_t)(x + 6), y);
	if (b)
		Piece(b, 0, (int16_t)(x + 24), y);
	Gfx_Text((int16_t)(x + 46), (int16_t)(y + 4), text, ColorText, 0);
}

static const char* const ruleTitles[RULE_PAGES] = { "Colours", "Pieces", "Special", "Buttons" };

void DrawRules(int16_t x, uint8_t page)
{
	DrawPanel(x, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
	Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 5, ruleTitles[page], ColorTitle, 0);
	Gfx_Text((int16_t)(x + 6), 5, "<", ColorTitle, 0);
	Gfx_Text((int16_t)(x + 117), 5, ">", ColorTitle, 0);
	switch (page)
	{
		case 0:
			Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 16, "Run into to blow up", ColorWhite, 0);
			Rule(x, 27, &sprPiece_green, &sprPiece_blue);
			Rule(x, 45, &sprPiece_blue, &sprPiece_red);
			Rule(x, 63, &sprPiece_red, &sprPiece_green);
			Rule(x, 81, NULL, &sprPiece_yellow);
			Rule(x, 99, &sprPiece_black, NULL);
			break;
		case 1:
			Piece(&sprPiece_red, 0, (int16_t)(x + 8), 17);
			Gfx_Text((int16_t)(x + 30), 16, "Stuck", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 30), 25, "never moves", ColorText, 0);
			Piece(&sprPiece_red, 1, (int16_t)(x + 8), 39);
			Gfx_Text((int16_t)(x + 30), 38, "Mobile", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 30), 47, "slides on", ColorText, 0);
			Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 61, "Chain Effect", ColorWhite, 0);
			Piece(&sprPiece_green, 1, (int16_t)(x + 22), 72);
			Gfx_Text((int16_t)(x + 41), 76, "->", ColorTitle, 0);
			Piece(&sprPiece_blue, 0, (int16_t)(x + 56), 72);
			Piece(&sprPiece_blue, 0, (int16_t)(x + 72), 72);
			Piece(&sprPiece_blue, 0, (int16_t)(x + 88), 72);
			Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 96, "Blow up every", ColorText, 0);
			Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 105, "coloured piece", ColorText, 0);
			break;
		case 2:
			Special(x, 16, &sprPiece_tele1, &sprPiece_tele2, "teleport");
			Special(x, 34, &sprPiece_hori, &sprPiece_vert, "one way only");
			Special(x, 52, &sprPiece_rotcw, &sprPiece_rotccw, "turn it");
			Special(x, 70, &sprPiece_rotcol, NULL, "next colour");
			Special(x, 88, &sprPiece_gray, NULL, "wall");
			Special(x, 106, &sprPiece_die, NULL, "hit = fail");
			break;
		default:
			Gfx_Text((int16_t)(x + 8), 18, "D-pad", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 8), 27, "moves the cursor", ColorText, 0);
			Gfx_Text((int16_t)(x + 8), 42, "A + Direction", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 8), 51, "moves the piece", ColorText, 0);
			Gfx_Text((int16_t)(x + 8), 66, "B", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 8), 75, "the game menu", ColorText, 0);
			Gfx_Text((int16_t)(x + 8), 90, "A + B", ColorWhite, 0);
			Gfx_Text((int16_t)(x + 8), 99, "these rules", ColorText, 0);
			break;
	}
}

bool RulesInput(uint8_t* page, int16_t* x)
{
	for (uint8_t i = 0; i < LOGIC_STEPS; i++)
		*x = Approach(*x, 0);
	if (MenuRepeat(BUTTON_RIGHT))
	{
		*page = (uint8_t)((*page + 1u) % RULE_PAGES);
		*x = WINDOW_WIDTH;
		PlaySound(sndSelect);
	}
	else if (MenuRepeat(BUTTON_LEFT))
	{
		*page = (uint8_t)((*page + RULE_PAGES - 1u) % RULE_PAGES);
		*x = -WINDOW_WIDTH;
		PlaySound(sndSelect);
	}
	return PRESSED(BUTTON_A) || PRESSED(BUTTON_B);
}

// ---------------------------------------------------------------------------
// The intro: the Playdate version's pages but the one about its music
// ---------------------------------------------------------------------------

#define INTRO_PAGE (LOGIC_RATE * 2)
static uint16_t introTicks = 0;

void Intro(void)
{
	Gfx_BeginFrame(ColorBlack);
	const uint16_t page = (uint16_t)((uint32_t)introTicks / (uint32_t)INTRO_PAGE);
	switch (page)
	{
		case 0:
			TextC(44, "Willems Soft", ColorWhite);
			TextC(60, "Presents", ColorWhite);
			break;
		case 1:
			TextC(30, "A Game From", ColorWhite);
			TextC(46, "Bjorn Kalzen", ColorTitle);
			TextC(58, "and", ColorWhite);
			TextC(70, "Jonas Norberg", ColorTitle);
			break;
		default:
			TextC(40, "Thanks to", ColorWhite);
			TextC(54, "Flavor", ColorTitle);
			TextC(68, "for his code", ColorWhite);
			TextC(78, "and sounds", ColorWhite);
			break;
	}
	introTicks = (uint16_t)(introTicks + LOGIC_STEPS);
	if ((introTicks >= INTRO_PAGE * 3) || PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
		GoToTitleScreen();
	Gfx_EndFrame();
	ProcessSound();
}

// ---------------------------------------------------------------------------
// The title screen and its menus
// ---------------------------------------------------------------------------

#define MENU_MAIN 0
#define MENU_RULES 1
#define MENU_OPTIONS 2
#define MENU_CREDITS 3

#define MAIN_ITEMS 4
static const char* const mainItems[MAIN_ITEMS] = { "Play", "Game Play", "Options", "Credits" };
//sound, the skin when there are two to pick from, forgetting the progress
#define OPTION_ITEMS ((FORCESKIN < 0) ? 3 : 2)
#define OPTION_RESET (OPTION_ITEMS - 1)

static const char creditsText[] =
	"Dynamate for 128x128 screens by Willems Davy, a port of his Playdate and GP2X versions of "
	"the game.\n\n"
	"The Dynamate engine and levels by Bjorn Kalzen and Jonas Norberg.\n\n"
	"The pieces are made from the Gamebuino AKA version's, a modified version of the graphics "
	"Flavor made for the GP32 version.";

static uint8_t menu = MENU_MAIN;
static uint8_t mainSel = 0;
static uint8_t optionSel = 0;
static uint32_t menuTicks = 0;
//frames "Progress reset" still shows
static uint8_t resetFrames = 0;
static uint8_t rulePage = 0;
static int16_t rulesX = WINDOW_WIDTH;
//the panel of the menus sliding up
static int16_t menuY = WINDOW_HEIGHT;

static void SetMenu(uint8_t m)
{
	menu = m;
	menuTicks = 0;
}

void GoToTitleScreen(void)
{
	GameState = GSTitleScreen;
	SetMenu(MENU_MAIN);
	menuY = WINDOW_HEIGHT;
}

//the title, the three balls of the original's logo under it
static void DrawLogo(void)
{
	Gfx_TextOutlined(16, 6, "DYNAMATE", ColorTitle, ColorBlack, GFX_SCALE2);
	Gfx_Sprite(&sprBall, 0, 50, 24, 0);
	Gfx_Sprite(&sprBall, 1, 64, 24, 0);
	Gfx_Sprite(&sprBall, 2, 57, 34, 0);
}

static void DrawHint(const char* hint)
{
	TextC((int16_t)(menuY + 64), hint, ColorGrey);
}

void TitleScreen(void)
{
	Gfx_BeginFrame(ColorBlack);
	menuTicks += LOGIC_STEPS;
	if (menu == MENU_RULES)
	{
		DrawRules(rulesX, rulePage);
		if (RulesInput(&rulePage, &rulesX))
		{
			PlaySound(sndBack);
			SetMenu(MENU_MAIN);
		}
	}
	else
	{
		Gfx_Pattern(&sprFloor, 0, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, 0);
		DrawLogo();
		for (uint8_t i = 0; i < LOGIC_STEPS; i++)
			menuY = Approach(menuY, 52);
		DrawPanel(4, menuY, 120, 74);
		switch (menu)
		{
			case MENU_OPTIONS:
			{
				const char* items[3] = { soundOn ? "Sound: On" : "Sound: Off",
					(skin == SKIN_BLACKWHITE) ? "Skin: B&W" : "Skin: Color", "Reset Progress" };
				if (OPTION_ITEMS == 2)
					items[1] = items[2];
				TextC((int16_t)(menuY + 5), "Options", ColorTitle);
				DrawList(items, OPTION_ITEMS, optionSel, (int16_t)(menuY + 18), 12);
				if (resetFrames)
				{
					resetFrames--;
					TextC((int16_t)(menuY + 54), "Progress reset", ColorTitle);
				}
				DrawHint("A:change B:back");
				if (ListInput(&optionSel, OPTION_ITEMS))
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
					resetProgress();
					level = 0;
					resetFrames = 2 * FRAMERATE;
				}
				break;
			}
			case MENU_CREDITS:
			{
				TextC((int16_t)(menuY + 5), "Credits", ColorTitle);
				DrawScrollText(10, (int16_t)(menuY + 16), 108, 45, creditsText, menuTicks, ColorText);
				DrawHint("A/B:back");
				if (PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
				{
					PlaySound(sndBack);
					SetMenu(MENU_MAIN);
				}
				break;
			}
			default:
			{
				DrawList(mainItems, MAIN_ITEMS, mainSel, (int16_t)(menuY + 8), 13);
				DrawHint("A:select");
				if (ListInput(&mainSel, MAIN_ITEMS))
					PlaySound(sndSelect);
				if (PRESSED(BUTTON_A))
				{
					PlaySound(sndConfirm);
					switch (mainSel)
					{
						case 0:
							//the last level that is open, or the one played last
							GoToLevelSelect((level < unlocked) ? level : (uint8_t)(unlocked - 1));
							break;
						case 1:
							SetMenu(MENU_RULES);
							rulePage = 0;
							rulesX = WINDOW_WIDTH;
							break;
						case 2:
							SetMenu(MENU_OPTIONS);
							optionSel = 0;
							break;
						default:
							SetMenu(MENU_CREDITS);
							break;
					}
				}
				break;
			}
		}
	}
	if (GameState == GSTitleScreen)
		Gfx_EndFrame();
	ProcessSound();
}

// ---------------------------------------------------------------------------
// Picking a level: the level itself, its name over it and how it went under it
// ---------------------------------------------------------------------------

static uint8_t selLevel = 0;
static int16_t bannerSlide = 0;

void GoToLevelSelect(uint8_t lvl)
{
	selLevel = (lvl < LEVELS) ? lvl : 0;
	bannerSlide = 0;
	GameState = GSLevelSelect;
}

void LevelSelect(void)
{
	char text[24];
	Gfx_BeginFrame(ColorBlack);
	if (MenuRepeat(BUTTON_RIGHT) || MenuRepeat(BUTTON_DOWN))
	{
		selLevel = (uint8_t)((selLevel + 1u) % LEVELS);
		PlaySound(sndSelect);
	}
	else if (MenuRepeat(BUTTON_LEFT) || MenuRepeat(BUTTON_UP))
	{
		selLevel = (uint8_t)((selLevel + LEVELS - 1u) % LEVELS);
		PlaySound(sndSelect);
	}
	const bool open = (selLevel < unlocked);
	if (PRESSED(BUTTON_B))
	{
		PlaySound(sndBack);
		GoToTitleScreen();
	}
	else if (PRESSED(BUTTON_A))
	{
		if (open)
		{
			PlaySound(sndConfirm);
			StartLevel(selLevel);
		}
		else
			PlaySound(sndError);
	}
	if (GameState == GSLevelSelect)
	{
		for (uint8_t i = 0; i < LOGIC_STEPS; i++)
			bannerSlide = Approach(bannerSlide, 24);
		DrawField(dml_levels[selLevel].field);
		//the name at the top
		const int16_t top = (int16_t)(bannerSlide - 24);
		DrawPanel(0, top, WINDOW_WIDTH, 24);
		strcpy(text, "Level ");
		IntToStr(&text[6], selLevel + 1);
		strcat(text, "/");
		IntToStr(&text[strlen(text)], LEVELS);
		TextC((int16_t)(top + 4), text, ColorTitle);
		TextC((int16_t)(top + 13), dml_levels[selLevel].name, ColorWhite);
		//how it went at the bottom
		const int16_t bottom = (int16_t)(WINDOW_HEIGHT - bannerSlide);
		DrawPanel(0, bottom, WINDOW_WIDTH, 24);
		if (!open)
			strcpy(text, "Locked");
		else if (bestMoves[selLevel])
		{
			strcpy(text, "Best ");
			IntToStr(&text[5], bestMoves[selLevel]);
			strcat(text, " moves");
		}
		else
			strcpy(text, "Not solved yet");
		TextC((int16_t)(bottom + 4), text, open ? ColorText : ColorTitle);
		TextC((int16_t)(bottom + 13), open ? "A:play  B:back" : "B:back", ColorGrey);
		Gfx_Text(5, (int16_t)(bottom + 8), "<", ColorTitle, 0);
		Gfx_Text(118, (int16_t)(bottom + 8), ">", ColorTitle, 0);
		if (!open)
		{
			DrawPanel(36, 54, 56, 20);
			TextC(60, "Locked", ColorTitle);
		}
		Gfx_EndFrame();
	}
	ProcessSound();
}
