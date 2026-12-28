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
// Brick Breaker, the original's breakout: 8 rows of 14 blocks that fly in at the start of every
// wave, a paddle and a ball that speeds up a little with every hit
// ===========================================================================

#define BRK_COLS 14
#define BRK_ROWS 8
#define BRK_COUNT (BRK_COLS * BRK_ROWS)
#define BRK_CELL_W 8
#define BRK_CELL_H 4
#define BRK_X ((WINDOW_WIDTH - BRK_COLS * BRK_CELL_W) / 2)
#define BRK_Y (PLAY_TOP + 12)
#define BRK_PADDLE_W 16
#define BRK_PADDLE_H 4
#define BRK_PADDLE_Y (WINDOW_HEIGHT - 8)
//fixed point pixels a frame, A doubles it
#define BRK_PADDLE_SPEED 410
#define BRK_BALL 3
//the ball's speed, fixed point pixels a frame, and what every hit adds; it moves in 5 steps a frame
#define BRK_BALL_SPEED 512
#define BRK_BALL_SPEED_INC 9
#define BRK_BALL_STEPS 5
#define BRK_FALLING 12
#define BRK_FALL_FRAMES 30

//cells: 0 empty, 1 to 6 the colour of the row
#define BRK_EMPTY 0

typedef struct BrkFalling BrkFalling;
struct BrkFalling
{
	uint8_t frames;
	uint8_t color;
	int16_t x, y;
};

typedef struct BreakoutState BreakoutState;
struct BreakoutState
{
	uint8_t cells[BRK_COUNT];
	//frames every block takes to fly in, and the frames the wave has been flying in
	uint8_t tweenFrames[BRK_COUNT];
	uint8_t shownCells[BRK_COUNT];
	uint16_t tweenTick;
	uint8_t pattern;
	int32_t paddleX;
	int32_t ballX, ballY;
	int16_t vx, vy;
	int32_t speed;
	uint8_t ballFreeze;
	BrkFalling falling[BRK_FALLING];
	GfxGrid grid;
};

static_assert(sizeof(BreakoutState) <= GAME_MEMORY_SIZE, "Brick Breaker does not fit in the game memory");

#define K GAME_STATE(BreakoutState)

//the colours of the original's blocks, a colour a row
static const uint16_t brickColors[7] = { 0x0000, 0xF9E7, 0xFC80, 0xFF20, 0x3E68, 0x2CDF, 0xB21F };

static void CreateBlocks(void)
{
	K->pattern = (uint8_t)Rand(5);
	K->tweenTick = 0;
	for (uint8_t y = 0; y < BRK_ROWS; y++)
		for (uint8_t x = 0; x < BRK_COLS; x++)
		{
			const uint8_t i = (uint8_t)(y * BRK_COLS + x);
			K->cells[i] = (uint8_t)(1 + (y % 6u));
			//1 to 1.5 seconds each, as the original
			K->tweenFrames[i] = (uint8_t)(LOGIC_RATE + Rand(LOGIC_RATE / 2));
		}
}

static void ResetBall(void)
{
	K->ballX = FP(HALFWINDOWWIDTH + 25);
	K->ballY = FP(WINDOW_HEIGHT - 28);
	K->vx = -128;
	K->vy = 128;
	K->ballFreeze = 15;
}

static void InitGame(void)
{
	lives = 5;
	CreateBlocks();
	K->paddleX = FP(HALFWINDOWWIDTH);
	K->speed = BRK_BALL_SPEED;
	ResetBall();
}

//where block i is: on its way in from the side or the top while the wave flies in
static void BlockPos(uint8_t i, int16_t* x, int16_t* y)
{
	const uint8_t col = (uint8_t)(i % (unsigned)BRK_COLS);
	int32_t px = FP(BRK_X + col * BRK_CELL_W);
	int32_t py = FP(BRK_Y + (i / (unsigned)BRK_COLS) * BRK_CELL_H);
	if (K->tweenTick < K->tweenFrames[i])
	{
		FlyIn(K->pattern, col, BRK_COLS, (i / (unsigned)BRK_COLS) < BRK_ROWS / 2, SmoothStop(K->tweenTick, K->tweenFrames[i]), &px, &py);
	}
	*x = FpInt(px);
	*y = FpInt(py);
}

static bool Tweening(void)
{
	for (uint8_t i = 0; i < BRK_COUNT; i++)
		if (K->cells[i] && (K->tweenTick < K->tweenFrames[i]))
			return true;
	return false;
}

static void KillBlock(uint8_t i)
{
	for (uint8_t f = 0; f < BRK_FALLING; f++)
		if (!K->falling[f].frames)
		{
			BlockPos(i, &K->falling[f].x, &K->falling[f].y);
			K->falling[f].color = K->cells[i];
			K->falling[f].frames = BRK_FALL_FRAMES;
			break;
		}
	K->cells[i] = BRK_EMPTY;
}

static void UpdatePaddle(void)
{
	const int32_t speed = HELD(BUTTON_A) ? BRK_PADDLE_SPEED * 2 : BRK_PADDLE_SPEED;
	if (HELD(BUTTON_LEFT))
		K->paddleX -= speed;
	if (HELD(BUTTON_RIGHT))
		K->paddleX += speed;
	if (K->paddleX < FP(BRK_PADDLE_W / 2))
		K->paddleX = FP(BRK_PADDLE_W / 2);
	if (K->paddleX > FP(WINDOW_WIDTH - BRK_PADDLE_W / 2))
		K->paddleX = FP(WINDOW_WIDTH - BRK_PADDLE_W / 2);
}

static bool BallOnPaddle(void)
{
	const int16_t bx = FpInt(K->ballX), by = FpInt(K->ballY);
	const int16_t px = FpInt(K->paddleX);
	return Overlap((int16_t)(bx - 1), (int16_t)(by - 1), BRK_BALL, BRK_BALL, (int16_t)(px - BRK_PADDLE_W / 2), BRK_PADDLE_Y, BRK_PADDLE_W, BRK_PADDLE_H);
}

static void UpdateBall(void)
{
	if (K->ballFreeze)
	{
		K->ballFreeze--;
		return;
	}
	//the speed is never negative
	const int32_t step = (int32_t)((uint32_t)K->speed / BRK_BALL_STEPS);
	for (uint8_t s = 0; s < BRK_BALL_STEPS; s++)
	{
		K->ballX += (step * K->vx) >> 8;
		K->ballY += (step * K->vy) >> 8;
		if (K->ballX < 0)
		{
			K->ballX = 0;
			K->vx = (int16_t)Abs32(K->vx);
		}
		if (K->ballX > FP(WINDOW_WIDTH - 1))
		{
			K->ballX = FP(WINDOW_WIDTH - 1);
			K->vx = (int16_t)-Abs32(K->vx);
		}
		if (K->ballY < FP(PLAY_TOP + 1))
		{
			K->ballY = FP(PLAY_TOP + 1);
			K->vy = (int16_t)Abs32(K->vy);
		}
		if (K->ballY >= FP(WINDOW_HEIGHT))
		{
			ResetBall();
			LoseLife(100, true);
			return;
		}
		const int16_t bx = FpInt(K->ballX), by = FpInt(K->ballY);
		for (uint8_t i = 0; i < BRK_COUNT; i++)
		{
			if (!K->cells[i] || (K->tweenTick < K->tweenFrames[i]))
				continue;
			int16_t x, y;
			BlockPos(i, &x, &y);
			if (!Overlap((int16_t)(bx - 1), (int16_t)(by - 1), BRK_BALL, BRK_BALL, x, y, BRK_CELL_W - 1, BRK_CELL_H - 1))
				continue;
			//off the side or off the top or bottom, whichever the ball is further out of for the
			//block's size: dx / w against dy / h, multiplied out
			const int32_t dx = (int32_t)(bx - (x + BRK_CELL_W / 2));
			const int32_t dy = (int32_t)(by - (y + BRK_CELL_H / 2));
			if (Abs32(dx) * BRK_CELL_H > Abs32(dy) * BRK_CELL_W)
				K->vx = (int16_t)((dx < 0) ? -Abs32(K->vx) : Abs32(K->vx));
			else
				K->vy = (int16_t)((dy < 0) ? -Abs32(K->vy) : Abs32(K->vy));
			AddScore(20);
			K->speed += BRK_BALL_SPEED_INC;
			PlaySound(sndBrick);
			KillBlock(i);
			break;
		}
		if (BallOnPaddle())
		{
			const int32_t px = K->paddleX;
			if (K->ballY < FP(BRK_PADDLE_Y + 1))
			{
				//on top: back up, and off the far ends of the paddle back the way it came
				K->ballY = FP(BRK_PADDLE_Y - 2);
				K->vy = (int16_t)-Abs32(K->vy);
				if ((K->ballX >= px + FP(BRK_PADDLE_W / 2) * 5 / 7) && (K->vx < 0))
					K->vx = (int16_t)-K->vx;
				else if ((K->ballX <= px - FP(BRK_PADDLE_W / 2) * 5 / 7) && (K->vx > 0))
					K->vx = (int16_t)-K->vx;
			}
			else
				K->vx = (int16_t)((K->ballX > px) ? Abs32(K->vx) : -Abs32(K->vx));
			K->speed += BRK_BALL_SPEED_INC;
			for (uint8_t guard = 0; BallOnPaddle() && (guard < 16); guard++)
			{
				K->ballX += (step * K->vx) >> 8;
				K->ballY += (step * K->vy) >> 8;
			}
			PlaySound(sndBat);
		}
	}
}

static void UpdateGame(bool playing)
{
	for (uint8_t f = 0; f < BRK_FALLING; f++)
		if (K->falling[f].frames)
			K->falling[f].frames--;
	if (Tweening())
		K->tweenTick++;
	bool any = false;
	for (uint8_t i = 0; i < BRK_COUNT; i++)
		if (K->cells[i])
			any = true;
	if (!any)
	{
		AddScore(500);
		CreateBlocks();
		PlaySound(sndSuccess);
	}
	if (!playing)
		return;
	UpdatePaddle();
	UpdateBall();
}

static void DrawGame(void)
{
	Gfx_Rect(0, PLAY_TOP, WINDOW_WIDTH, PLAY_HEIGHT, ColorPanel);
	//the blocks in place are a grid, the ones still flying in are drawn on their own
	const bool tweening = Tweening();
	for (uint8_t i = 0; i < BRK_COUNT; i++)
	{
		K->shownCells[i] = K->cells[i];
		if (tweening && K->cells[i] && (K->tweenTick < K->tweenFrames[i]))
		{
			int16_t x, y;
			BlockPos(i, &x, &y);
			Gfx_Rect(x, y, BRK_CELL_W - 1, BRK_CELL_H - 1, brickColors[K->cells[i]]);
			K->shownCells[i] = BRK_EMPTY;
		}
	}
	K->grid.x = BRK_X;
	K->grid.y = BRK_Y;
	K->grid.cols = BRK_COLS;
	K->grid.rows = BRK_ROWS;
	K->grid.cellW = BRK_CELL_W;
	K->grid.cellH = BRK_CELL_H;
	K->grid.gap = 1;
	K->grid.cells = K->shownCells;
	K->grid.colors = brickColors;
	Gfx_Grid(&K->grid);
	//a block that was hit falls and shrinks away, the original's spin and fade
	for (uint8_t f = 0; f < BRK_FALLING; f++)
	{
		const BrkFalling* b = &K->falling[f];
		if (!b->frames)
			continue;
		const uint16_t t = (uint16_t)(BRK_FALL_FRAMES - b->frames);
		const uint16_t k = SmoothStep(t, BRK_FALL_FRAMES);
		const int16_t w = (int16_t)(((BRK_CELL_W - 1) * (256 - k)) >> 8);
		if (w > 0)
			Gfx_Rect((int16_t)(b->x + ((3 * k) >> 8)), (int16_t)(b->y + ((12 * k) >> 8)), w, BRK_CELL_H - 1, brickColors[b->color]);
	}
	Gfx_Sprite(&sprPaddle, 0, (int16_t)(FpInt(K->paddleX) - BRK_PADDLE_W / 2), BRK_PADDLE_Y, 0);
	Gfx_Sprite(&sprBall, 0, (int16_t)(FpInt(K->ballX) - 1), (int16_t)(FpInt(K->ballY) - 1), 0);
}

const GameDef gameBreakout = { InitGame, UpdateGame, DrawGame, false };
