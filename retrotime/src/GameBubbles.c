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
// Bubble Buster, the original's pang: bubbles bounce over the ground and split in two smaller ones
// when the harpoon hits them. Level n starts with n big bubbles, up to 6
// ===========================================================================

#define BUB_GROUND_Y (WINDOW_HEIGHT - 8)
#define BUB_MAX 42
#define BUB_MAX_BIG 6
//bubbles move in 4 steps a frame, the original's 2 steps at 60 frames a second, with its gravity
//and bounce made 6 times smaller (720 to the 120 of the play field), in fixed point
#define BUB_STEPS 4
#define BUB_BOUNCE 427
#define BUB_HSPEED 85
#define BUB_PLAYER_W 9
#define BUB_PLAYER_H 12
#define BUB_PLAYER_Y (BUB_GROUND_Y - BUB_PLAYER_H)
#define BUB_PLAYER_SPEED 410
#define BUB_HARPOON_SPEED 3
//frames the player stands still after shooting, blinks and can not shoot after being hit
#define BUB_SHOOT_FRAMES 8
#define BUB_HURT_FRAMES 45

typedef struct Bubble Bubble;
struct Bubble
{
	uint8_t size;
	int32_t x, y;
	int16_t vx;
	int32_t vy;
};

typedef struct BubblesState BubblesState;
struct BubblesState
{
	Bubble bubbles[BUB_MAX];
	int32_t playerX;
	uint8_t shootFrames;
	uint8_t hurtFrames;
	int8_t walking;
	bool facingLeft;
	bool harpoon;
	int16_t harpoonX, harpoonY;
	uint8_t harpoonFreeze;
	uint8_t walkFrame;
};

static_assert(sizeof(BubblesState) <= GAME_MEMORY_SIZE, "Bubble Buster does not fit in the game memory");

#define P GAME_STATE(BubblesState)

//per size (1 small, 2 medium, 3 big): the radius and the gravity per step, the original's
static const uint8_t bubbleRadius[4] = { 0, 3, 5, 8 };
static const uint8_t bubbleGravity[4] = { 0, 11, 6, 4 };

static void CreateBubble(uint8_t size, int32_t x, int32_t y, bool right)
{
	for (uint8_t i = 0; i < BUB_MAX; i++)
	{
		Bubble* b = &P->bubbles[i];
		if (b->size)
			continue;
		b->size = size;
		b->x = x;
		b->y = y;
		b->vx = right ? BUB_HSPEED : -BUB_HSPEED;
		//a new bubble starts with a third of a bounce up, as the original
		b->vy = -BUB_BOUNCE / 3;
		return;
	}
}

static void CreateBubbles(void)
{
	const int16_t n = (level > BUB_MAX_BIG) ? BUB_MAX_BIG : level;
	const uint16_t spacing = (uint16_t)((unsigned)WINDOW_WIDTH / (unsigned)(n + 1));
	for (int16_t i = 1; i <= n; i++)
		CreateBubble(3, FP(i * spacing), FP(PLAY_TOP + 27), (i & 1) == 0);
}

static void InitGame(void)
{
	lives = 3;
	level = 1;
	P->playerX = FP(HALFWINDOWWIDTH);
	CreateBubbles();
}

static void PopBubble(uint8_t i)
{
	Bubble* b = &P->bubbles[i];
	AddScore(b->size * 7);
	if (b->size > 1)
	{
		CreateBubble((uint8_t)(b->size - 1), b->x - FP(4), b->y, false);
		CreateBubble((uint8_t)(b->size - 1), b->x + FP(4), b->y, true);
	}
	b->size = 0;
	PlaySound(sndPop);
}

static void UpdateBubbles(void)
{
	const int16_t px = FpInt(P->playerX);
	bool any = false;
	for (uint8_t i = 0; i < BUB_MAX; i++)
	{
		Bubble* b = &P->bubbles[i];
		if (!b->size)
			continue;
		any = true;
		const int32_t r = FP(bubbleRadius[b->size]);
		for (uint8_t s = 0; s < BUB_STEPS; s++)
		{
			b->x += b->vx;
			if ((b->x - r < 0) && (b->vx < 0))
				b->vx = (int16_t)-b->vx;
			if ((b->x + r > FP(WINDOW_WIDTH)) && (b->vx > 0))
				b->vx = (int16_t)-b->vx;
			b->vy += bubbleGravity[b->size];
			b->y += b->vy;
			if ((b->y + r >= FP(BUB_GROUND_Y)) && (b->vy > 0))
			{
				b->y = FP(BUB_GROUND_Y) - r;
				b->vy = -BUB_BOUNCE;
			}
		}
		const int16_t bx = FpInt(b->x), by = FpInt(b->y), br = bubbleRadius[b->size];
		//the player, a little smaller than its picture
		if (!P->hurtFrames && Overlap((int16_t)(bx - br + 1), (int16_t)(by - br + 1), (int16_t)(br * 2 - 2), (int16_t)(br * 2 - 2),
			(int16_t)(px - 3), BUB_PLAYER_Y + 2, 6, BUB_PLAYER_H - 2))
		{
			P->hurtFrames = BUB_HURT_FRAMES;
			P->harpoon = false;
			LoseLife(25, false);
			if (subState != SG_GAME)
				return;
		}
		//the harpoon is the line from its tip down to the ground
		if (P->harpoon && !P->harpoonFreeze && (P->harpoonX >= bx - br) && (P->harpoonX <= bx + br) && (P->harpoonY <= by + br))
		{
			PopBubble(i);
			P->harpoonFreeze = 4;
		}
	}
	if (!any)
	{
		if (level < BUB_MAX_BIG)
			level++;
		AddScore(100);
		PlaySound(sndSuccess);
		CreateBubbles();
	}
}

static void UpdatePlayer(void)
{
	if (P->hurtFrames)
		P->hurtFrames--;
	if (P->shootFrames)
	{
		P->shootFrames--;
		return;
	}
	P->walking = 0;
	if (HELD(BUTTON_LEFT))
	{
		P->playerX -= BUB_PLAYER_SPEED;
		P->walking = -1;
		P->facingLeft = true;
	}
	else if (HELD(BUTTON_RIGHT))
	{
		P->playerX += BUB_PLAYER_SPEED;
		P->walking = 1;
		P->facingLeft = false;
	}
	if (P->playerX < FP(BUB_PLAYER_W / 2))
		P->playerX = FP(BUB_PLAYER_W / 2);
	if (P->playerX > FP(WINDOW_WIDTH - BUB_PLAYER_W / 2 - 1))
		P->playerX = FP(WINDOW_WIDTH - BUB_PLAYER_W / 2 - 1);
	if (P->walking && ((gameTicks & 3) == 0))
		P->walkFrame = (uint8_t)((P->walkFrame + 1u) % 3u);
	if (PRESSED(BUTTON_A) && !P->hurtFrames && !P->harpoon)
	{
		P->harpoon = true;
		P->harpoonFreeze = 0;
		P->harpoonX = FpInt(P->playerX);
		P->harpoonY = BUB_PLAYER_Y;
		P->shootFrames = BUB_SHOOT_FRAMES;
		P->walking = 0;
		PlaySound(sndShoot);
	}
}

static void UpdateHarpoon(void)
{
	if (!P->harpoon)
		return;
	if (P->harpoonFreeze)
	{
		if (--P->harpoonFreeze == 0)
			P->harpoon = false;
		return;
	}
	P->harpoonY = (int16_t)(P->harpoonY - BUB_HARPOON_SPEED);
	if (P->harpoonY <= PLAY_TOP)
	{
		P->harpoonY = PLAY_TOP;
		P->harpoonFreeze = 6;
	}
}

static void UpdateGame(bool playing)
{
	if (!playing)
		return;
	UpdatePlayer();
	UpdateHarpoon();
	UpdateBubbles();
}

static const GfxSheet* const bubbleSheets[4] = { NULL, &sprBubble1, &sprBubble2, &sprBubble3 };

static void DrawGame(void)
{
	//the sky, lighter towards the ground, and the ground; a black sky in black & white, where its
	//blues would be patterns behind the bubbles
	Gfx_Rect(0, PLAY_TOP, WINDOW_WIDTH, 40, SKIN_COLOR_OF(0x3B39, 0x0000));
	Gfx_Rect(0, PLAY_TOP + 40, WINDOW_WIDTH, 40, SKIN_COLOR_OF(0x5C7C, 0x0000));
	Gfx_Rect(0, PLAY_TOP + 80, WINDOW_WIDTH, BUB_GROUND_Y - PLAY_TOP - 80, SKIN_COLOR_OF(0x7DBE, 0x0000));
	Gfx_Pattern(&sprGround, 0, 0, BUB_GROUND_Y, WINDOW_WIDTH, WINDOW_HEIGHT - BUB_GROUND_Y, 0, 0);
	if (P->harpoon)
	{
		Gfx_Rect(P->harpoonX, (int16_t)(P->harpoonY + 3), 1, (int16_t)(BUB_GROUND_Y - P->harpoonY - 3), SKIN_COLOR_OF(0xC618, 0xFFFF));
		Gfx_Sprite(&sprHarpoon, 0, (int16_t)(P->harpoonX - 2), P->harpoonY, 0);
	}
	for (uint8_t i = 0; i < BUB_MAX; i++)
	{
		const Bubble* b = &P->bubbles[i];
		if (!b->size)
			continue;
		const int16_t r = bubbleRadius[b->size];
		const GfxSheet* s = bubbleSheets[b->size];
		Gfx_Sprite(s, 0, (int16_t)(FpInt(b->x) - (s->w >> 1)), (int16_t)(FpInt(b->y) - (s->h >> 1)), 0);
		(void)r;
	}
	//standing with the back turned when shooting or still, walking frames to the side; blinking
	//while hurt
	if (!P->hurtFrames || (P->hurtFrames & 2))
	{
		//the walking frames walk right, mirrored to walk left
		const uint8_t frame = P->walking ? (uint8_t)(1 + P->walkFrame) : 0;
		Gfx_Sprite(&sprPangPlayer, frame, (int16_t)(FpInt(P->playerX) - BUB_PLAYER_W / 2), BUB_PLAYER_Y, (P->walking < 0) ? GFX_FLIPX : 0);
	}
}

const GameDef gameBubbles = { InitGame, UpdateGame, DrawGame, true };
