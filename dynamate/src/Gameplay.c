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
#include "Menus.h"
#include "Game.h"

// ===========================================================================
// A level being played, as the Playdate version plays it: the cursor is moved over the field, A
// and a direction sends the piece under it on its way, a step of the engine every 1/30 of a
// second, until it stops. The original's panel on the right does not fit next to a field that
// takes the whole screen, so what it showed slides in instead: the level and the moves when a
// level starts and after every move, on the half of the screen the cursor is not in, and the rules
// from the game menu (B)
// ===========================================================================

//what is going on
#define SUB_PLAY 0
#define SUB_MOVING 1
//the move ended the level, a moment before the panel shows
#define SUB_ENDING 2
#define SUB_MENU 3
#define SUB_RULES 4
#define SUB_WIN 5
#define SUB_DIED 6

static uint8_t sub = SUB_PLAY;
static uint8_t cursorX = 8, cursorY = 8;
//the d-pad directions held, and the frames they have been, for the cursor's repeat
static uint8_t dpadHeld = 0;
static uint16_t dpadFrames = 0;

//the level's name, moves and stones, sliding in: how far it is in, and the frames it stays. After
//a move only the moves and the stones left, on a strip that covers less of the field
#define STATUS_H 31
#define STRIP_H 13
static int16_t statusSlide = 0;
static uint16_t statusFrames = 0;
static bool statusTop = true;
static bool statusFull = true;

//the menus' panel, sliding down from the top, and the entry picked
#define PANEL_Y 10
#define PANEL_H 108
static int16_t panelY = -PANEL_H;
static uint8_t menuSel = 0;
static uint8_t rulePage = 0;
static int16_t rulesX = WINDOW_WIDTH;
//the rules were opened from the game menu (back to it when they close) or straight from the level
static bool rulesFromMenu = false;
static uint8_t endFrames = 0;
//a move solved the level in fewer moves than before
static bool newBest = false;

// ---------------------------------------------------------------------------
// The field
// ---------------------------------------------------------------------------

//the pictures of the cells: 1 + 2 * piece is the piece fixed, 2 + 2 * piece movable
#define PIECE_KINDS 14
static const GfxSheet* const cellSheets[1 + PIECE_KINDS * 2] = { NULL,
	&sprPiece_red, &sprPiece_red, &sprPiece_green, &sprPiece_green, &sprPiece_blue, &sprPiece_blue,
	&sprPiece_black, &sprPiece_black, &sprPiece_yellow, &sprPiece_yellow,
	&sprPiece_hori, &sprPiece_hori, &sprPiece_vert, &sprPiece_vert,
	&sprPiece_tele1, &sprPiece_tele1, &sprPiece_tele2, &sprPiece_tele2,
	&sprPiece_rotcol, &sprPiece_rotcol, &sprPiece_rotcw, &sprPiece_rotcw, &sprPiece_rotccw, &sprPiece_rotccw,
	&sprPiece_gray, &sprPiece_gray, &sprPiece_die, &sprPiece_die };
static const uint8_t cellFrames[1 + PIECE_KINDS * 2] = { 0,
	0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0, 1 };

static uint8_t cells[FIELD_SIZE * FIELD_SIZE];
static const GfxTilemap fieldMap = { 0, 0, FIELD_SIZE, FIELD_SIZE, TILE_SIZE, cells, cellSheets, cellFrames };

//which of the pieces in cellSheets a piece of the engine is, -1 for none
static int8_t PieceKind(uint8_t p)
{
	switch (L7(p))
	{
		case DM_P_RED: return 0;
		case DM_P_GREEN: return 1;
		case DM_P_BLUE: return 2;
		case DM_P_BLACK: return 3;
		case DM_P_YELLOW: return 4;
		case DM_P_HORI: return 5;
		case DM_P_VERT: return 6;
		case DM_P_TELE1: return 7;
		case DM_P_TELE2: return 8;
		case DM_P_ROTCOL: return 9;
		case DM_P_ROT_CW: return 10;
		case DM_P_ROT_CCW: return 11;
		case DM_P_GRAY: return 12;
		case DM_P_DIE: return 13;
		default: return -1;
	}
}

void DrawField(const uint8_t* field)
{
	for (uint16_t i = 0; i < FIELD_SIZE * FIELD_SIZE; i++)
	{
		const int8_t k = PieceKind(field[i]);
		cells[i] = (k < 0) ? 0 : (uint8_t)(1 + (k << 1) + (SOLID(field[i]) ? 0 : 1));
	}
	Gfx_Pattern(&sprFloor, 0, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, 0, 0);
	Gfx_Tilemap(&fieldMap);
}

// ---------------------------------------------------------------------------
// The panels
// ---------------------------------------------------------------------------

static void ShowStatus(uint16_t frames, bool full)
{
	//on the half the cursor is not in, so it never hides what is being played
	const bool top = (cursorY >= FIELD_SIZE / 2);
	if ((top != statusTop) || (full != statusFull) || (statusFrames == 0))
		statusSlide = 0;
	statusTop = top;
	statusFull = full;
	statusFrames = frames;
}

static void NumberText(char* out, const char* label, uint8_t value)
{
	strcpy(out, label);
	IntToStr(&out[strlen(out)], value);
}

static void LevelTitle(char* out)
{
	NumberText(out, "Level ", (uint8_t)(level + 1));
}

static void MovesLine(char* out)
{
	char num[8];
	NumberText(out, "Moves ", dm_movecount());
	strcat(out, "  Best ");
	if (bestMoves[level])
		IntToStr(num, bestMoves[level]);
	else
		strcpy(num, "-");
	strcat(out, num);
}

static void DrawStatus(void)
{
	if (statusSlide <= 0)
		return;
	char text[24];
	const int16_t h = statusFull ? STATUS_H : STRIP_H;
	const int16_t y = statusTop ? (int16_t)(statusSlide - h) : (int16_t)(WINDOW_HEIGHT - statusSlide);
	if (!statusFull)
	{
		char num[8];
		Gfx_Rect(0, y, WINDOW_WIDTH, h, ColorPanel);
		Gfx_Frame(0, y, WINDOW_WIDTH, h, ColorFrame);
		NumberText(text, "Moves ", dm_movecount());
		IntToStr(num, dm_stones_left());
		strcat(text, "  Stones ");
		strcat(text, num);
		Gfx_TextCentered(HALFWINDOWWIDTH, (int16_t)(y + 3), text, ColorText, 0);
		return;
	}
	DrawPanel(0, y, WINDOW_WIDTH, h);
	LevelTitle(text);
	strcat(text, ": ");
	strcat(text, dml_levels[level].name);
	Gfx_TextCentered(HALFWINDOWWIDTH, (int16_t)(y + 4), text, ColorTitle, 0);
	MovesLine(text);
	Gfx_TextCentered(HALFWINDOWWIDTH, (int16_t)(y + 13), text, ColorText, 0);
	NumberText(text, "Stones left ", dm_stones_left());
	Gfx_TextCentered(HALFWINDOWWIDTH, (int16_t)(y + 22), text, ColorText, 0);
}

static const char* const menuItems[5] = { "Continue", "Restart", "Game Play", "Select Level", "Quit" };
static const char* const winItems[3] = { "Next Level", "Select Level", "Quit" };
static const char* const diedItems[3] = { "Retry", "Select Level", "Quit" };

static const char* DiedReason(void)
{
	switch (dm_state())
	{
		case DM_OUT_OF_MOVES: return "Out of moves";
		case DM_HIT_DIE_PIECE: return "Hit a skull";
		case DM_OUT_OF_FIELD: return "Out of the field";
		case DM_INFINITE_LOOP: return "Endless loop";
		default: return "";
	}
}

static void DrawMenuPanel(void)
{
	char text[24];
	const int16_t y = panelY;
	DrawPanel(8, y, 112, PANEL_H);
	if (sub == SUB_MENU)
	{
		LevelTitle(text);
		TextC((int16_t)(y + 5), text, ColorTitle);
		TextC((int16_t)(y + 15), dml_levels[level].name, ColorWhite);
		MovesLine(text);
		TextC((int16_t)(y + 27), text, ColorText);
		NumberText(text, "Stones left ", dm_stones_left());
		TextC((int16_t)(y + 37), text, ColorText);
		DrawList(menuItems, 5, menuSel, (int16_t)(y + 51), 11);
		return;
	}
	const bool win = (sub == SUB_WIN);
	const bool last = (level == LEVELS - 1);
	TextC((int16_t)(y + 5), win ? (last ? "All Levels Done!" : "Level Complete!") : "Failed!", ColorTitle);
	TextC((int16_t)(y + 15), win ? dml_levels[level].name : DiedReason(), ColorWhite);
	NumberText(text, "Moves ", dm_movecount());
	TextC((int16_t)(y + 29), text, ColorText);
	if (win)
	{
		if (newBest)
			strcpy(text, "New best!");
		else
			NumberText(text, "Best ", bestMoves[level]);
		TextC((int16_t)(y + 39), text, newBest ? ColorTitle : ColorText);
	}
	if (win && last)
		//no level after the last
		DrawList(&winItems[1], 2, (uint8_t)(menuSel - 1), (int16_t)(y + 62), 13);
	else
		DrawList(win ? winItems : diedItems, 3, menuSel, (int16_t)(y + 56), 13);
}

static void OpenPanel(uint8_t s, uint8_t sel)
{
	sub = s;
	menuSel = sel;
	panelY = -PANEL_H;
	statusFrames = 0;
	statusSlide = 0;
}

// ---------------------------------------------------------------------------
// Playing
// ---------------------------------------------------------------------------

void StartLevel(uint8_t lvl)
{
	level = lvl;
	dm_init_level(dml_levels[level].field);
	cursorX = 8;
	cursorY = 8;
	sub = SUB_PLAY;
	dpadHeld = 0;
	statusFrames = 0;
	statusSlide = 0;
	ShowStatus(LOGIC_RATE * 5 / 2, true);
	GameState = GSGame;
}

//the engine's step: the sound of what it did, true when the move is over
static bool MoveStep(void)
{
	const uint8_t done = dm_step();
	switch (dm_cmd())
	{
		case DM_MOVE: PlaySound(sndMove); break;
		case DM_EXPL: PlaySound(sndExplode); break;
		case DM_TELE: PlaySound(sndTeleport); break;
		default: break;
	}
	return done != 0;
}

static void EndMove(void)
{
	//the cursor goes with the piece, as in the original
	if (dm_srcx() < FIELD_SIZE)
		cursorX = dm_srcx();
	if (dm_srcy() < FIELD_SIZE)
		cursorY = dm_srcy();
	const uint8_t state = dm_state();
	if (state == DM_NORMAL)
	{
		sub = SUB_PLAY;
		ShowStatus(LOGIC_RATE * 3 / 2, false);
		return;
	}
	newBest = false;
	if (state == DM_FINISHED)
	{
		const uint8_t moves = dm_movecount();
		if ((bestMoves[level] == 0) || (moves < bestMoves[level]))
		{
			newBest = (bestMoves[level] != 0);
			bestMoves[level] = moves;
		}
		if ((level + 1 < LEVELS) && (unlocked < level + 2))
			unlocked = (uint8_t)(level + 2);
		saveSaveState();
	}
	sub = SUB_ENDING;
	endFrames = 0;
	statusFrames = 0;
}

//the d-pad directions held, at the press and then repeating while they stay held
static uint8_t CursorInput(void)
{
	const uint8_t dirs = (uint8_t)(currButtons & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT));
	if (dirs != dpadHeld)
	{
		//a new direction added moves at once, one let go waits for the repeat again
		const uint8_t added = (uint8_t)(dirs & ~dpadHeld);
		dpadHeld = dirs;
		dpadFrames = 0;
		return added ? dirs : 0;
	}
	if (!dirs)
		return 0;
	dpadFrames++;
	const uint32_t delay = 8, rate = 3;
	if ((dpadFrames >= delay) && ((((uint32_t)dpadFrames - delay) % rate) == 0))
		return dirs;
	return 0;
}

static void OpenRules(bool fromMenu)
{
	sub = SUB_RULES;
	rulePage = 0;
	rulesX = WINDOW_WIDTH;
	rulesFromMenu = fromMenu;
	statusFrames = 0;
}

static void PlayStep(void)
{
	//the rules straight from the level: A and B together, or L or R where a device has them
	if ((HELD(BUTTON_A) && PRESSED(BUTTON_B)) || PRESSED(BUTTON_L) || PRESSED(BUTTON_R))
	{
		PlaySound(sndConfirm);
		OpenRules(false);
		return;
	}
	if (PRESSED(BUTTON_B))
	{
		PlaySound(sndConfirm);
		OpenPanel(SUB_MENU, 0);
		return;
	}
	if (HELD(BUTTON_A))
	{
		//A and a direction: the one pressed last, the A or the direction
		uint8_t dir = DM_NONE;
		const bool fresh = PRESSED(BUTTON_A);
		if (HELD(BUTTON_UP) && (fresh || PRESSED(BUTTON_UP))) dir = DM_UP;
		else if (HELD(BUTTON_DOWN) && (fresh || PRESSED(BUTTON_DOWN))) dir = DM_DOWN;
		else if (HELD(BUTTON_LEFT) && (fresh || PRESSED(BUTTON_LEFT))) dir = DM_LEFT;
		else if (HELD(BUTTON_RIGHT) && (fresh || PRESSED(BUTTON_RIGHT))) dir = DM_RIGHT;
		dpadHeld = (uint8_t)(currButtons & (BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT));
		if (dir == DM_NONE)
			return;
		const uint8_t p = dm_field()[POS(cursorX, cursorY)];
		if (SOLID(p) || (SUBTYPE(p) == DM_T_EMPTY))
		{
			PlaySound(sndError);
			return;
		}
		statusFrames = 0;
		dm_init_step(cursorX, cursorY, (dm_dir)dir);
		sub = SUB_MOVING;
		if (MoveStep())
			EndMove();
		return;
	}
	const uint8_t dirs = CursorInput();
	if ((dirs & BUTTON_UP) && (cursorY > 0)) cursorY--;
	if ((dirs & BUTTON_DOWN) && (cursorY < FIELD_SIZE - 1)) cursorY++;
	if ((dirs & BUTTON_LEFT) && (cursorX > 0)) cursorX--;
	if ((dirs & BUTTON_RIGHT) && (cursorX < FIELD_SIZE - 1)) cursorX++;
	//the status gets out of the way of the cursor
	if (statusFrames && ((cursorY >= FIELD_SIZE / 2) != statusTop))
		statusFrames = 0;
}

static void MenuStep(void)
{
	if (sub == SUB_MENU)
	{
		if (ListInput(&menuSel, 5))
			PlaySound(sndSelect);
		if (PRESSED(BUTTON_B))
		{
			PlaySound(sndBack);
			sub = SUB_PLAY;
			return;
		}
		if (!PRESSED(BUTTON_A))
			return;
		PlaySound(sndConfirm);
		switch (menuSel)
		{
			case 0: sub = SUB_PLAY; break;
			case 1: StartLevel(level); break;
			case 2: OpenRules(true); break;
			case 3: GoToLevelSelect(level); break;
			default: GoToTitleScreen(); break;
		}
		return;
	}
	//the panels after a level: the first entry is the next level or another try, there is no
	//next level after the last
	const uint8_t first = ((sub == SUB_WIN) && (level == LEVELS - 1)) ? 1 : 0;
	if (PRESSED(BUTTON_UP) || PRESSED(BUTTON_DOWN))
	{
		menuSel = (uint8_t)(menuSel + (PRESSED(BUTTON_DOWN) ? 1 : 2));
		if (menuSel > 2)
			menuSel = (uint8_t)(menuSel - 3);
		if (menuSel < first)
			menuSel = PRESSED(BUTTON_DOWN) ? first : 2;
		PlaySound(sndSelect);
	}
	if (!PRESSED(BUTTON_A))
		return;
	PlaySound(sndConfirm);
	switch (menuSel)
	{
		case 0: StartLevel((sub == SUB_WIN) ? (uint8_t)(level + 1) : level); break;
		case 1: GoToLevelSelect(level); break;
		default: GoToTitleScreen(); break;
	}
}

static void LogicStep(void)
{
	switch (sub)
	{
		case SUB_PLAY:
			PlayStep();
			break;
		case SUB_MOVING:
			if (MoveStep())
				EndMove();
			break;
		case SUB_ENDING:
			if (++endFrames >= LOGIC_RATE / 2)
			{
				const bool win = (dm_state() == DM_FINISHED);
				PlaySoundPriority(win ? sndLevelPass : sndLevelFail);
				OpenPanel(win ? SUB_WIN : SUB_DIED, (win && (level == LEVELS - 1)) ? 1 : 0);
			}
			break;
		case SUB_RULES:
			if (RulesInput(&rulePage, &rulesX))
			{
				PlaySound(sndBack);
				sub = rulesFromMenu ? SUB_MENU : SUB_PLAY;
			}
			break;
		default:
			MenuStep();
			break;
	}
	//the panels slide
	if (statusFrames)
	{
		statusFrames--;
		statusSlide = Approach(statusSlide, statusFull ? STATUS_H : STRIP_H);
	}
	else
		statusSlide = Approach(statusSlide, 0);
	if (sub >= SUB_MENU)
		panelY = Approach(panelY, PANEL_Y);
}

void Game(void)
{
	Gfx_BeginFrame(ColorBlack);
	for (uint8_t step = 0; (step < LOGIC_STEPS) && (GameState == GSGame); step++)
	{
		//a press is seen on the first of the steps only
		if (step)
			prevButtons = currButtons;
		LogicStep();
	}
	if (GameState == GSGame)
	{
		DrawField(dm_field());
		if (sub == SUB_PLAY)
			Gfx_Sprite(&sprCursor, (uint8_t)((framecount >> 3) & 1), (int16_t)(cursorX * TILE_SIZE), (int16_t)(cursorY * TILE_SIZE), 0);
		DrawStatus();
		if (sub == SUB_RULES)
			DrawRules(rulesX, rulePage);
		else if (sub >= SUB_MENU)
			DrawMenuPanel();
		Gfx_EndFrame();
	}
	ProcessSound();
}
