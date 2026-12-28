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
// Color Invasion, the original's Ram-It: 16 rows of coloured bars grow in from both sides towards
// the cannon's rail in the middle and have to be shot back
// ===========================================================================

#define COLORS_ROWS 16
#define COLORS_ROW_H 7
#define COLORS_BAR_H 5
#define COLORS_TOP (PLAY_TOP + (PLAY_HEIGHT - COLORS_ROWS * COLORS_ROW_H) / 2)
//a bar grows by segments of 3 pixels, 20 reach the rail
#define COLORS_SEG_W 3
#define COLORS_MAX_SEGS 20
#define COLORS_RAIL_X 61
#define COLORS_RAIL_W 6
#define COLORS_CENTER 64
#define COLORS_CANNON 5
//pixels a frame the cannon moves and the shot flies, checked a pixel at a time
#define COLORS_PLAYER_SPEED 2
#define COLORS_SHOT_SPEED 6
//frames between bars growing at level 1, fewer for every level after it, and the least
#define COLORS_START_TICKS 24
#define COLORS_LEVEL_TICKS 3
#define COLORS_MIN_TICKS 6

typedef struct ColorsBar ColorsBar;
struct ColorsBar
{
	uint8_t segs, maxSegs;
	uint8_t color;
};

typedef struct ColorsState ColorsState;
struct ColorsState
{
	ColorsBar bars[2][COLORS_ROWS];
	int16_t playerY;
	int8_t dir;
	bool shot;
	int16_t shotX, shotY;
	int8_t shotDir;
	uint8_t ticks;
};

static_assert(sizeof(ColorsState) <= GAME_MEMORY_SIZE, "Color Invasion does not fit in the game memory");

#define C GAME_STATE(ColorsState)

//the original's random colours
static const uint16_t barColors[10] = {
	0x633F, 0xFFEC, 0x37EC, 0xFB2C, 0xA11E, 0xA145, 0xFB3F, 0x07FF, 0xFD20, 0xFFFF
};

static int16_t RowY(uint8_t row)
{
	return (int16_t)(COLORS_TOP + row * COLORS_ROW_H + (COLORS_ROW_H - COLORS_BAR_H) / 2);
}

static void CreateField(void)
{
	uint8_t prev = 0xFF;
	for (uint8_t side = 0; side < 2; side++)
		for (uint8_t row = 0; row < COLORS_ROWS; row++)
		{
			uint8_t c;
			do
				c = (uint8_t)Rand(10);
			while (c == prev);
			prev = c;
			C->bars[side][row].color = c;
			C->bars[side][row].segs = 2;
			C->bars[side][row].maxSegs = 2;
		}
}

static void InitGame(void)
{
	lives = 3;
	C->playerY = PLAY_TOP + PLAY_HEIGHT / 2;
	C->dir = 1;
	C->shot = false;
	C->ticks = 0;
	CreateField();
}

static void UpdateShot(void)
{
	if (!C->shot)
		return;
	for (uint8_t step = 0; step < COLORS_SHOT_SPEED; step++)
	{
		C->shotX = (int16_t)(C->shotX + C->shotDir);
		if ((C->shotX < 0) || (C->shotX >= WINDOW_WIDTH))
		{
			C->shot = false;
			return;
		}
		for (uint8_t row = 0; row < COLORS_ROWS; row++)
		{
			const int16_t y = RowY(row);
			if ((C->shotY + 1 < y) || (C->shotY > y + COLORS_BAR_H))
				continue;
			const uint8_t side = (C->shotDir < 0) ? 0 : 1;
			ColorsBar* bar = &C->bars[side][row];
			if (!bar->segs)
				continue;
			const bool hit = side ? (C->shotX >= WINDOW_WIDTH - bar->segs * COLORS_SEG_W) : (C->shotX < bar->segs * COLORS_SEG_W);
			if (!hit)
				continue;
			bar->segs--;
			//points when a bar is gone, more the further it had come
			if (!bar->segs)
				AddScore((int32_t)(level + 1 + side) * 2 * bar->maxSegs);
			PlaySound(sndHit);
			C->shot = false;
			return;
		}
	}
}

static void UpdatePlayer(void)
{
	if (HELD(BUTTON_LEFT))
		C->dir = -1;
	if (HELD(BUTTON_RIGHT))
		C->dir = 1;
	if (HELD(BUTTON_DOWN))
		C->playerY = (int16_t)(C->playerY + COLORS_PLAYER_SPEED);
	if (HELD(BUTTON_UP))
		C->playerY = (int16_t)(C->playerY - COLORS_PLAYER_SPEED);
	if (C->playerY < PLAY_TOP + COLORS_CANNON / 2 + 1)
		C->playerY = PLAY_TOP + COLORS_CANNON / 2 + 1;
	if (C->playerY > WINDOW_HEIGHT - COLORS_CANNON / 2 - 2)
		C->playerY = WINDOW_HEIGHT - COLORS_CANNON / 2 - 2;
	if (PRESSED(BUTTON_A) && !C->shot)
	{
		C->shot = true;
		C->shotDir = C->dir;
		C->shotX = (int16_t)(COLORS_CENTER + C->dir * 4);
		C->shotY = C->playerY;
		PlaySound(sndShoot);
	}
}

static void UpdateField(void)
{
	uint8_t ticks = COLORS_START_TICKS;
	const uint16_t less = (uint16_t)((level - 1) * COLORS_LEVEL_TICKS);
	ticks = (less + COLORS_MIN_TICKS >= COLORS_START_TICKS) ? COLORS_MIN_TICKS : (uint8_t)(COLORS_START_TICKS - less);
	if (++C->ticks < ticks)
		return;
	C->ticks = 0;
	uint8_t alive = 0;
	for (uint8_t side = 0; side < 2; side++)
		for (uint8_t row = 0; row < COLORS_ROWS; row++)
			if (C->bars[side][row].segs)
				alive++;
	if (!alive)
	{
		PlaySound(sndSuccess);
		CreateField();
		level++;
		AddScore((int32_t)(level - 1) * 100);
		return;
	}
	//with few bars left they only grow half of the time
	if ((alive <= 5) && Rand(2))
		return;
	uint8_t side, row;
	do
	{
		side = (uint8_t)Rand(2);
		row = (uint8_t)Rand(COLORS_ROWS);
	} while (!C->bars[side][row].segs);
	ColorsBar* bar = &C->bars[side][row];
	bar->segs = (uint8_t)(bar->segs + 2);
	if (bar->segs > COLORS_MAX_SEGS)
		bar->segs = COLORS_MAX_SEGS;
	if (bar->segs > bar->maxSegs)
		bar->maxSegs = bar->segs;
	if (bar->segs == COLORS_MAX_SEGS)
		PlayerDie(0);
}

static void UpdateGame(bool playing)
{
	if (!playing)
		return;
	const uint8_t death = DeathTick();
	if (death == DEATH_NONE)
	{
		UpdatePlayer();
		UpdateField();
		UpdateShot();
	}
	else if (death == DEATH_DONE)
	{
		C->shot = false;
		CreateField();
		LoseLife(0, true);
	}
}

static void DrawGame(void)
{
	//the rail and the cannon on it, the barrel on the side it faces
	Gfx_Rect(COLORS_RAIL_X, PLAY_TOP, COLORS_RAIL_W, PLAY_HEIGHT, ColorDark);
	Gfx_Rect(COLORS_CENTER - 1, PLAY_TOP, 2, PLAY_HEIGHT, ColorGrey);
	Gfx_Rect(COLORS_CENTER - COLORS_CANNON / 2 - 1, (int16_t)(C->playerY - COLORS_CANNON / 2), COLORS_CANNON, COLORS_CANNON, ColorWhite);
	Gfx_Rect((C->dir > 0) ? (COLORS_CENTER + 2) : (COLORS_CENTER - 6), (int16_t)(C->playerY - 1), 3, 3, ColorWhite);
	for (uint8_t side = 0; side < 2; side++)
		for (uint8_t row = 0; row < COLORS_ROWS; row++)
		{
			const ColorsBar* bar = &C->bars[side][row];
			if (!bar->segs)
				continue;
			const int16_t w = (int16_t)(bar->segs * COLORS_SEG_W);
			//a bar at the rail blinks before the life goes
			if ((bar->segs == COLORS_MAX_SEGS) && !PlayerShown())
				continue;
			Gfx_Rect(side ? (int16_t)(WINDOW_WIDTH - w) : 0, RowY(row), w, COLORS_BAR_H, barColors[bar->color]);
		}
	if (C->shot)
		Gfx_Rect((int16_t)(C->shotX - 2), (int16_t)(C->shotY - 1), 5, 2, ColorTitle);
}

const GameDef gameColors = { InitGame, UpdateGame, DrawGame, true };
