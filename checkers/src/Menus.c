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
#include "Board.h"
#include "Game.h"
#include "Menus.h"

// ===========================================================================
// The menus, laid out like the Playdate version's on its wood: a panel with the entries in it, the one
// picked white and the others grey
// ===========================================================================

const char* const difficultyNames[DIFFICULTIES] = { "Very Easy", "Easy", "Hard", "Very Hard" };

// ---------------------------------------------------------------------------
// What the menus are drawn with
// ---------------------------------------------------------------------------

void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h)
{
	Gfx_Rect(x, y, w, h, ColorPanel);
	Gfx_Frame(x, y, w, h, ColorFrame);
	Gfx_Frame((int16_t)(x + 2), (int16_t)(y + 2), (int16_t)(w - 4), (int16_t)(h - 4), ColorDark);
}

void DrawWood(void)
{
	if (skin == SKIN_BLACKWHITE)
		Gfx_Rect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, ColorBlack);
	else
		Gfx_Pattern(&sprWood, 0, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, 0);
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
// The rules, a page at a time
// ---------------------------------------------------------------------------

static const char* const ruleTitles[RULE_PAGES] = { "Moving", "Taking", "Winning", "Buttons" };

//the variants' names, short names (for the options) and their rules: a summary, moving and taking
const char* const variantNames[VARIANTS] = { "English draughts", "Russian draughts", "Brazilian draughts",
	"Pool checkers", "Spanish draughts", "Czech draughts", "Thai draughts", "German draughts" };
const char* const variantShortNames[VARIANTS] = { "English", "Russian", "Brazilian", "Pool", "Spanish", "Czech",
	"Thai", "German" };
static const char* const variantSummaries[VARIANTS] = {
	"English draughts, or American checkers. Men move and take forward only, kings move one square. You must "
	"take, and may choose which take to make. A man reaching the far row is crowned, and that ends his move.",
	"Men take forward and backward and kings fly: they move and take along a whole diagonal. You must take, "
	"and may choose which take to make. A man crowned while taking goes on taking as a king.",
	"The international rules on an 8x8 board. Men take forward and backward and kings fly. You must make the "
	"take that takes the most pieces. A man is crowned only if his move ends on the far row.",
	"As played in the southern United States. Men take forward and backward and kings fly. You must take, and "
	"may choose which take to make. A man is crowned only if his move ends on the far row.",
	"As played in Spain and Portugal. Men take forward only and kings fly. You must make the take that takes "
	"the most pieces, and of those the one taking the most kings.",
	"As played in the Czech Republic and Slovakia. Men take forward only and kings fly. You must take; when a "
	"king can take, a king has to, else you may choose which take to make.",
	"As played in Thailand. Each side starts with 8 men on 2 rows. Men take forward only and kings fly, but a "
	"king taking lands right behind the piece. You must take, and may choose which take to make.",
	"German draughts (Dame). Men move and take forward only and kings fly, but a king taking lands right "
	"behind the piece. You must take, and may choose which take to make." };
//The moving and taking pages are put together from these, so that what the variants share is kept once
//(the smallest devices have little room): moving is a lead (some variants have one), the start every
//one has and its own end; taking is what men take, how a king takes (the flying ones) and its own end
static const char movingStart[] = "You are white, at the bottom, and move first. A man moves one square diagonally forward. ";
static const char flyEndsMove[] = "A king flies along the diagonals. A man reaching the far row is crowned, and that ends his move.";
static const char flyCrownAtEnd[] = "A king flies along the diagonals. A man is crowned only if his move ends on the far row.";
static const char* const movingLead[VARIANTS] = { "", "", "The international rules on an 8x8 board. ", "", "", "",
	"Each side has 8 men on 2 rows. ", "" };
static const char* const movingEnd[VARIANTS] = {
	"A man reaching the far row is crowned a king, and that ends his move. A king moves one square diagonally any "
	"way: it does not fly.",
	"A king flies: it moves over any number of empty squares along a diagonal. A man reaching the far row is "
	"crowned at once.",
	flyCrownAtEnd, flyCrownAtEnd, flyEndsMove, flyEndsMove, flyEndsMove, flyEndsMove };
static const char menBack[] = "Men take forward and backward. ";
static const char menForward[] = "Men take forward only. ";
static const char kingAnyBehind[] = "A king takes from afar and lands behind the piece, where it can take again if it can. ";
static const char kingRightBehind[] = "A king takes from afar but lands right behind the piece, and goes on taking from there. ";
static const char freeChoice[] = "You must take, and may choose which take to make. ";
static const char goAtEnd[] = "Taken pieces go when the move ends and can not be jumped twice.";
static const char* const takingMen[VARIANTS] = { "", menBack, menBack, menBack, menForward, menForward, menForward, menForward };
static const char* const takingKing[VARIANTS] = { "", kingAnyBehind, kingAnyBehind, kingAnyBehind, kingAnyBehind,
	kingAnyBehind, kingRightBehind, kingRightBehind };
static const char* const takingFirst[VARIANTS] = {
	"Jump over a piece onto the empty square behind it to take it. You must take whenever you can, and may "
	"choose which take to make. After a take the same piece goes on taking while it can. Only a king takes "
	"backwards.",
	"You must take, and may choose which. A man crowned while taking goes on as a king. ",
	"You must make the take that takes the most pieces. ",
	freeChoice,
	"You must make the take that takes the most pieces, and of those the one taking the most kings. ",
	"You must take: when a king can take, a king has to, else you may choose. ",
	freeChoice,
	freeChoice };
static const char* const takingEnd[VARIANTS] = { "", "Taken pieces go when the move ends.", goAtEnd, goAtEnd,
	"Taken pieces go when the move ends.", "Taken pieces go when the move ends.",
	"Taken pieces go at once, so a king may cross their squares again.", goAtEnd };
static const char ruleWinning[] =
	"Take all the other side's pieces, or leave it no move to make, to win. With one piece each left and "
	"neither able to take, the game is a draw, as it is after a long while without a take or a man moved.";
static const char ruleGiveawayWinning[] =
	"Giveaway is on: lose all your pieces, or have no move left, to win. Taking is still compulsory, so make "
	"the other side take. After a long while without a take or a man moved, the game is a draw.";
static const char ruleButtons[] =
	"D-pad: move the cursor. A: pick a piece, then A on a marked square moves it there. B: drop the piece, or "
	"the game menu. A + B: these rules. Up / down here change the rules shown (on the title screen). The "
	"variant and giveaway are picked after Play or in the options, with the difficulty and the jump heuristic.";


void DrawRules(int16_t x, uint8_t page, uint32_t ticks)
{
	DrawPanel(x, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
	Gfx_TextCentered((int16_t)(x + HALFWINDOWWIDTH), 5, ruleTitles[page], ColorTitle, 0);
	Gfx_Text((int16_t)(x + 6), 5, "<", ColorTitle, 0);
	Gfx_Text((int16_t)(x + 117), 5, ">", ColorTitle, 0);
	//two of the pieces the page is about, on their squares
	static const uint8_t icons[RULE_PAGES][2] = { { BOARD_WHITE, BOARD_WHITE_KING }, { BOARD_WHITE, BOARD_BLACK },
		{ BOARD_WHITE_KING, BOARD_BLACK_KING }, { BOARD_WHITE, BOARD_LIGHT } };
	Gfx_Sprite(&sprBoard, icons[page][0], (int16_t)(x + 46), 16, 0);
	Gfx_Sprite(&sprBoard, icons[page][1], (int16_t)(x + 66), 16, 0);
	if (page == 3)
		Gfx_Sprite(&sprMarks, MARK_TARGET, (int16_t)(x + 66), 16, 0);
	//the page's text, the variant's name then its rules, put together on the stack: only for drawing it
	char ruleBuf[400];
	strcpy(ruleBuf, variantNames[variant]);
	if (giveaway)
		strcat(ruleBuf, ", giveaway");
	strcat(ruleBuf, ".\n");
	if (page == 0)
	{
		strcat(ruleBuf, movingLead[variant]);
		strcat(ruleBuf, movingStart);
		strcat(ruleBuf, movingEnd[variant]);
	}
	else if (page == 1)
	{
		strcat(ruleBuf, takingMen[variant]);
		strcat(ruleBuf, takingKing[variant]);
		strcat(ruleBuf, takingFirst[variant]);
		strcat(ruleBuf, takingEnd[variant]);
	}
	else
		strcat(ruleBuf, (page == 2) ? (giveaway ? ruleGiveawayWinning : ruleWinning) : ruleButtons);
	Gfx_Clip(x, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
	DrawScrollText((int16_t)(x + 7), 37, 114, 84, ruleBuf, ticks, ColorText);
	Gfx_NoClip();
}

bool RulesInput(uint8_t* page, int16_t* x, uint32_t* ticks, bool pickVariant)
{
	for (uint8_t i = 0; i < LOGIC_STEPS; i++)
		*x = Approach(*x, 0);
	*ticks += LOGIC_STEPS;
	if (MenuRepeat(BUTTON_RIGHT))
	{
		*page = (uint8_t)((*page + 1u) % RULE_PAGES);
		*x = WINDOW_WIDTH;
		*ticks = 0;
		PlaySound(sndSelect);
	}
	else if (MenuRepeat(BUTTON_LEFT))
	{
		*page = (uint8_t)((*page + RULE_PAGES - 1u) % RULE_PAGES);
		*x = -WINDOW_WIDTH;
		*ticks = 0;
		PlaySound(sndSelect);
	}
	else if (pickVariant && (MenuRepeat(BUTTON_UP) || MenuRepeat(BUTTON_DOWN)))
	{
		//up and down go through the variants, the page staying the same
		variant = (uint8_t)((variant + (HELD(BUTTON_UP) ? VARIANTS - 1u : 1u)) % VARIANTS);
		*ticks = 0;
		PlaySound(sndSelect);
	}
	if (PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
	{
		if (pickVariant)
			saveSaveState();
		return true;
	}
	return false;
}

// ---------------------------------------------------------------------------
// The intro: the Playdate version's title, "Created by Willems Soft"
// ---------------------------------------------------------------------------

#define INTRO_TIME (LOGIC_RATE * 3)
static uint16_t introTicks = 0;

static void DrawLogo(int16_t y)
{
	Gfx_TextOutlined(16, y, "CHECKERS", ColorTitle, ColorBlack, GFX_SCALE2);
}

void Intro(void)
{
	Gfx_BeginFrame(ColorBlack);
	DrawWood();
	DrawLogo(30);
	Gfx_Sprite(&sprBoard, BOARD_WHITE, 44, 54, 0);
	Gfx_Sprite(&sprBoard, BOARD_BLACK_KING, 68, 54, 0);
	Gfx_TextOutlined((int16_t)(HALFWINDOWWIDTH - (Gfx_TextWidth("Created by", 0) >> 1)), 84, "Created by", ColorWhite, ColorBlack, 0);
	Gfx_TextOutlined((int16_t)(HALFWINDOWWIDTH - (Gfx_TextWidth("Willems Soft", 0) >> 1)), 96, "Willems Soft", ColorTitle, ColorBlack, 0);
	introTicks = (uint16_t)(introTicks + LOGIC_STEPS);
	if ((introTicks >= INTRO_TIME) || PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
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
#define MENU_VARIANT 4

#define MAIN_ITEMS 4
static const char* const mainItems[MAIN_ITEMS] = { "Play", "Game Play", "Options", "Credits" };
//The options: the difficulty, the jump heuristic, sound, the skin when there are two to pick from, the
//variant, giveaway and forgetting the scores; 5 of them show at a time
#define OPT_CPU 0
#define OPT_JUMP 1
#define OPT_SOUND 2
#define OPT_SKIN 3
#define OPT_VARIANT 4
#define OPT_GIVEAWAY 5
#define OPT_RESET 6
#define OPTION_ITEMS ((FORCESKIN < 0) ? 7 : 6)
#define OPTION_SHOWN 5
//which option an entry of the list is
static uint8_t OptionAt(uint8_t i)
{
	return ((FORCESKIN >= 0) && (i >= OPT_SKIN)) ? (uint8_t)(i + 1) : i;
}

//a list showing shown of its count entries, scrolled to keep the one picked in sight
static void DrawListScrolled(const char* const* entries, uint8_t count, uint8_t sel, int16_t y, int16_t spacing, uint8_t shown)
{
	uint8_t first = 0;
	if (count > shown)
	{
		first = (sel > (shown >> 1)) ? (uint8_t)(sel - (shown >> 1)) : 0;
		if (first > count - shown)
			first = (uint8_t)(count - shown);
		if (first)
			Gfx_Text(118, (int16_t)(y - 2), "^", ColorGrey, 0);
		if (first + shown < count)
			Gfx_Text(118, (int16_t)(y + (shown - 1) * spacing + 2), "v", ColorGrey, 0);
	}
	else
		shown = count;
	DrawList(&entries[first], shown, (uint8_t)(sel - first), y, spacing);
}

static const char creditsText[] =
	"Checkers for 128x128 screens by Willems Davy, a port of his Playdate and GP2X versions of the "
	"game.\n\n"
	"Graphics made using Gimp, by Willems Davy.\n\n"
	"The sounds are tones made for this version.";

static uint8_t menu = MENU_MAIN;
static uint8_t mainSel = 0;
static uint8_t optionSel = 0;
static uint32_t menuTicks = 0;
//frames "Scores reset" still shows
static uint8_t resetFrames = 0;
static uint8_t rulePage = 0;
static int16_t rulesX = WINDOW_WIDTH;
//the frames the rules page has shown, for its text that scrolls: RulesInput counts them
static uint32_t rulesTicks = 0;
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

static void DrawHint(const char* hint)
{
	TextC((int16_t)(menuY + 66), hint, ColorGrey);
}

static void ScoreLine(char* out)
{
	char num[8];
	strcpy(out, "W ");
	IntToStr(num, gamesWon[difficulty]);
	strcat(out, num);
	strcat(out, "  L ");
	IntToStr(num, gamesLost[difficulty]);
	strcat(out, num);
	strcat(out, "  D ");
	IntToStr(num, gamesDrawn[difficulty]);
	strcat(out, num);
}

void TitleScreen(void)
{
	Gfx_BeginFrame(ColorBlack);
	menuTicks += LOGIC_STEPS;
	if (menu == MENU_RULES)
	{
		DrawRules(rulesX, rulePage, rulesTicks);
		if (RulesInput(&rulePage, &rulesX, &rulesTicks, true))
		{
			PlaySound(sndBack);
			SetMenu(MENU_MAIN);
		}
	}
	else
	{
		DrawWood();
		DrawLogo(6);
		Gfx_Sprite(&sprBoard, BOARD_WHITE, 46, 26, 0);
		Gfx_Sprite(&sprBoard, BOARD_BLACK_KING, 66, 26, 0);
		for (uint8_t i = 0; i < LOGIC_STEPS; i++)
			menuY = Approach(menuY, 48);
		DrawPanel(4, menuY, 120, 78);
		switch (menu)
		{
			case MENU_OPTIONS:
			{
				char diff[24], jump[24], rules[24];
				strcpy(diff, "CPU: ");
				strcat(diff, difficultyNames[difficulty]);
				strcpy(jump, jumpHeuristic ? "Jump Heur.: On" : "Jump Heur.: Off");
				strcpy(rules, "Rules: ");
				strcat(rules, variantShortNames[variant]);
				const char* all[7] = { diff, jump, soundOn ? "Sound: On" : "Sound: Off",
					(skin == SKIN_BLACKWHITE) ? "Skin: B&W" : "Skin: Color", rules,
					giveaway ? "Giveaway: On" : "Giveaway: Off", "Reset Scores" };
				const char* items[7];
				for (uint8_t i = 0; i < OPTION_ITEMS; i++)
					items[i] = all[OptionAt(i)];
				DrawListScrolled(items, OPTION_ITEMS, optionSel, (int16_t)(menuY + 5), 10, OPTION_SHOWN);
				char score[24];
				ScoreLine(score);
				TextC((int16_t)(menuY + 56), resetFrames ? "Scores reset" : score, ColorTitle);
				if (resetFrames)
					resetFrames--;
				DrawHint("A:change B:back");
				if (ListInput(&optionSel, OPTION_ITEMS))
					PlaySound(sndSelect);
				const bool left = MenuRepeat(BUTTON_LEFT);
				const bool toggle = left || MenuRepeat(BUTTON_RIGHT) || PRESSED(BUTTON_A);
				const uint8_t opt = OptionAt(optionSel);
				if (toggle && (opt == OPT_CPU))
					difficulty = (uint8_t)((difficulty + (left ? DIFFICULTIES - 1u : 1u)) % DIFFICULTIES);
				if (toggle && (opt == OPT_JUMP))
					jumpHeuristic = jumpHeuristic ? 0 : 1;
				if (toggle && (opt == OPT_SOUND))
					soundOn = soundOn ? 0 : 1;
				if (toggle && (opt == OPT_SKIN))
				{
					skin = (skin == SKIN_BLACKWHITE) ? SKIN_COLOR : SKIN_BLACKWHITE;
					ApplySkin();
				}
				if (toggle && (opt == OPT_VARIANT))
					variant = (uint8_t)((variant + (left ? VARIANTS - 1u : 1u)) % VARIANTS);
				if (toggle && (opt == OPT_GIVEAWAY))
					giveaway = giveaway ? 0 : 1;
				if (toggle && (opt != OPT_RESET))
					PlaySound(sndSelect);
				if (PRESSED(BUTTON_B))
				{
					PlaySound(sndBack);
					saveSaveState();
					SetMenu(MENU_MAIN);
				}
				else if (PRESSED(BUTTON_A) && (opt == OPT_RESET))
				{
					PlaySound(sndConfirm);
					resetScores();
					resetFrames = 2 * FRAMERATE;
				}
				break;
			}
			case MENU_VARIANT:
			{
				//the variant, left and right go through them, its rules scrolling below, giveaway with up
				//and down; A plays it
				TextC((int16_t)(menuY + 5), variantNames[variant], ColorTitle);
				Gfx_Text(8, (int16_t)(menuY + 5), "<", ColorTitle, 0);
				Gfx_Text(114, (int16_t)(menuY + 5), ">", ColorTitle, 0);
				DrawScrollText(10, (int16_t)(menuY + 16), 108, 36, variantSummaries[variant], menuTicks, ColorText);
				TextC((int16_t)(menuY + 55), giveaway ? "^v Giveaway: On" : "^v Giveaway: Off", ColorTitle);
				DrawHint("A:play B:back");
				if (MenuRepeat(BUTTON_LEFT) || MenuRepeat(BUTTON_RIGHT))
				{
					variant = (uint8_t)((variant + (HELD(BUTTON_LEFT) ? VARIANTS - 1u : 1u)) % VARIANTS);
					menuTicks = 0;
					PlaySound(sndSelect);
				}
				else if (MenuRepeat(BUTTON_UP) || MenuRepeat(BUTTON_DOWN))
				{
					giveaway = giveaway ? 0 : 1;
					PlaySound(sndSelect);
				}
				else if (PRESSED(BUTTON_A))
				{
					PlaySound(sndConfirm);
					saveSaveState();
					StartGame();
				}
				else if (PRESSED(BUTTON_B))
				{
					PlaySound(sndBack);
					saveSaveState();
					SetMenu(MENU_MAIN);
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
				char line[24];
				DrawList(mainItems, MAIN_ITEMS, mainSel, (int16_t)(menuY + 7), 12);
				strcpy(line, difficultyNames[difficulty]);
				TextC((int16_t)(menuY + 55), line, ColorTitle);
				DrawHint("A:select");
				if (ListInput(&mainSel, MAIN_ITEMS))
					PlaySound(sndSelect);
				if (PRESSED(BUTTON_A))
				{
					PlaySound(sndConfirm);
					switch (mainSel)
					{
						case 0:
							SetMenu(MENU_VARIANT);
							break;
						case 1:
							SetMenu(MENU_RULES);
							rulePage = 0;
							rulesX = WINDOW_WIDTH;
							rulesTicks = 0;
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
