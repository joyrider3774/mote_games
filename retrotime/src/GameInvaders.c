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
// Invaders, the original's space invaders: 5 rows of 7 enemies, 6 asteroids shielding the player.
// The original's sizes and speeds, made 10 times smaller across and 6 times smaller down (1280x720
// to 128 by the 120 of the play field) and twice as big per frame (60 frames a second to 30)
// ===========================================================================

#define INV_ROWS 5
#define INV_COLS 7
#define INV_COUNT (INV_ROWS * INV_COLS)
#define INV_W 9
#define INV_H 7
#define INV_SPACING_X 13
#define INV_SPACING_Y 10
#define INV_START_X 5
#define INV_START_Y (PLAY_TOP + 6)
//fixed point pixels a frame, and what every enemy shot down adds
#define INV_SPEED 51
#define INV_SPEED_INC 8
#define INV_PLAYER_SPEED 410
#define INV_SHOT_SPEED 3
#define INV_PLAYER_W 11
#define INV_PLAYER_H 8
#define INV_PLAYER_Y (WINDOW_HEIGHT - INV_PLAYER_H)
#define INV_ROCKS 6
#define INV_ROCK_Y (WINDOW_HEIGHT - 26)
#define INV_ROCK_HP 50
#define INV_ENEMY_SHOTS 5
#define INV_BOOMS 8
//the enemies are lower than this above the player: they reached the asteroids
#define INV_END_DISTANCE 20
//frames the player is gone after being shot
#define INV_PLAYER_FREEZE 30

typedef struct InvShot InvShot;
struct InvShot
{
	bool alive;
	int16_t x, y;
};

typedef struct InvBoom InvBoom;
struct InvBoom
{
	uint8_t frames;
	int16_t x, y;
};

typedef struct InvadersState InvadersState;
struct InvadersState
{
	//where every enemy is, fixed point, and where it flies in from at the start of a wave
	int32_t ex[INV_COUNT], ey[INV_COUNT];
	bool alive[INV_COUNT];
	uint8_t tweenFrames[INV_COUNT];
	uint16_t tweenTick;
	uint8_t pattern;
	int32_t vx;
	int32_t playerX;
	bool playerAlive;
	uint8_t playerFreeze;
	int8_t playerLean;
	InvShot shot;
	InvShot enemyShots[INV_ENEMY_SHOTS];
	uint8_t rockHp[INV_ROCKS];
	InvBoom booms[INV_BOOMS];
	uint8_t animFrame;
};

static_assert(sizeof(InvadersState) <= GAME_MEMORY_SIZE, "Invaders does not fit in the game memory");

#define V GAME_STATE(InvadersState)

//the stars behind it all: across, down, and 1 for a bright one
static const uint8_t stars[12][3] = {
	{ 7, 12, 1 }, { 23, 40, 0 }, { 41, 21, 0 }, { 58, 66, 1 }, { 77, 33, 0 }, { 95, 52, 1 },
	{ 112, 18, 0 }, { 120, 77, 0 }, { 14, 85, 0 }, { 66, 98, 0 }, { 33, 63, 1 }, { 101, 92, 0 }
};

static const GfxSheet* const invSheets[INV_ROWS] = { &sprInvader3, &sprInvader2, &sprInvader2, &sprInvader1, &sprInvader1 };

static bool Tweening(void)
{
	for (uint8_t i = 0; i < INV_COUNT; i++)
		if (V->alive[i] && (V->tweenTick < V->tweenFrames[i]))
			return true;
	return false;
}

static void CreateInvaders(void)
{
	V->pattern = (uint8_t)Rand(5);
	V->tweenTick = 0;
	V->vx = INV_SPEED;
	for (uint8_t y = 0; y < INV_ROWS; y++)
		for (uint8_t x = 0; x < INV_COLS; x++)
		{
			const uint8_t i = (uint8_t)(y * INV_COLS + x);
			V->alive[i] = true;
			V->ex[i] = FP(INV_START_X + x * INV_SPACING_X);
			V->ey[i] = FP(INV_START_Y + y * INV_SPACING_Y);
			//every enemy takes 1 to 1.6 seconds to fly in, as the original
			V->tweenFrames[i] = (uint8_t)(LOGIC_RATE + Rand(LOGIC_RATE * 6 / 10));
		}
}

//where enemy i shows: during the fly in on its way from the side or the top the pattern picks
static void EnemyPos(uint8_t i, int16_t* x, int16_t* y)
{
	int32_t px = V->ex[i], py = V->ey[i];
	if (V->tweenTick < V->tweenFrames[i])
	{
		FlyIn(V->pattern, (uint8_t)(i % (unsigned)INV_COLS), INV_COLS, true, SmoothStop(V->tweenTick, V->tweenFrames[i]), &px, &py);
	}
	*x = FpInt(px);
	*y = FpInt(py);
}

static void Boom(int16_t x, int16_t y)
{
	for (uint8_t i = 0; i < INV_BOOMS; i++)
		if (!V->booms[i].frames)
		{
			V->booms[i].frames = 12;
			V->booms[i].x = (int16_t)(x - 4);
			V->booms[i].y = (int16_t)(y - 4);
			break;
		}
	PlaySound(sndExplode);
}

static void ClearShots(void)
{
	V->shot.alive = false;
	for (uint8_t i = 0; i < INV_ENEMY_SHOTS; i++)
		V->enemyShots[i].alive = false;
}

static void InitGame(void)
{
	lives = 3;
	CreateInvaders();
	V->playerX = FP(HALFWINDOWWIDTH);
	V->playerAlive = true;
	for (uint8_t i = 0; i < INV_ROCKS; i++)
		V->rockHp[i] = INV_ROCK_HP;
}

//the asteroid's size by what is left of it: 12 or 8 pixels
static uint8_t RockFrame(uint8_t i)
{
	return (V->rockHp[i] > INV_ROCK_HP / 2) ? 0 : 1;
}

static int16_t RockX(uint8_t i)
{
	//spread from the left edge to the right one, the outer ones half off the screen
	return (int16_t)((i * WINDOW_WIDTH) / (unsigned)(INV_ROCKS - 1));
}

//true when the point hit an asteroid, which then loses a point
static bool HitRock(int16_t x, int16_t y)
{
	for (uint8_t i = 0; i < INV_ROCKS; i++)
	{
		if (!V->rockHp[i])
			continue;
		const int16_t half = (int16_t)((RockFrame(i) == 0) ? 5 : 3);
		if ((x >= RockX(i) - half) && (x <= RockX(i) + half) && (y >= INV_ROCK_Y - half) && (y <= INV_ROCK_Y + half))
		{
			V->rockHp[i]--;
			Boom(x, y);
			return true;
		}
	}
	return false;
}

static void UpdatePlayer(void)
{
	if (!V->playerAlive)
	{
		if (V->playerFreeze)
			V->playerFreeze--;
		else
			V->playerAlive = true;
		return;
	}
	V->playerLean = 0;
	if (HELD(BUTTON_LEFT))
	{
		V->playerX -= INV_PLAYER_SPEED;
		V->playerLean = -1;
	}
	if (HELD(BUTTON_RIGHT))
	{
		V->playerX += INV_PLAYER_SPEED;
		V->playerLean = 1;
	}
	if (V->playerX < FP(INV_PLAYER_W / 2))
		V->playerX = FP(INV_PLAYER_W / 2);
	if (V->playerX > FP(WINDOW_WIDTH - INV_PLAYER_W / 2 - 1))
		V->playerX = FP(WINDOW_WIDTH - INV_PLAYER_W / 2 - 1);
	if (PRESSED(BUTTON_A) && !V->shot.alive)
	{
		V->shot.alive = true;
		V->shot.x = FpInt(V->playerX);
		V->shot.y = INV_PLAYER_Y;
		PlaySound(sndShoot);
	}
}

static void UpdateShot(void)
{
	if (!V->shot.alive)
		return;
	V->shot.y = (int16_t)(V->shot.y - INV_SHOT_SPEED);
	if (V->shot.y < PLAY_TOP)
	{
		V->shot.alive = false;
		return;
	}
	for (uint8_t i = 0; i < INV_COUNT; i++)
	{
		if (!V->alive[i])
			continue;
		int16_t x, y;
		EnemyPos(i, &x, &y);
		if ((V->shot.x >= x) && (V->shot.x < x + INV_W) && (V->shot.y < y + INV_H) && (V->shot.y + 3 > y))
		{
			V->alive[i] = false;
			V->shot.alive = false;
			Boom((int16_t)(x + INV_W / 2), (int16_t)(y + INV_H / 2));
			const uint8_t row = (uint8_t)(i / (unsigned)INV_COLS);
			AddScore((row < 1) ? 25 : ((row < 3) ? 20 : 10));
			V->vx += (V->vx < 0) ? -INV_SPEED_INC : INV_SPEED_INC;
			return;
		}
	}
	if (HitRock(V->shot.x, V->shot.y))
		V->shot.alive = false;
}

static void UpdateEnemyShots(bool tweening)
{
	//an enemy at the bottom of a column fires now and then, the original's 1 in 100 at 60 frames
	if (!tweening && (Rand(50) == 0))
	{
		uint8_t col = (uint8_t)Rand(INV_COLS);
		for (uint8_t tries = 0; tries < INV_COLS; tries++)
		{
			int8_t row;
			for (row = INV_ROWS - 1; row >= 0; row--)
				if (V->alive[row * INV_COLS + col])
					break;
			if (row >= 0)
			{
				for (uint8_t s = 0; s < INV_ENEMY_SHOTS; s++)
					if (!V->enemyShots[s].alive)
					{
						int16_t x, y;
						EnemyPos((uint8_t)(row * INV_COLS + col), &x, &y);
						V->enemyShots[s].alive = true;
						V->enemyShots[s].x = (int16_t)(x + INV_W / 2);
						V->enemyShots[s].y = (int16_t)(y + INV_H);
						PlaySound(sndEnemyShoot);
						break;
					}
				break;
			}
			col = (uint8_t)((col + 1u) % INV_COLS);
		}
	}
	for (uint8_t s = 0; s < INV_ENEMY_SHOTS; s++)
	{
		InvShot* sh = &V->enemyShots[s];
		if (!sh->alive)
			continue;
		sh->y = (int16_t)(sh->y + INV_SHOT_SPEED);
		if (sh->y >= WINDOW_HEIGHT)
		{
			sh->alive = false;
			continue;
		}
		const int16_t px = FpInt(V->playerX);
		if (V->playerAlive && (sh->x >= px - INV_PLAYER_W / 2 + 1) && (sh->x <= px + INV_PLAYER_W / 2 - 1) && (sh->y + 3 >= INV_PLAYER_Y + 2))
		{
			sh->alive = false;
			V->playerAlive = false;
			V->playerFreeze = INV_PLAYER_FREEZE;
			Boom(px, INV_PLAYER_Y + INV_PLAYER_H / 2);
			LoseLife(150, false);
			continue;
		}
		if (HitRock(sh->x, (int16_t)(sh->y + 2)))
			sh->alive = false;
	}
}

static void UpdateInvaders(bool playing)
{
	bool any = false;
	int16_t left = WINDOW_WIDTH, right = 0, bottom = 0;
	for (uint8_t i = 0; i < INV_COUNT; i++)
	{
		if (!V->alive[i])
			continue;
		any = true;
		const int16_t x = FpInt(V->ex[i]), y = FpInt(V->ey[i]);
		if (x < left) left = x;
		if (x + INV_W > right) right = (int16_t)(x + INV_W);
		if (y + INV_H > bottom) bottom = (int16_t)(y + INV_H);
	}
	if (!any)
	{
		AddScore(250);
		CreateInvaders();
		ClearShots();
		PlaySound(sndSuccess);
		return;
	}
	const bool tweening = Tweening();
	if (tweening)
	{
		V->tweenTick++;
		return;
	}
	if (!playing)
		return;
	//against a side: everybody a step down and the other way
	if (((V->vx < 0) && (FP(left) + V->vx < 0)) || ((V->vx > 0) && (FP(right) + V->vx > FP(WINDOW_WIDTH))))
	{
		for (uint8_t i = 0; i < INV_COUNT; i++)
			V->ey[i] += FP(INV_SPACING_Y) >> 2;
		V->vx = -V->vx;
	}
	for (uint8_t i = 0; i < INV_COUNT; i++)
		V->ex[i] += V->vx;
	if (bottom > INV_PLAYER_Y - INV_END_DISTANCE)
	{
		CreateInvaders();
		ClearShots();
		LoseLife(250, false);
	}
}

static void UpdateGame(bool playing)
{
	if ((gameTicks & 7) == 0)
		V->animFrame ^= 1;
	for (uint8_t i = 0; i < INV_BOOMS; i++)
		if (V->booms[i].frames)
			V->booms[i].frames--;
	UpdateInvaders(playing);
	if (!playing)
		return;
	UpdateEnemyShots(Tweening());
	UpdatePlayer();
	UpdateShot();
}

static void DrawGame(void)
{
	for (uint8_t i = 0; i < 12; i++)
		Gfx_Rect(stars[i][0], (int16_t)(PLAY_TOP + stars[i][1]), 1, 1, stars[i][2] ? ColorWhite : ColorGrey);
	for (uint8_t i = 0; i < INV_ROCKS; i++)
		if (V->rockHp[i])
			Gfx_Sprite(&sprAsteroid, RockFrame(i), (int16_t)(RockX(i) - 6), INV_ROCK_Y - 6, 0);
	for (uint8_t i = 0; i < INV_COUNT; i++)
	{
		if (!V->alive[i])
			continue;
		int16_t x, y;
		EnemyPos(i, &x, &y);
		Gfx_Sprite(invSheets[i / (unsigned)INV_COLS], V->animFrame, x, y, 0);
	}
	if (V->playerAlive)
		Gfx_Sprite(&sprInvPlayer, 0, (int16_t)(FpInt(V->playerX) - INV_PLAYER_W / 2), INV_PLAYER_Y, 0);
	if (V->shot.alive)
		Gfx_Rect(V->shot.x, V->shot.y, 1, 3, 0x07FF);
	for (uint8_t s = 0; s < INV_ENEMY_SHOTS; s++)
		if (V->enemyShots[s].alive)
			Gfx_Rect(V->enemyShots[s].x, V->enemyShots[s].y, 1, 3, 0xFB2C);
	for (uint8_t i = 0; i < INV_BOOMS; i++)
		if (V->booms[i].frames)
			Gfx_Sprite(&sprExplosion, (uint8_t)((12 - V->booms[i].frames) >> 2), V->booms[i].x, V->booms[i].y, 0);
}

const GameDef gameInvaders = { InitGame, UpdateGame, DrawGame, false };
