#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "SaveData.h"
#include "Sprites.h"
#include "Board.h"
#include "Ai.h"
#include "Menus.h"
#include "Game.h"

// ===========================================================================
// A game, as the Playdate version plays it (with the rules of the variant picked, see Board.h): the player
// moves the cursor over the board, picks one of their pieces with A and moves it, the squares it can go
// to marked; after a take that can go on, the same piece stays picked until it is done. Then the computer
// thinks (see Ai.h) and makes its move a jump at a time. The Playdate version's panel beside the board, with whose
// turn it is and the moves made, does not fit next to a board that takes the whole screen: whose turn
// it is slides in on the half of the screen the cursor is not in, and the computer's last move stays
// marked on the board
// ===========================================================================

//what is going on
#define SUB_HUMAN 0
#define SUB_THINK 1
#define SUB_CPU_MOVE 2
#define SUB_MENU 3
#define SUB_RULES 4
#define SUB_OVER 5

#define RESULT_PLAYING 0
#define RESULT_WIN 1
#define RESULT_LOSE 2
#define RESULT_DRAW 3

static uint8_t sub = SUB_HUMAN;
static uint8_t result = RESULT_PLAYING;
static uint8_t cursorX = 4, cursorY = 5;
//the piece picked (a square) or 0xFF, and whether it is in the middle of its takes
#define NONE 0xFF
static uint8_t picked = NONE;
static bool continuing = false;
//the d-pad directions held, and the frames they have been, for the cursor's repeat
static uint8_t dpadHeld = 0;
static uint16_t dpadFrames = 0;

//the computer's turn: the frames it has taken, the turn it picked and its squares, the step shown
//last, and the squares of its last move, marked on the board
#define STEP_FRAMES ((LOGIC_RATE * 4) / 10)
static uint16_t cpuFrames = 0;
static Turn cpuTurn;
static uint8_t cpuPath[16];
static uint8_t cpuPathLen = 0, cpuStep = 0;
static uint8_t lastFrom = NONE, lastTo = NONE;

//the line about whose turn it is, sliding in: how far it is in, and the frames it stays (0xFFFF while
//the computer thinks)
#define STRIP_H 13
static int16_t stripSlide = 0;
static uint16_t stripFrames = 0;
static bool stripTop = true;
static const char* stripText = "";

//the menus' panel, sliding down from the top, and the entry picked
#define PANEL_Y 18
#define PANEL_H 92
static int16_t panelY = -PANEL_H;
static uint8_t menuSel = 0;
static uint8_t rulePage = 0;
static int16_t rulesX = WINDOW_WIDTH;
static uint32_t rulesTicks = 0;
static bool rulesFromMenu = false;

// ---------------------------------------------------------------------------
// The board
// ---------------------------------------------------------------------------

static const GfxSheet* const cellSheets[7] = { NULL, &sprBoard, &sprBoard, &sprBoard, &sprBoard, &sprBoard, &sprBoard };
static const uint8_t cellFrames[7] = { 0, BOARD_LIGHT, BOARD_DARK, BOARD_WHITE, BOARD_WHITE_KING, BOARD_BLACK, BOARD_BLACK_KING };
static uint8_t cells[64];
static const GfxTilemap boardMap = { 0, 0, BOARD_SIZE, BOARD_SIZE, SQUARE_SIZE, cells, cellSheets, cellFrames };

static void DrawBoard(void)
{
	//while the computer thinks the board has the turns it is trying on it
	const uint8_t* shown = (sub == SUB_THINK) ? AiShownBoard() : board;
	for (uint8_t y = 0; y < 8; y++)
		for (uint8_t x = 0; x < 8; x++)
		{
			uint8_t f;
			switch (shown[SQ(x, y)])
			{
				case HUMAN_PAWN: f = BOARD_WHITE; break;
				case HUMAN_KING: f = BOARD_WHITE_KING; break;
				case CPU_PAWN: f = BOARD_BLACK; break;
				case CPU_KING: f = BOARD_BLACK_KING; break;
				default: f = IS_DARK(x, y) ? BOARD_DARK : BOARD_LIGHT; break;
			}
			cells[SQ(x, y)] = (uint8_t)(f + 1);
		}
	Gfx_Tilemap(&boardMap);
}

static void Mark(uint8_t frame, uint8_t s)
{
	Gfx_Sprite(&sprMarks, frame, (int16_t)(SQ_X(s) * SQUARE_SIZE), (int16_t)(SQ_Y(s) * SQUARE_SIZE), 0);
}

//The turns the player can make, worked out at the start of the turn (in the computer's list of turns,
//which it does not use then: see AiTurnBuffer), and the squares the piece being moved has gone through so
//far (movedPath[0] is where it started, humanStep how many steps)
static Turn* humanTurns = NULL;
static uint8_t humanCount = 0;
static uint8_t movedPath[16];
static uint8_t humanStep = 0;
//the squares of the turn last looked at by TurnMatches, and the board as it was at the start of the turn:
//a turn's squares are worked out on that board, the pieces it took and where it started still on it
static uint8_t matchPath[16];
static uint8_t turnStartBoard[64];

//whether turn i is the one being made so far, and has a step after it (its squares in matchPath)
static bool TurnMatches(uint8_t i)
{
	if (humanTurns[i].from != movedPath[0])
		return false;
	uint8_t len;
	if (humanStep)
	{
		//part of the turn made: its squares worked out on the board as it was before
		uint8_t now[64];
		memcpy(now, board, sizeof(now));
		memcpy(board, turnStartBoard, sizeof(now));
		len = TurnPath(&humanTurns[i], matchPath);
		memcpy(board, now, sizeof(now));
	}
	else
		len = TurnPath(&humanTurns[i], matchPath);
	if (len <= humanStep + 1)
		return false;
	return memcmp(matchPath, movedPath, (size_t)humanStep + 1) == 0;
}

//Where the picked piece can go next, as the turns it can make have it. Writes the squares (at most 16),
//returns how many
static uint8_t Targets(uint8_t* out)
{
	uint8_t n = 0;
	if (picked == NONE)
		return 0;
	for (uint8_t i = 0; i < humanCount; i++)
	{
		if (!TurnMatches(i))
			continue;
		const uint8_t s = matchPath[humanStep + 1];
		bool known = false;
		for (uint8_t j = 0; j < n; j++)
			if (out[j] == s)
				known = true;
		if (!known && (n < 16))
			out[n++] = s;
	}
	return n;
}

//whether a piece landing on to is crowned there: a man reaching his far row, except where the variant
//only crowns him when his move ends there
static bool CrownsAt(uint8_t piece, uint8_t to, bool lastStep)
{
	if (!IsMan(piece) || (SQ_Y(to) != CrownRow(PieceOwner(piece))))
		return false;
	return (ruleCrown == CROWN_AT_END) ? lastStep : true;
}

//Whether the turn being made took a piece or moved a man, and how many turns in a row have done neither:
//as many as the variant's rules allow (ruleDrawTurns) is a draw
static bool turnProgress = false;
static uint8_t noProgress = 0;

//one step or take of a piece, the piece it jumps over taken (a flying king can jump from far); true when
//it was a take
static bool MakeStep(uint8_t from, uint8_t to, bool crown)
{
	uint8_t piece = board[from];
	if (IsMan(piece))
		turnProgress = true;
	board[from] = SQ_EMPTY;
	bool jump = false;
	const int8_t dx = (SQ_X(to) > SQ_X(from)) ? 1 : -1;
	const int8_t dy = (SQ_Y(to) > SQ_Y(from)) ? 1 : -1;
	int8_t x = (int8_t)(SQ_X(from) + dx), y = (int8_t)(SQ_Y(from) + dy);
	while ((x != (int8_t)SQ_X(to)) && (x >= 0) && (x < 8) && (y >= 0) && (y < 8))
	{
		if (board[SQ(x, y)] != SQ_EMPTY)
		{
			board[SQ(x, y)] = SQ_EMPTY;
			jump = true;
		}
		x = (int8_t)(x + dx);
		y = (int8_t)(y + dy);
	}
	if (jump)
		turnProgress = true;
	if (crown)
		piece = (piece == HUMAN_PAWN) ? HUMAN_KING : (piece == CPU_PAWN) ? CPU_KING : piece;
	board[to] = piece;
	PlaySound(jump ? sndTake : sndMove);
	return jump;
}

//a turn is done: the position kept, and the turns without progress counted
static void TurnDone(void)
{
	noProgress = turnProgress ? 0 : (uint8_t)(noProgress + 1);
	turnProgress = false;
	AddHistory();
}

// ---------------------------------------------------------------------------
// The panels
// ---------------------------------------------------------------------------

static void ShowStrip(const char* text, uint16_t frames)
{
	//on the half the cursor is not in, so it never hides what is being played
	const bool top = (cursorY >= BOARD_SIZE / 2);
	if ((top != stripTop) || (stripFrames == 0))
		stripSlide = 0;
	stripTop = top;
	stripText = text;
	stripFrames = frames;
}

static void DrawStrip(void)
{
	if (stripSlide <= 0)
		return;
	const int16_t y = stripTop ? (int16_t)(stripSlide - STRIP_H) : (int16_t)(WINDOW_HEIGHT - stripSlide);
	Gfx_Rect(0, y, WINDOW_WIDTH, STRIP_H, ColorPanel);
	Gfx_Frame(0, y, WINDOW_WIDTH, STRIP_H, ColorFrame);
	Gfx_TextCentered(HALFWINDOWWIDTH, (int16_t)(y + 3), stripText, ColorText, 0);
}

static void PiecesLine(char* out)
{
	char num[8];
	uint8_t human, cpu;
	CountPieces(&human, &cpu);
	strcpy(out, "You ");
	IntToStr(num, human);
	strcat(out, num);
	strcat(out, "  CPU ");
	IntToStr(num, cpu);
	strcat(out, num);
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

static const char* const menuItems[4] = { "Continue", "New Game", "Game Play", "Quit" };
static const char* const overItems[2] = { "Play Again", "Quit" };

static void DrawMenuPanel(void)
{
	char text[24];
	const int16_t y = panelY;
	DrawPanel(8, y, 112, PANEL_H);
	if (sub == SUB_MENU)
	{
		TextC((int16_t)(y + 5), "Game Menu", ColorTitle);
		PiecesLine(text);
		TextC((int16_t)(y + 16), text, ColorText);
		TextC((int16_t)(y + 25), difficultyNames[difficulty], ColorText);
		DrawList(menuItems, 4, menuSel, (int16_t)(y + 40), 12);
		return;
	}
	TextC((int16_t)(y + 6), (result == RESULT_WIN) ? "You Win!" : (result == RESULT_LOSE) ? "CPU Wins!" : "Draw!", ColorTitle);
	PiecesLine(text);
	TextC((int16_t)(y + 19), text, ColorText);
	TextC((int16_t)(y + 30), difficultyNames[difficulty], ColorText);
	ScoreLine(text);
	TextC((int16_t)(y + 41), text, ColorText);
	DrawList(overItems, 2, menuSel, (int16_t)(y + 60), 13);
}

static void OpenPanel(uint8_t s)
{
	sub = s;
	menuSel = 0;
	panelY = -PANEL_H;
	stripFrames = 0;
}

static void OpenRules(bool fromMenu)
{
	sub = SUB_RULES;
	rulePage = 0;
	rulesX = WINDOW_WIDTH;
	rulesTicks = 0;
	rulesFromMenu = fromMenu;
	stripFrames = 0;
}

// ---------------------------------------------------------------------------
// The turns
// ---------------------------------------------------------------------------

static void EndGame(uint8_t r)
{
	result = r;
	if (r == RESULT_WIN)
	{
		gamesWon[difficulty]++;
		PlaySoundPriority(sndWin);
	}
	else if (r == RESULT_LOSE)
	{
		gamesLost[difficulty]++;
		PlaySoundPriority(sndLose);
	}
	else
	{
		gamesDrawn[difficulty]++;
		PlaySoundPriority(sndDraw);
	}
	saveSaveState();
	picked = NONE;
	OpenPanel(SUB_OVER);
}

//The Playdate version's end of game: no pieces for a side (the side left without wins in giveaway), or
//one each that can not take; or as many moves without a take or a man moved as the variant allows
static bool CheckEnded(void)
{
	if (noProgress >= ruleDrawTurns)
	{
		EndGame(RESULT_DRAW);
		return true;
	}
	if (!GameEnded())
		return false;
	uint8_t human, cpu;
	CountPieces(&human, &cpu);
	if (human && cpu)
		EndGame(RESULT_DRAW);
	else
		EndGame(((human != 0) != ruleGiveaway) ? RESULT_WIN : RESULT_LOSE);
	return true;
}

static void HumanTurn(void)
{
	sub = SUB_HUMAN;
	picked = NONE;
	continuing = false;
	humanStep = 0;
	uint8_t capacity = 0;
	humanTurns = AiTurnBuffer(&capacity);
	humanCount = humanTurns ? GenerateTurns(PLAYER_HUMAN, humanTurns, capacity) : 0;
	memcpy(turnStartBoard, board, sizeof(turnStartBoard));
	//no move: the player loses (wins in giveaway)
	if (!humanCount)
	{
		EndGame(ruleGiveaway ? RESULT_WIN : RESULT_LOSE);
		return;
	}
	ShowStrip(PlayerCanTake(PLAYER_HUMAN) ? "Your move: take!" : "Your move", LOGIC_RATE * 3 / 2);
}

static void CpuTurn(void)
{
	picked = NONE;
	continuing = false;
	if (CheckEnded())
		return;
	sub = SUB_THINK;
	cpuFrames = 0;
	AiStart((uint8_t)(difficulty + 1), jumpHeuristic != 0);
	ShowStrip("Thinking...", 0xFFFF);
}

void StartGame(void)
{
	SetVariant(variant);
	ruleGiveaway = giveaway != 0;
	BoardReset();
	result = RESULT_PLAYING;
	//the cursor on one of the player's front men
	cursorX = (ruleRows == 2) ? 3 : 4;
	cursorY = (uint8_t)(8 - ruleRows);
	noProgress = 0;
	turnProgress = false;
	ResetHistory();
	AddHistory();
	lastFrom = NONE;
	lastTo = NONE;
	dpadHeld = 0;
	stripFrames = 0;
	stripSlide = 0;
	GameState = GSGame;
	PlaySound(sndStart);
	HumanTurn();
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

static void HumanStep(void)
{
	if (HELD(BUTTON_A) && PRESSED(BUTTON_B))
	{
		PlaySound(sndConfirm);
		OpenRules(false);
		return;
	}
	if (PRESSED(BUTTON_B))
	{
		if ((picked != NONE) && !continuing)
		{
			picked = NONE;
			PlaySound(sndBack);
		}
		else
		{
			PlaySound(sndConfirm);
			OpenPanel(SUB_MENU);
		}
		return;
	}
	const uint8_t dirs = CursorInput();
	if ((dirs & BUTTON_UP) && (cursorY > 0)) cursorY--;
	if ((dirs & BUTTON_DOWN) && (cursorY < BOARD_SIZE - 1)) cursorY++;
	if ((dirs & BUTTON_LEFT) && (cursorX > 0)) cursorX--;
	if ((dirs & BUTTON_RIGHT) && (cursorX < BOARD_SIZE - 1)) cursorX++;
	//the line gets out of the way of the cursor
	if (stripFrames && ((cursorY >= BOARD_SIZE / 2) != stripTop))
		stripFrames = 0;
	if (!PRESSED(BUTTON_A))
		return;
	const uint8_t at = SQ(cursorX, cursorY);
	uint8_t targets[16];
	const uint8_t n = Targets(targets);
	for (uint8_t i = 0; i < n; i++)
	{
		if (targets[i] != at)
			continue;
		//the step: the move goes on while one of the turns it can still be goes on
		movedPath[humanStep + 1] = at;
		humanStep++;
		bool more = false;
		for (uint8_t k = 0; k < humanCount; k++)
			if (TurnMatches(k))
				more = true;
		MakeStep(picked, at, CrownsAt(board[picked], at, !more));
		picked = at;
		if (more)
		{
			continuing = true;
			ShowStrip("Take again!", LOGIC_RATE);
		}
		else
		{
			TurnDone();
			CpuTurn();
		}
		return;
	}
	if (continuing)
	{
		PlaySound(sndError);
		return;
	}
	if (PieceOwner(board[at]) == PLAYER_HUMAN)
	{
		if (at == picked)
		{
			picked = NONE;
			PlaySound(sndBack);
			return;
		}
		//a piece that has nowhere to go can not be picked: when there is a take to make, only the
		//pieces that can make one the variant allows
		picked = at;
		movedPath[0] = at;
		if (Targets(targets))
		{
			PlaySound(sndPick);
			//let the strip slide away, so it does not hide a square the piece can go to
			stripFrames = 0;
		}
		else
		{
			picked = NONE;
			PlaySound(sndError);
			if (PlayerCanTake(PLAYER_HUMAN))
				ShowStrip("You have to take", LOGIC_RATE * 3 / 2);
		}
		return;
	}
	PlaySound(sndError);
}

static void CpuStep(void)
{
	cpuFrames++;
	if (sub == SUB_THINK)
	{
		if (!AiStep())
			return;
		if (!AiResult(&cpuTurn))
		{
			//no move to make: the player wins (loses in giveaway)
			stripFrames = 0;
			EndGame(ruleGiveaway ? RESULT_LOSE : RESULT_WIN);
			return;
		}
		cpuPathLen = TurnPath(&cpuTurn, cpuPath);
		cpuStep = 0;
		sub = SUB_CPU_MOVE;
		lastFrom = cpuTurn.from;
		lastTo = cpuTurn.to;
		//the first step 0.4 seconds after it started thinking, as in the Playdate version
		if (cpuFrames > STEP_FRAMES)
			cpuFrames = STEP_FRAMES;
		return;
	}
	if (cpuFrames < STEP_FRAMES)
		return;
	cpuFrames = 0;
	const bool lastStep = (cpuStep + 2 >= cpuPathLen);
	const uint8_t dest = cpuPath[cpuStep + 1];
	MakeStep(cpuPath[cpuStep], dest, CrownsAt(board[cpuPath[cpuStep]], dest, lastStep) || (lastStep && cpuTurn.crowned));
	cpuStep++;
	if (!lastStep)
		return;
	stripFrames = 0;
	TurnDone();
	if (CheckEnded())
		return;
	HumanTurn();
}

static void MenuStep(void)
{
	const uint8_t count = (sub == SUB_MENU) ? 4 : 2;
	if (ListInput(&menuSel, count))
		PlaySound(sndSelect);
	if ((sub == SUB_MENU) && PRESSED(BUTTON_B))
	{
		PlaySound(sndBack);
		sub = SUB_HUMAN;
		return;
	}
	if (!PRESSED(BUTTON_A))
		return;
	PlaySound(sndConfirm);
	if (sub == SUB_OVER)
	{
		if (menuSel == 0)
			StartGame();
		else
			GoToTitleScreen();
		return;
	}
	switch (menuSel)
	{
		case 0: sub = SUB_HUMAN; break;
		case 1: StartGame(); break;
		case 2: OpenRules(true); break;
		default: GoToTitleScreen(); break;
	}
}

static void LogicStep(void)
{
	switch (sub)
	{
		case SUB_HUMAN:
			HumanStep();
			break;
		case SUB_THINK:
		case SUB_CPU_MOVE:
			CpuStep();
			break;
		case SUB_RULES:
			if (RulesInput(&rulePage, &rulesX, &rulesTicks, false))
			{
				PlaySound(sndBack);
				sub = rulesFromMenu ? SUB_MENU : SUB_HUMAN;
			}
			break;
		default:
			MenuStep();
			break;
	}
	//the panels slide
	if (stripFrames)
	{
		if (stripFrames != 0xFFFF)
			stripFrames--;
		stripSlide = Approach(stripSlide, STRIP_H);
	}
	else
		stripSlide = Approach(stripSlide, 0);
	if ((sub == SUB_MENU) || (sub == SUB_OVER))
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
		DrawBoard();
		if ((lastFrom != NONE) && (sub != SUB_CPU_MOVE) && (sub != SUB_THINK))
		{
			Mark(MARK_LAST, lastFrom);
			Mark(MARK_LAST, lastTo);
		}
		if (sub == SUB_HUMAN)
		{
			uint8_t targets[16];
			const uint8_t n = Targets(targets);
			for (uint8_t i = 0; i < n; i++)
				Mark(MARK_TARGET, targets[i]);
			if (picked != NONE)
				Mark(MARK_PICKED, picked);
			if ((framecount >> 3) & 3)
				Mark(MARK_CURSOR, SQ(cursorX, cursorY));
		}
		DrawStrip();
		if (sub == SUB_RULES)
			DrawRules(rulesX, rulePage, rulesTicks);
		else if ((sub == SUB_MENU) || (sub == SUB_OVER))
			DrawMenuPanel();
		Gfx_EndFrame();
	}
	ProcessSound();
}
