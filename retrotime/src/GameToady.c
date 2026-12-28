#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <assert.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "Sprites.h"
#include "Game.h"
#include "GameUtil.h"
#include "Games.h"

// ===========================================================================
// Toady, the original's frogger: rows of road, water and grass 8 pixels high scroll down, the pet
// has to keep going up. Everything on a row moves together at the row's speed, so a row keeps a
// bit for every one of its 16 places that holds a car or a plant and how far they have moved,
// where the original keeps up to 1000 separate objects
// ===========================================================================

#define TOADY_CELL 8
#define TOADY_COLS 16
//the rows kept: the 15 that fit, the one coming in at the top and the one going out at the bottom
#define TOADY_RING 17
#define TOADY_START_ROW 6
#define TOADY_LEVELS 5

#define ROW_WATER 0
#define ROW_ROAD 1
#define ROW_GRASS 2

#define FRUIT_NONE 0xFF

//the original's 9 kinds of row: what it is, the car or plant on it, its speed (the original's in
//pixels a frame at 60 frames a second on rows 48 high, here fixed point on rows 8 high at 30), the
//least room between groups of cars or plants and the most of them in a group
typedef struct ToadyRowType ToadyRowType;
struct ToadyRowType
{
	uint8_t type;
	uint8_t kind;
	uint16_t speed;
	uint8_t minSpace;
	uint8_t maxRepeats;
};

static const ToadyRowType rowTypes[9] = {
	{ ROW_WATER, 0, 85, 2, 4 },
	{ ROW_WATER, 0, 171, 3, 2 },
	{ ROW_WATER, 0, 256, 4, 3 },
	{ ROW_ROAD, 0, 171, 4, 2 },
	{ ROW_ROAD, 1, 85, 3, 2 },
	{ ROW_ROAD, 2, 597, 17, 1 },
	{ ROW_ROAD, 3, 128, 4, 2 },
	{ ROW_ROAD, 4, 213, 3, 2 },
	{ ROW_GRASS, 0, 0, 2, 2 }
};
#define ROWTYPE_WATER_FIRST 0
#define ROWTYPE_WATER_LAST 2
#define ROWTYPE_ROAD_FIRST 3
#define ROWTYPE_ROAD_LAST 7
#define ROWTYPE_GRASS 8

//fixed point pixels a frame the world scrolls down, and what each level adds
#define TOADY_WORLD_SPEED 43
static const uint8_t levelSpeeds[TOADY_LEVELS] = { 0, 21, 43, 85, 128 };
//rows that have to come in before the next level
static const uint16_t levelRows[TOADY_LEVELS] = { 30, 90, 240, 570, 0xFFFF };

//every this many plants carries a fruit: cherry, apple, lemon, worth 50, 25, 10
static const uint8_t fruitTrigger[3] = { 103, 57, 23 };
static const uint8_t fruitScore[3] = { 50, 25, 10 };

typedef struct ToadyRow ToadyRow;
struct ToadyRow
{
	uint8_t rowType;
	int8_t dir;
	uint16_t speed;
	//how far the row has moved, fixed point, 0 up to the width of the screen
	int32_t offset;
	uint16_t objects;
	uint8_t fruitCol, fruitKind;
};

typedef struct ToadyState ToadyState;
struct ToadyState
{
	ToadyRow rows[TOADY_RING];
	//the logical number of the bottom row, and how far it has moved down, fixed point
	uint16_t baseRow;
	int32_t scroll;
	//the next row to be made, and how they are picked
	uint16_t nextRow;
	uint8_t prevRowType;
	uint8_t nextType;
	uint8_t typeCount, typeCountMax;
	uint16_t plants;
	uint16_t rowsSpawned;
	//the pet: its middle across, the logical row it is on, the furthest row reached
	int16_t px;
	uint16_t prow;
	uint16_t maxRow;
	uint8_t facing;
	uint8_t waterFrame;
};

static_assert(sizeof(ToadyState) <= GAME_MEMORY_SIZE, "Toady does not fit in the game memory");

#define T GAME_STATE(ToadyState)

static const GfxSheet* const carSheets[5] = { &sprCar1, &sprCar2, &sprCar3, &sprCar4, &sprCar5 };

static ToadyRow* Row(uint16_t logical)
{
	return &T->rows[logical % (unsigned)TOADY_RING];
}

//the top of a logical row on the screen
static int16_t RowY(uint16_t logical)
{
	//rows below the bottom one are never asked for, so the difference is never negative
	return (int16_t)(WINDOW_HEIGHT - TOADY_CELL - (int16_t)((logical - T->baseRow) * TOADY_CELL) + FpInt(T->scroll));
}

//the left edge of the object in place col of a row, 0 to 127
static int16_t ObjectX(const ToadyRow* r, uint8_t col)
{
	return (int16_t)((uint16_t)(col * TOADY_CELL + FpInt(r->offset)) % (unsigned)WINDOW_WIDTH);
}

static void MakeRow(uint16_t logical, uint8_t rowType)
{
	ToadyRow* r = Row(logical);
	const ToadyRowType* t = &rowTypes[rowType];
	r->rowType = rowType;
	r->dir = Rand(2) ? 1 : -1;
	//the original's speed less its deviation
	r->speed = (t->speed > 21) ? (uint16_t)(t->speed - 21) : t->speed;
	r->offset = 0;
	r->objects = 0;
	r->fruitCol = FRUIT_NONE;
	if (t->type == ROW_GRASS)
		return;
	//groups of up to maxRepeats, with more than minSpace places between the groups
	uint8_t maxRepeats = (uint8_t)(1 + Rand(t->maxRepeats));
	uint8_t repeats = 0;
	uint8_t lastPlaced = 0;
	for (uint8_t x = 0; x < TOADY_COLS; x++)
	{
		if ((x - lastPlaced > t->minSpace) || (repeats < maxRepeats))
		{
			if (x - lastPlaced > t->minSpace)
			{
				maxRepeats = (uint8_t)(1 + Rand(t->maxRepeats));
				repeats = 0;
			}
			lastPlaced = x;
			repeats++;
			r->objects |= (uint16_t)(1u << x);
			if (t->type == ROW_WATER)
			{
				T->plants++;
				for (uint8_t f = 0; f < 3; f++)
					if ((T->plants % (unsigned)fruitTrigger[f]) == 0)
					{
						r->fruitCol = x;
						r->fruitKind = f;
					}
			}
		}
	}
}

//the next row on top: a few of road or water, then grass, and the other way or the same
static void NextRow(void)
{
	uint8_t rowType;
	if (T->nextType == ROW_ROAD)
	{
		rowType = (uint8_t)(ROWTYPE_ROAD_FIRST + Rand(ROWTYPE_ROAD_LAST - ROWTYPE_ROAD_FIRST + 1));
		if (rowType == T->prevRowType)
			rowType = (rowType >= ROWTYPE_ROAD_LAST) ? ROWTYPE_ROAD_FIRST : (uint8_t)(rowType + 1);
	}
	else
	{
		rowType = (uint8_t)(ROWTYPE_WATER_FIRST + Rand(ROWTYPE_WATER_LAST - ROWTYPE_WATER_FIRST + 1));
		if (rowType == T->prevRowType)
			rowType = (rowType >= ROWTYPE_WATER_LAST) ? ROWTYPE_WATER_FIRST : (uint8_t)(rowType + 1);
	}
	T->prevRowType = rowType;
	if (T->typeCount == T->typeCountMax)
	{
		rowType = ROWTYPE_GRASS;
		T->typeCountMax = (uint8_t)(2 + Rand(3));
		T->typeCount = 0;
		T->nextType = Rand(2) ? ROW_WATER : ROW_ROAD;
	}
	else
		T->typeCount++;
	MakeRow(T->nextRow, rowType);
	T->nextRow++;
}

static void CreateWorld(void)
{
	T->baseRow = 0;
	T->scroll = 0;
	T->nextRow = 0;
	T->plants = 0;
	T->prevRowType = 0xFF;
	T->nextType = ROW_ROAD;
	T->typeCount = 0;
	T->typeCountMax = (uint8_t)Rand(5);
	while (T->nextRow < TOADY_RING)
	{
		if (T->nextRow < TOADY_START_ROW + 1)
		{
			MakeRow(T->nextRow, ROWTYPE_GRASS);
			T->nextRow++;
		}
		else
			NextRow();
	}
	T->px = HALFWINDOWWIDTH + TOADY_CELL / 2;
	T->prow = TOADY_START_ROW;
	T->maxRow = TOADY_START_ROW;
	T->facing = 3;
}

static void InitGame(void)
{
	lives = 3;
	level = 1;
	T->rowsSpawned = 0;
	CreateWorld();
}

static void Die(void)
{
	PlayerDie(150);
}

static void UpdatePlayer(void)
{
	if (PRESSED(BUTTON_LEFT))
	{
		T->facing = 1;
		if (T->px - TOADY_CELL - TOADY_CELL / 2 >= 0)
		{
			T->px = (int16_t)(T->px - TOADY_CELL);
			PlaySound(sndHop);
		}
	}
	if (PRESSED(BUTTON_RIGHT))
	{
		T->facing = 2;
		if (T->px + TOADY_CELL + TOADY_CELL / 2 <= WINDOW_WIDTH)
		{
			T->px = (int16_t)(T->px + TOADY_CELL);
			PlaySound(sndHop);
		}
	}
	if (PRESSED(BUTTON_UP))
	{
		T->facing = 3;
		if (RowY((uint16_t)(T->prow + 1)) >= PLAY_TOP - TOADY_CELL / 2)
		{
			T->prow++;
			if (T->prow > T->maxRow)
			{
				AddScore(20);
				T->maxRow = T->prow;
			}
			PlaySound(sndHop);
		}
	}
	if (PRESSED(BUTTON_DOWN))
	{
		T->facing = 0;
		if ((T->prow > T->baseRow) && (RowY((uint16_t)(T->prow - 1)) + TOADY_CELL <= WINDOW_HEIGHT))
		{
			T->prow--;
			PlaySound(sndHop);
		}
	}
}

static void UpdateWorld(void)
{
	T->scroll += TOADY_WORLD_SPEED + levelSpeeds[level - 1];
	while (T->scroll >= FP(TOADY_CELL))
	{
		T->scroll -= FP(TOADY_CELL);
		T->baseRow++;
		NextRow();
		T->rowsSpawned++;
		if ((T->rowsSpawned == levelRows[level - 1]) && (level < TOADY_LEVELS))
			level++;
	}
	for (uint8_t i = 0; i < TOADY_RING; i++)
	{
		ToadyRow* r = &T->rows[i];
		if (!r->speed)
			continue;
		r->offset += (r->dir > 0) ? r->speed : -(int32_t)r->speed;
		if (r->offset < 0)
			r->offset += FP(WINDOW_WIDTH);
		if (r->offset >= FP(WINDOW_WIDTH))
			r->offset -= FP(WINDOW_WIDTH);
	}
}

static void CheckPlayer(void)
{
	//scrolled off the bottom
	if (T->prow < T->baseRow)
	{
		Die();
		return;
	}
	const int16_t y = RowY(T->prow);
	if (y + TOADY_CELL / 2 >= WINDOW_HEIGHT)
	{
		Die();
		return;
	}
	ToadyRow* r = Row(T->prow);
	const uint8_t type = rowTypes[r->rowType].type;
	if (type == ROW_GRASS)
		return;
	for (uint8_t c = 0; c < TOADY_COLS; c++)
	{
		if (!(r->objects & (1u << c)))
			continue;
		int16_t x = ObjectX(r, c);
		//an object near the right edge also shows at the left
		for (uint8_t copy = 0; copy < 2; copy++, x = (int16_t)(x - WINDOW_WIDTH))
		{
			if (type == ROW_ROAD)
			{
				if ((T->px + 3 > x + 1) && (T->px - 3 < x + carSheets[rowTypes[r->rowType].kind]->w - 1))
				{
					Die();
					return;
				}
			}
			else if ((T->px - 2 <= x + TOADY_CELL - 1) && (T->px + 2 >= x))
			{
				//on a plant: carried along with it, off the screen with it is a life
				T->px = (int16_t)(x + TOADY_CELL / 2);
				if ((T->px < 0) || (T->px > WINDOW_WIDTH))
					Die();
				if (r->fruitCol == c)
				{
					AddScore(fruitScore[r->fruitKind]);
					r->fruitCol = FRUIT_NONE;
					PlaySound(sndCollect);
				}
				return;
			}
		}
	}
	//in the water and on no plant
	if (type == ROW_WATER)
		Die();
}

static void UpdateGame(bool playing)
{
	if ((gameTicks % 12) == 0)
		T->waterFrame ^= 1;
	if (!playing)
		return;
	const uint8_t death = DeathTick();
	if (death == DEATH_DONE)
	{
		CreateWorld();
		//the points went when the pet died
		LoseLife(0, true);
	}
	if (death != DEATH_NONE)
		return;
	UpdatePlayer();
	UpdateWorld();
	CheckPlayer();
}

static void DrawGame(void)
{
	Gfx_Clip(0, PLAY_TOP, WINDOW_WIDTH, PLAY_HEIGHT);
	for (uint16_t logical = T->baseRow; logical < T->baseRow + TOADY_RING; logical++)
	{
		const ToadyRow* r = Row(logical);
		const int16_t y = RowY(logical);
		if ((y >= WINDOW_HEIGHT) || (y + TOADY_CELL <= PLAY_TOP))
			continue;
		const uint8_t type = rowTypes[r->rowType].type;
		if (type == ROW_ROAD)
			Gfx_Pattern(&sprRoad, 0, 0, y, WINDOW_WIDTH, TOADY_CELL, 0, 0);
		else if (type == ROW_WATER)
			Gfx_Pattern(&sprWater, T->waterFrame, 0, y, WINDOW_WIDTH, TOADY_CELL, 0, 0);
		else
			Gfx_Pattern(&sprWater, 2, 0, y, WINDOW_WIDTH, TOADY_CELL, 0, 0);
		if (type == ROW_GRASS)
			continue;
		const GfxSheet* s = (type == ROW_ROAD) ? carSheets[rowTypes[r->rowType].kind] : &sprPlant;
		for (uint8_t c = 0; c < TOADY_COLS; c++)
		{
			if (!(r->objects & (1u << c)))
				continue;
			const int16_t x = ObjectX(r, c);
			const int16_t oy = (int16_t)(y + ((TOADY_CELL - s->h) >> 1));
			//the cars drive right in their pictures (the original's first frame), mirrored to drive left
			const uint8_t flags = ((type == ROW_ROAD) && (r->dir < 0)) ? GFX_FLIPX : 0;
			Gfx_Sprite(s, 0, x, oy, flags);
			if (x + s->w > WINDOW_WIDTH)
				Gfx_Sprite(s, 0, (int16_t)(x - WINDOW_WIDTH), oy, flags);
			if (r->fruitCol == c)
				Gfx_Sprite(&sprFruit, r->fruitKind, (int16_t)(x + 1), (int16_t)(y + 1), 0);
		}
	}
	//the pet, blinking when it died
	if (PlayerShown())
	{
		//the picture holds down, left and up: right is left mirrored
		static const uint8_t frames[4] = { 0, 1, 1, 2 };
		Gfx_Sprite(&sprToady, frames[T->facing], (int16_t)(T->px - 4), RowY(T->prow), (T->facing == 2) ? GFX_FLIPX : 0);
	}
	Gfx_NoClip();
}

const GameDef gameToady = { InitGame, UpdateGame, DrawGame, true };
