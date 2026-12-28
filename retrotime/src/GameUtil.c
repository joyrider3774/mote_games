#include <stdint.h>
#include <stdbool.h>
#include "GameUtil.h"

int16_t FpInt(int32_t v)
{
	return (v >= 0) ? (int16_t)((uint32_t)v >> FP_SHIFT) : (int16_t)(-(int32_t)((uint32_t)(-v) >> FP_SHIFT));
}

bool Overlap(int16_t ax, int16_t ay, int16_t aw, int16_t ah, int16_t bx, int16_t by, int16_t bw, int16_t bh)
{
	return (ax < bx + bw) && (bx < ax + aw) && (ay < by + bh) && (by < ay + ah);
}

uint16_t SmoothStop(uint16_t t, uint16_t d)
{
	if (t >= d)
		return 256;
	const uint32_t r = (uint32_t)(d - t);
	return (uint16_t)(256 - (256u * r * r) / ((uint32_t)d * d));
}

uint16_t SmoothStep(uint16_t t, uint16_t d)
{
	if (t >= d)
		return 256;
	const uint32_t x = (256u * t) / d;
	return (uint16_t)((x * x * (768u - 2u * x)) >> 16);
}

void FlyIn(uint8_t pattern, uint8_t col, uint8_t cols, bool tweenY, uint16_t f, int32_t* px, int32_t* py)
{
	const int32_t right = FP(WINDOW_WIDTH);
	//unsigned: cols is not known while this compiles, and a signed division is what both Gamebuino
	//META web emulators get wrong
	const uint8_t third = (uint8_t)((unsigned)cols / 3u);
	const uint8_t half = (uint8_t)((unsigned)cols / 2u);
	bool fromLeft = false, fromRight = false;
	switch (pattern)
	{
		case 0:
			fromLeft = (col < third);
			fromRight = (col > (uint8_t)((unsigned)(cols * 2) / 3u));
			break;
		case 1:
			tweenY = true;
			break;
		case 2:
			fromLeft = (col < half);
			fromRight = !fromLeft;
			tweenY = false;
			break;
		case 3:
			fromLeft = true;
			tweenY = false;
			break;
		default:
			fromRight = true;
			tweenY = false;
			break;
	}
	if (fromLeft)
		*px = (*px * f) >> 8;
	if (fromRight)
		*px = right - (((right - *px) * f) >> 8);
	if (tweenY)
		*py = (*py * f) >> 8;
}
