#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "Game.h"
#include "GameUtil.h"
#include "Games.h"

// ===========================================================================
// Block Stacker, the original's tetris: a well 10 wide and 17 deep inside a wall, cells of 6 pixels
// ===========================================================================

#define BLOCK_CELL 6
#define BLOCK_COLS 12
#define BLOCK_ROWS 18
#define BLOCK_X ((WINDOW_WIDTH - BLOCK_COLS * BLOCK_CELL) / 2)
#define BLOCK_Y (PLAY_TOP + (PLAY_HEIGHT - BLOCK_ROWS * BLOCK_CELL) / 2)
//frames between steps down at the start, and the least it gets to
#define BLOCK_START_SPEED 15
#define BLOCK_MIN_SPEED 4
//the original goes a level up every 40 steps down
#define BLOCK_STEPS_PER_LEVEL 40
//frames between moves of a held d-pad
#define BLOCK_INPUT_RATE 3
//frames full rows show before they go
#define BLOCK_CLEAR_FRAMES 15

//what a cell holds, also the index into the colours: 1 to 7 the pieces
#define CELL_EMPTY 0
#define CELL_WALL 8
#define CELL_CLEAR 9

//The original's 7 pieces in their 4 turns, a bit for every cell of the 4x4 they sit in, bit
//y * 4 + x
static const uint16_t pieces[7][4] = {
	{ 0x4444, 0x00F0, 0x4444, 0x00F0 },
	{ 0x0464, 0x00E4, 0x04C4, 0x04E0 },
	{ 0x0660, 0x0660, 0x0660, 0x0660 },
	{ 0x0264, 0x00C6, 0x0264, 0x00C6 },
	{ 0x0462, 0x006C, 0x0462, 0x006C },
	{ 0x0622, 0x002E, 0x0446, 0x00E8 },
	{ 0x0644, 0x00E2, 0x0226, 0x008E }
};

//the original's colours of the pieces, the wall and full rows
static const uint16_t blockColors[10] = {
	0x0000, 0x633F, 0xFFEC, 0x37EC, 0xFB2C, 0xA21E, 0xA1C7, 0xFB3F, 0x8410, 0xFFFF
};

typedef struct BlocksState BlocksState;
struct BlocksState
{
	uint8_t field[BLOCK_COLS * BLOCK_ROWS];
	//the field with the falling piece in it, what is drawn
	uint8_t shown[BLOCK_COLS * BLOCK_ROWS];
	uint8_t piece, rotation;
	int8_t px, py;
	uint8_t speed;
	uint16_t speedCount;
	uint16_t steps;
	uint8_t clearFrames;
	uint8_t inputFrames;
	GfxGrid grid;
};

static_assert(sizeof(BlocksState) <= GAME_MEMORY_SIZE, "Block Stacker does not fit in the game memory");

#define B GAME_STATE(BlocksState)

static bool PieceFits(uint8_t piece, uint8_t rotation, int8_t x, int8_t y)
{
	const uint16_t mask = pieces[piece][rotation & 3];
	for (int8_t cy = 0; cy < 4; cy++)
		for (int8_t cx = 0; cx < 4; cx++)
		{
			if (!(mask & (1u << (cy * 4 + cx))))
				continue;
			const int8_t fx = (int8_t)(x + cx), fy = (int8_t)(y + cy);
			if ((fx >= 0) && (fx < BLOCK_COLS) && (fy >= 0) && (fy < BLOCK_ROWS) &&
				(B->field[fy * BLOCK_COLS + fx] != CELL_EMPTY))
				return false;
		}
	return true;
}

static void CreateField(void)
{
	for (uint8_t y = 0; y < BLOCK_ROWS; y++)
		for (uint8_t x = 0; x < BLOCK_COLS; x++)
			B->field[y * BLOCK_COLS + x] = ((x == 0) || (x == BLOCK_COLS - 1) || (y == BLOCK_ROWS - 1)) ? CELL_WALL : CELL_EMPTY;
}

static void NewPiece(void)
{
	B->px = BLOCK_COLS / 2 - 2;
	B->py = 0;
	B->rotation = 0;
	B->piece = (uint8_t)Rand(7);
}

static void InitGame(void)
{
	//the original's single health point
	lives = 1;
	B->speed = BLOCK_START_SPEED;
	B->speedCount = 0;
	B->steps = 0;
	B->clearFrames = 0;
	CreateField();
	NewPiece();
}

static void UpdatePlayer(void)
{
	if (B->inputFrames)
		B->inputFrames--;
	if (PRESSED(BUTTON_LEFT) || PRESSED(BUTTON_RIGHT) || PRESSED(BUTTON_DOWN))
		B->inputFrames = 0;
	if (!B->inputFrames)
	{
		bool moved = false;
		if (HELD(BUTTON_LEFT) && PieceFits(B->piece, B->rotation, (int8_t)(B->px - 1), B->py))
		{
			B->px--;
			moved = true;
		}
		if (HELD(BUTTON_RIGHT) && PieceFits(B->piece, B->rotation, (int8_t)(B->px + 1), B->py))
		{
			B->px++;
			moved = true;
		}
		if (HELD(BUTTON_DOWN) && PieceFits(B->piece, B->rotation, B->px, (int8_t)(B->py + 1)))
		{
			B->py++;
			moved = true;
		}
		if (moved)
			B->inputFrames = BLOCK_INPUT_RATE;
	}
	if (PRESSED(BUTTON_A) && PieceFits(B->piece, (uint8_t)(B->rotation + 1), B->px, B->py))
	{
		PlaySound(sndRotate);
		B->rotation = (uint8_t)((B->rotation + 1) & 3);
	}
	//the original drops with B, which pauses here
	if (PRESSED(BUTTON_UP))
	{
		while (PieceFits(B->piece, B->rotation, B->px, (int8_t)(B->py + 1)))
			B->py++;
		//the step down right after this places it
		B->speedCount = B->speed;
	}
}

static void RemoveFullRows(void)
{
	for (int8_t y = BLOCK_ROWS - 2; y > 0; y--)
	{
		if (B->field[y * BLOCK_COLS + 1] != CELL_CLEAR)
			continue;
		for (int8_t y2 = y; y2 > 0; y2--)
			memcpy(&B->field[y2 * BLOCK_COLS + 1], &B->field[(y2 - 1) * BLOCK_COLS + 1], BLOCK_COLS - 2);
		memset(&B->field[1], CELL_EMPTY, BLOCK_COLS - 2);
		//the row that came down into this one is looked at again
		y++;
	}
}

static void PlacePiece(void)
{
	PlaySound(sndDrop);
	const uint16_t mask = pieces[B->piece][B->rotation];
	for (int8_t cy = 0; cy < 4; cy++)
		for (int8_t cx = 0; cx < 4; cx++)
			if (mask & (1u << (cy * 4 + cx)))
				B->field[(B->py + cy) * BLOCK_COLS + B->px + cx] = (uint8_t)(B->piece + 1);
	uint8_t lines = 0;
	for (int8_t cy = 0; cy < 4; cy++)
	{
		const int8_t y = (int8_t)(B->py + cy);
		if (y >= BLOCK_ROWS - 1)
			continue;
		bool full = true;
		for (uint8_t x = 1; x < BLOCK_COLS - 1; x++)
			full = full && (B->field[y * BLOCK_COLS + x] != CELL_EMPTY);
		if (full)
		{
			lines++;
			memset(&B->field[y * BLOCK_COLS + 1], CELL_CLEAR, BLOCK_COLS - 2);
		}
	}
	AddScore(7);
	if (lines)
	{
		AddScore((int32_t)(1u << lines) * 20);
		B->clearFrames = BLOCK_CLEAR_FRAMES;
		PlaySound(sndLine);
	}
	NewPiece();
	if (!PieceFits(B->piece, B->rotation, B->px, B->py))
	{
		CreateField();
		B->clearFrames = 0;
		LoseLife(250, true);
	}
}

static void UpdateGame(bool playing)
{
	if (!playing)
		return;
	if (B->clearFrames)
	{
		if (--B->clearFrames == 0)
			RemoveFullRows();
		return;
	}
	UpdatePlayer();
	if (++B->speedCount < B->speed)
		return;
	B->speedCount = 0;
	B->steps++;
	if (((B->steps % (unsigned)BLOCK_STEPS_PER_LEVEL) == 0) && (B->speed > BLOCK_MIN_SPEED))
	{
		B->speed--;
		level++;
	}
	if (PieceFits(B->piece, B->rotation, B->px, (int8_t)(B->py + 1)))
		B->py++;
	else
		PlacePiece();
}

static void DrawGame(void)
{
	memcpy(B->shown, B->field, sizeof(B->shown));
	if (!B->clearFrames)
	{
		const uint16_t mask = pieces[B->piece][B->rotation];
		for (int8_t cy = 0; cy < 4; cy++)
			for (int8_t cx = 0; cx < 4; cx++)
			{
				const int8_t x = (int8_t)(B->px + cx), y = (int8_t)(B->py + cy);
				if ((mask & (1u << (cy * 4 + cx))) && (x >= 0) && (x < BLOCK_COLS) && (y >= 0) && (y < BLOCK_ROWS))
					B->shown[y * BLOCK_COLS + x] = (uint8_t)(B->piece + 1);
			}
	}
	//the well's sides, dark
	Gfx_Rect(0, PLAY_TOP, BLOCK_X, PLAY_HEIGHT, ColorPanel);
	Gfx_Rect(BLOCK_X + BLOCK_COLS * BLOCK_CELL, PLAY_TOP, WINDOW_WIDTH - BLOCK_X - BLOCK_COLS * BLOCK_CELL, PLAY_HEIGHT, ColorPanel);
	B->grid.x = BLOCK_X;
	B->grid.y = BLOCK_Y;
	B->grid.cols = BLOCK_COLS;
	B->grid.rows = BLOCK_ROWS;
	B->grid.cellW = BLOCK_CELL;
	B->grid.cellH = BLOCK_CELL;
	B->grid.gap = 1;
	B->grid.cells = B->shown;
	B->grid.colors = blockColors;
	Gfx_Grid(&B->grid);
}

const GameDef gameBlocks = { InitGame, UpdateGame, DrawGame, true };
