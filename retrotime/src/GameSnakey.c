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
// Snakey, the original's snake: a grid of 21 x 19 cells of 6 pixels, moved a cell every 4 frames
// (the original's 8 at 60 frames a second)
// ===========================================================================

#define SNAKE_CELL 6
#define SNAKE_COLS 21
#define SNAKE_ROWS 19
#define SNAKE_CELLS (SNAKE_COLS * SNAKE_ROWS)
#define SNAKE_X 1
#define SNAKE_Y 11
#define SNAKE_TICKS 4

//what a cell holds, also the index into the colours
#define CELL_EMPTY 0
#define CELL_BODY 1
#define CELL_HEAD 2
#define CELL_FOOD 3

typedef struct SnakeState SnakeState;
struct SnakeState
{
	uint8_t cells[SNAKE_CELLS];
	//the body, body[0] right behind the head, as cell indexes
	uint16_t body[SNAKE_CELLS];
	uint16_t length;
	uint16_t head;
	uint16_t food;
	int8_t dx, dy;
	uint8_t ticks;
	bool moveDone;
	GfxGrid grid;
};

static_assert(sizeof(SnakeState) <= GAME_MEMORY_SIZE, "Snakey does not fit in the game memory");

#define S GAME_STATE(SnakeState)

//empty, body, head (the original's red) and food (its green); in black & white the head white,
//the body a light pattern and the food a checkerboard
static const uint16_t snakeColors[2][4] = {
	{ 0x0000, 0x9F33, 0xF8A2, 0x2FE5 },
	{ 0x0000, 0xBDF7, 0xFFFF, 0x8410 }
};

static bool OnSnake(uint16_t cell)
{
	if (cell == S->head)
		return true;
	for (uint16_t i = 0; i < S->length; i++)
		if (S->body[i] == cell)
			return true;
	return false;
}

static void CreateFood(void)
{
	do
		S->food = Rand(SNAKE_CELLS);
	while (OnSnake(S->food));
}

static void CreateSnake(void)
{
	S->length = 0;
	S->head = (SNAKE_ROWS / 2) * SNAKE_COLS + SNAKE_COLS / 2;
	S->dx = 1;
	S->dy = 0;
	S->ticks = 0;
	S->moveDone = true;
}

static void InitGame(void)
{
	//the original's 2 health points
	lives = 2;
	CreateSnake();
	CreateFood();
}

static void UpdateSnake(void)
{
	//a new direction once per step, and never straight back
	if (S->moveDone)
	{
		if (HELD(BUTTON_LEFT) && (S->dx == 0)) { S->dx = -1; S->dy = 0; S->moveDone = false; }
		else if (HELD(BUTTON_RIGHT) && (S->dx == 0)) { S->dx = 1; S->dy = 0; S->moveDone = false; }
		else if (HELD(BUTTON_UP) && (S->dy == 0)) { S->dx = 0; S->dy = -1; S->moveDone = false; }
		else if (HELD(BUTTON_DOWN) && (S->dy == 0)) { S->dx = 0; S->dy = 1; S->moveDone = false; }
	}
	if (++S->ticks < SNAKE_TICKS)
		return;
	S->ticks = 0;
	S->moveDone = true;
	for (uint16_t i = S->length; i >= 1; i--)
		S->body[i] = S->body[i - 1];
	S->body[0] = S->head;
	const uint16_t col = (uint16_t)(S->head % (unsigned)SNAKE_COLS);
	const uint16_t row = (uint16_t)(S->head / (unsigned)SNAKE_COLS);
	if (((S->dx < 0) && (col == 0)) || ((S->dx > 0) && (col == SNAKE_COLS - 1)) ||
		((S->dy < 0) && (row == 0)) || ((S->dy > 0) && (row == SNAKE_ROWS - 1)))
	{
		//the original only takes points off for the edge, not for biting itself
		PlayerDie(50);
		return;
	}
	S->head = (uint16_t)(S->head + S->dx + S->dy * SNAKE_COLS);
	for (uint16_t i = 0; i < S->length; i++)
		if (S->body[i] == S->head)
			PlayerDie(0);
	if (!deathFrames && (S->head == S->food))
	{
		PlaySound(sndFood);
		S->length++;
		CreateFood();
		AddScore(S->length * 2);
	}
}

static void UpdateGame(bool playing)
{
	if (!playing)
		return;
	const uint8_t death = DeathTick();
	if (death == DEATH_NONE)
		UpdateSnake();
	else if (death == DEATH_DONE)
	{
		CreateSnake();
		CreateFood();
		LoseLife(0, true);
	}
}

static void DrawGame(void)
{
	memset(S->cells, CELL_EMPTY, sizeof(S->cells));
	S->cells[S->food] = CELL_FOOD;
	for (uint16_t i = 0; i < S->length; i++)
		S->cells[S->body[i]] = CELL_BODY;
	//a dead snake's head blinks
	if (PlayerShown())
		S->cells[S->head] = CELL_HEAD;
	Gfx_Frame(SNAKE_X - 1, SNAKE_Y - 1, SNAKE_COLS * SNAKE_CELL + 2, SNAKE_ROWS * SNAKE_CELL + 2, ColorGrey);
	S->grid.x = SNAKE_X;
	S->grid.y = SNAKE_Y;
	S->grid.cols = SNAKE_COLS;
	S->grid.rows = SNAKE_ROWS;
	S->grid.cellW = SNAKE_CELL;
	S->grid.cellH = SNAKE_CELL;
	S->grid.gap = 1;
	S->grid.cells = S->cells;
	S->grid.colors = snakeColors[(skin == SKIN_BLACKWHITE) ? 1 : 0];
	Gfx_Grid(&S->grid);
}

const GameDef gameSnakey = { InitGame, UpdateGame, DrawGame, false };
