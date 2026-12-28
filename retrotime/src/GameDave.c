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
// Faster Dave, the original's fast eddie: 5 floors joined by ladders, enemies walking the floors,
// magic balls to collect and a key on the top floor carried by a big enemy that only becomes small
// enough to jump over after 9 balls. Every 5 levels the enemies change
// ===========================================================================

#define DAVE_ROWS 5
#define DAVE_ROW_SPACING 24
#define DAVE_FLOOR_H 4
#define DAVE_W 10
#define DAVE_H 14
#define DAVE_ENEMY 8
#define DAVE_ENEMY_BIG 16
#define DAVE_LADDERS 8
#define DAVE_ENEMIES 10
#define DAVE_ORBS 2
#define DAVE_ORB 6
//everything walks at the same speed, as the original, fixed point pixels a frame
#define DAVE_SPEED 328
#define DAVE_CLIMB_SPEED 171
#define DAVE_JUMP_SPEED 573
#define DAVE_GRAVITY 64
#define DAVE_ORB_SPEED 102
//the enemy on the bottom floor waits 6 seconds before it starts walking
#define DAVE_WAIT_FRAMES (6 * LOGIC_RATE)
//balls a level holds, and how many open the way to the key
#define DAVE_ORBS_PER_LEVEL 10
#define DAVE_ORBS_FOR_KEY 9

#define DS_IDLE 0
#define DS_LEFT 1
#define DS_RIGHT 2
#define DS_JUMP 3
#define DS_CLIMBUP 4
#define DS_CLIMBDOWN 5

#define ES_IDLE 0
#define ES_LEFT 1
#define ES_WAIT 2
#define ES_RIGHT 3

typedef struct DaveEnemy DaveEnemy;
struct DaveEnemy
{
	bool alive;
	uint8_t row, state, group, size;
	int32_t x;
	uint16_t waitFrames;
};

typedef struct DaveOrb DaveOrb;
struct DaveOrb
{
	bool alive;
	uint8_t row;
	uint8_t state;
	int32_t x;
};

typedef struct DaveState DaveState;
struct DaveState
{
	//the column (of 10 across) of the two ladders up from every floor but the top one
	uint8_t ladderCol[DAVE_LADDERS];
	DaveEnemy enemies[DAVE_ENEMIES];
	uint8_t topEnemy;
	DaveOrb orbs[DAVE_ORBS];
	uint8_t collected, created;
	//Dave: across (middle, fixed point), the floor he is on and how far above it he is (fixed point)
	int32_t px;
	uint8_t row;
	int32_t lift;
	int32_t vy;
	int8_t jumpDir;
	uint8_t state;
	bool facingLeft;
	uint8_t anim;
};

static_assert(sizeof(DaveState) <= GAME_MEMORY_SIZE, "Faster Dave does not fit in the game memory");

#define D GAME_STATE(DaveState)

//the top of floor r, what stands on it stands there
static int16_t FloorY(uint8_t r)
{
	return (int16_t)(PLAY_TOP + (r + 1) * DAVE_ROW_SPACING - DAVE_FLOOR_H);
}

//the middle across of ladder i
static int16_t LadderX(uint8_t i)
{
	return (int16_t)((D->ladderCol[i] * WINDOW_WIDTH + WINDOW_WIDTH / 2) / 10u);
}

//the floor below the top of ladder i: ladders 0 and 1 go up from floor 1 to floor 0, and so on
static uint8_t LadderRow(uint8_t i)
{
	return (uint8_t)(1 + (i >> 1));
}

static void CreateLadders(void)
{
	for (uint8_t y = 0; y < DAVE_ROWS - 1; y++)
	{
		const uint8_t c = (uint8_t)(1 + Rand(4));
		D->ladderCol[y * 2] = c;
		D->ladderCol[y * 2 + 1] = (uint8_t)(c + 5);
	}
}

static void CreateEnemy(uint8_t row, int16_t x, uint8_t state, uint8_t group, bool big)
{
	for (uint8_t i = 0; i < DAVE_ENEMIES; i++)
	{
		DaveEnemy* e = &D->enemies[i];
		if (e->alive)
			continue;
		if (row == 0)
			D->topEnemy = i;
		e->alive = true;
		e->row = row;
		e->state = state;
		e->group = group;
		e->size = big ? DAVE_ENEMY_BIG : DAVE_ENEMY;
		e->x = FP(x);
		e->waitFrames = (state == ES_WAIT) ? DAVE_WAIT_FRAMES : 0;
		return;
	}
}

//The original's enemies, which change every 5 levels, besides the big one on the top floor that is
//always there. Each is its floor, where it starts in tenths of the width, how it starts and the
//group it turns with: E(row, tenths, state, group)
#define E(r, t, s, g) (uint16_t)((r) | ((t) << 3) | ((s) << 7) | ((g) << 9))
static const uint16_t enemySets[5][6] = {
	//levels 1-5 after a life was lost, and after the level before was finished
	{ E(1, 1, ES_IDLE, 1), E(2, 5, ES_RIGHT, 2), E(3, 6, ES_IDLE, 3), E(4, 1, ES_WAIT, 4), 0, 0 },
	{ E(1, 4, ES_RIGHT, 1), E(2, 5, ES_RIGHT, 2), E(3, 6, ES_RIGHT, 3), E(4, 1, ES_WAIT, 4), 0, 0 },
	//levels 6-10, 11-15 and after
	{ E(1, 4, ES_RIGHT, 1), E(1, 5, ES_RIGHT, 1), E(2, 5, ES_RIGHT, 2), E(3, 6, ES_LEFT, 3), E(4, 1, ES_WAIT, 4), 0 },
	{ E(1, 4, ES_RIGHT, 1), E(1, 5, ES_RIGHT, 1), E(2, 5, ES_RIGHT, 2), E(3, 6, ES_LEFT, 3), E(3, 7, ES_LEFT, 3), E(4, 1, ES_WAIT, 4) },
	{ E(1, 4, ES_RIGHT, 1), E(1, 5, ES_RIGHT, 1), E(2, 5, ES_RIGHT, 2), E(3, 1, ES_RIGHT, 3), E(3, 6, ES_RIGHT, 4), E(4, 1, ES_WAIT, 5) }
};
#undef E

static void CreateEnemies(bool levelSucces)
{
	for (uint8_t i = 0; i < DAVE_ENEMIES; i++)
		D->enemies[i].alive = false;
	CreateEnemy(0, WINDOW_WIDTH / 2, ES_RIGHT, 0, true);
	const int16_t band = (int16_t)(level - 1);
	const uint8_t set = (band < 5) ? (levelSucces ? 1 : 0) : ((band < 10) ? 2 : ((band < 15) ? 3 : 4));
	for (uint8_t i = 0; (i < 6) && enemySets[set][i]; i++)
	{
		const uint16_t e = enemySets[set][i];
		CreateEnemy((uint8_t)(e & 7), (int16_t)((((e >> 3) & 15) * WINDOW_WIDTH) / 10u), (uint8_t)((e >> 7) & 3), (uint8_t)(e >> 9), false);
	}
}

static void CreateOrbs(uint8_t ignoreRow)
{
	for (uint8_t i = 0; i < DAVE_ORBS; i++)
	{
		if (D->created >= DAVE_ORBS_PER_LEVEL)
			return;
		DaveOrb* o = &D->orbs[i];
		if (o->alive)
			continue;
		//a floor other than the top one, not the one just collected on and not one with a ball
		uint8_t row;
		bool ok;
		do
		{
			row = (uint8_t)(1 + Rand(DAVE_ROWS - 1));
			ok = (row != ignoreRow);
			for (uint8_t j = 0; j < DAVE_ORBS; j++)
				if (D->orbs[j].alive && (D->orbs[j].row == row))
					ok = false;
		} while (!ok);
		o->alive = true;
		o->row = row;
		o->state = (uint8_t)Rand(3);
		o->x = FP(WINDOW_WIDTH / 7 + Rand(WINDOW_WIDTH - WINDOW_WIDTH / 6));
		D->created++;
	}
}

static void CreatePlayer(void)
{
	D->px = FP(HALFWINDOWWIDTH);
	D->row = DAVE_ROWS - 1;
	D->lift = 0;
	D->vy = 0;
	D->state = DS_IDLE;
}

static void ShrinkTopEnemy(void)
{
	D->enemies[D->topEnemy].size = DAVE_ENEMY;
}

static void NewLevel(bool levelSucces)
{
	D->collected = 0;
	D->created = 0;
	for (uint8_t i = 0; i < DAVE_ORBS; i++)
		D->orbs[i].alive = false;
	CreateLadders();
	CreatePlayer();
	CreateEnemies(levelSucces);
	CreateOrbs(0xFF);
}

static void InitGame(void)
{
	lives = 3;
	level = 1;
	NewLevel(false);
}

//Dave's box: a little narrower than his picture
static void DaveBox(int16_t* x, int16_t* y, int16_t* w, int16_t* h)
{
	*x = (int16_t)(FpInt(D->px) - 3);
	*y = (int16_t)(FloorY(D->row) - DAVE_H + 2 - FpInt(D->lift));
	*w = 6;
	*h = DAVE_H - 2;
}

static void UpdatePlayer(void)
{
	const bool busy = (D->state == DS_JUMP) || (D->state == DS_CLIMBUP) || (D->state == DS_CLIMBDOWN);
	if (!busy)
	{
		D->state = DS_IDLE;
		if (PRESSED(BUTTON_A))
		{
			D->state = DS_JUMP;
			D->vy = DAVE_JUMP_SPEED;
			D->jumpDir = HELD(BUTTON_LEFT) ? -1 : (HELD(BUTTON_RIGHT) ? 1 : 0);
			if (D->jumpDir)
				D->facingLeft = (D->jumpDir < 0);
			PlaySound(sndJump);
		}
		else if (HELD(BUTTON_UP) || HELD(BUTTON_DOWN))
		{
			//a ladder up from this floor, or down from it
			const bool up = HELD(BUTTON_UP);
			for (uint8_t i = 0; i < DAVE_LADDERS; i++)
			{
				const uint8_t lr = LadderRow(i);
				if ((up && (lr != D->row)) || (!up && (lr != D->row + 1)))
					continue;
				const int16_t lx = LadderX(i);
				if (Abs32(FpInt(D->px) - lx) > 5)
					continue;
				D->px = FP(lx);
				D->state = up ? DS_CLIMBUP : DS_CLIMBDOWN;
				break;
			}
		}
		else if (HELD(BUTTON_LEFT))
		{
			D->state = DS_LEFT;
			D->facingLeft = true;
		}
		else if (HELD(BUTTON_RIGHT))
		{
			D->state = DS_RIGHT;
			D->facingLeft = false;
		}
	}
	int8_t move = 0;
	switch (D->state)
	{
		case DS_LEFT: move = -1; break;
		case DS_RIGHT: move = 1; break;
		case DS_JUMP:
			move = D->jumpDir;
			D->lift += D->vy;
			D->vy -= DAVE_GRAVITY;
			if (D->lift <= 0)
			{
				D->lift = 0;
				D->state = DS_IDLE;
			}
			break;
		case DS_CLIMBUP:
			D->lift += DAVE_CLIMB_SPEED;
			if (D->lift >= FP(DAVE_ROW_SPACING))
			{
				D->lift = 0;
				D->row--;
				D->state = DS_IDLE;
			}
			break;
		case DS_CLIMBDOWN:
			D->lift -= DAVE_CLIMB_SPEED;
			if (D->lift <= -FP(DAVE_ROW_SPACING))
			{
				D->lift = 0;
				D->row++;
				D->state = DS_IDLE;
			}
			break;
		default:
			break;
	}
	if (move)
	{
		D->px += (move < 0) ? -DAVE_SPEED : DAVE_SPEED;
		if (D->px < FP(DAVE_W / 2))
			D->px = FP(DAVE_W / 2);
		if (D->px > FP(WINDOW_WIDTH - DAVE_W / 2))
			D->px = FP(WINDOW_WIDTH - DAVE_W / 2);
	}
}

static void Die(void)
{
	PlayerDie(100);
}

static void UpdateEnemies(void)
{
	int16_t bx, by, bw, bh;
	DaveBox(&bx, &by, &bw, &bh);
	const bool climbing = (D->state == DS_CLIMBUP) || (D->state == DS_CLIMBDOWN);
	for (uint8_t i = 0; i < DAVE_ENEMIES; i++)
	{
		DaveEnemy* e = &D->enemies[i];
		if (!e->alive)
			continue;
		if (e->state == ES_WAIT)
		{
			if (e->waitFrames)
				e->waitFrames--;
			else
				e->state = ES_RIGHT;
		}
		const int32_t half = FP(e->size >> 1);
		uint8_t turnTo = 0xFF;
		if (e->state == ES_RIGHT)
		{
			if (e->x + half + DAVE_SPEED < FP(WINDOW_WIDTH))
				e->x += DAVE_SPEED;
			else
				turnTo = ES_LEFT;
		}
		else if (e->state == ES_LEFT)
		{
			if (e->x - half - DAVE_SPEED > 0)
				e->x -= DAVE_SPEED;
			else
				turnTo = ES_RIGHT;
		}
		//a whole group turns together
		if (turnTo != 0xFF)
			for (uint8_t j = 0; j < DAVE_ENEMIES; j++)
				if (D->enemies[j].alive && (D->enemies[j].group == e->group))
					D->enemies[j].state = turnTo;
		//safe on a ladder, except from the one on the top floor
		if (climbing && (e->row != 0))
			continue;
		const int16_t ex = (int16_t)(FpInt(e->x) - (e->size >> 1) + 1);
		const int16_t ey = (int16_t)(FloorY(e->row) - e->size + 1);
		if (Overlap(bx, by, bw, bh, ex, ey, (int16_t)(e->size - 2), (int16_t)(e->size - 1)))
		{
			Die();
			return;
		}
	}
}

static void KeyPos(int16_t* x, int16_t* y)
{
	const DaveEnemy* e = &D->enemies[D->topEnemy];
	*x = (int16_t)(FpInt(e->x) - 4);
	*y = (int16_t)(FloorY(0) - e->size - 4);
}

static void UpdateOrbsAndKey(void)
{
	int16_t bx, by, bw, bh;
	DaveBox(&bx, &by, &bw, &bh);
	for (uint8_t i = 0; i < DAVE_ORBS; i++)
	{
		DaveOrb* o = &D->orbs[i];
		if (!o->alive)
			continue;
		if (o->state == 0)
		{
			o->x -= DAVE_ORB_SPEED;
			if (o->x < -FP(DAVE_ORB))
				o->x = FP(WINDOW_WIDTH + DAVE_ORB / 2);
		}
		else if (o->state == 1)
		{
			o->x += DAVE_ORB_SPEED;
			if (o->x > FP(WINDOW_WIDTH + DAVE_ORB))
				o->x = -FP(DAVE_ORB / 2);
		}
		if (Overlap(bx, by, bw, bh, (int16_t)(FpInt(o->x) - DAVE_ORB / 2), (int16_t)(FloorY(o->row) - 16), DAVE_ORB, DAVE_ORB))
		{
			const uint8_t row = o->row;
			o->alive = false;
			D->collected++;
			AddScore(D->collected * 10);
			PlaySound(sndCoin);
			if (D->collected >= DAVE_ORBS_FOR_KEY)
				ShrinkTopEnemy();
			CreateOrbs(row);
		}
	}
	int16_t kx, ky;
	KeyPos(&kx, &ky);
	if (Overlap(bx, by, bw, bh, kx, ky, 8, 4))
	{
		PlaySoundPriority(sndSuccess);
		AddScore(200);
		level++;
		NewLevel(true);
	}
}

static void UpdateGame(bool playing)
{
	if ((gameTicks & 3) == 0)
		D->anim++;
	if (!playing)
		return;
	const uint8_t death = DeathTick();
	if (death == DEATH_WAIT)
		return;
	if (death == DEATH_DONE)
	{
		CreatePlayer();
		CreateEnemies(false);
		if (D->collected >= DAVE_ORBS_FOR_KEY)
			ShrinkTopEnemy();
		LoseLife(0, true);
		return;
	}
	UpdatePlayer();
	UpdateEnemies();
	if (!deathFrames)
		UpdateOrbsAndKey();
}

static void DrawGame(void)
{
	Gfx_Rect(0, PLAY_TOP, WINDOW_WIDTH, PLAY_HEIGHT, SKIN_COLOR_OF(0x10A6, 0x0000));
	for (uint8_t r = 0; r < DAVE_ROWS; r++)
		Gfx_Pattern(&sprFloor, 0, 0, FloorY(r), WINDOW_WIDTH, DAVE_FLOOR_H, 0, 0);
	for (uint8_t i = 0; i < DAVE_LADDERS; i++)
	{
		const uint8_t lr = LadderRow(i);
		Gfx_Pattern(&sprLadder, 0, (int16_t)(LadderX(i) - 4), FloorY((uint8_t)(lr - 1)), 8, DAVE_ROW_SPACING, 0, 0);
	}
	for (uint8_t i = 0; i < DAVE_ORBS; i++)
		if (D->orbs[i].alive)
			Gfx_Sprite(&sprOrb, (uint8_t)((unsigned)(level - 1) % 5u), (int16_t)(FpInt(D->orbs[i].x) - DAVE_ORB / 2), (int16_t)(FloorY(D->orbs[i].row) - 16), 0);
	for (uint8_t i = 0; i < DAVE_ENEMIES; i++)
	{
		const DaveEnemy* e = &D->enemies[i];
		if (!e->alive)
			continue;
		//the big one is the small one twice as big
		const uint8_t big = (e->size == DAVE_ENEMY_BIG) ? GFX_SCALE2 : 0;
		const int16_t sz = (int16_t)(big ? DAVE_ENEMY * 2 : DAVE_ENEMY);
		const bool moving = (e->state == ES_LEFT) || (e->state == ES_RIGHT);
		Gfx_Sprite(&sprEnemy, moving ? (uint8_t)(D->anim % 3u) : 1, (int16_t)(FpInt(e->x) - (sz >> 1)), (int16_t)(FloorY(e->row) - sz),
			(uint8_t)(((e->state == ES_RIGHT) ? GFX_FLIPX : 0) | big));
	}
	{
		int16_t kx, ky;
		KeyPos(&kx, &ky);
		Gfx_Sprite(&sprKey, 0, kx, ky, 0);
	}
	if (PlayerShown())
	{
		//standing (0), running (1-2), jumping (3), climbing (4, mirrored every 4 pixels)
		uint8_t frame;
		bool flip = D->facingLeft;
		switch (D->state)
		{
			case DS_LEFT:
			case DS_RIGHT: frame = (uint8_t)(1 + ((D->anim >> 1) & 1)); break;
			case DS_JUMP: frame = 3; break;
			case DS_CLIMBUP:
			case DS_CLIMBDOWN:
				frame = 4;
				flip = ((uint16_t)Abs32(FpInt(D->lift)) >> 2) & 1;
				break;
			default: frame = 0; break;
		}
		Gfx_Sprite(&sprDave, frame, (int16_t)(FpInt(D->px) - DAVE_W / 2), (int16_t)(FloorY(D->row) - DAVE_H - FpInt(D->lift)), flip ? GFX_FLIPX : 0);
	}
}

const GameDef gameDave = { InitGame, UpdateGame, DrawGame, true };
