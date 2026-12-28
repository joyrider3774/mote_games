#ifndef GAMEUTIL_H
#define GAMEUTIL_H

#include <stdint.h>
#include <stdbool.h>
#include "Defines.h"

//Small helpers the games share. Nothing here divides a signed number: libgcc's signed division is
//what both Gamebuino META web emulators get the sign of wrong (-8 / 2 comes back as +4)

//a fixed point value to whole pixels, rounded towards 0
int16_t FpInt(int32_t v);

#define FP(x) ((int32_t)(x) << FP_SHIFT)

static inline int32_t Abs32(int32_t v)
{
	return (v < 0) ? -v : v;
}

//true when two rectangles overlap
bool Overlap(int16_t ax, int16_t ay, int16_t aw, int16_t ah, int16_t bx, int16_t by, int16_t bw, int16_t bh);

//The original's tweens that slow down at the end (funcsmoothstop): 0 at the start of d frames,
//256 at the end, fast first and slow last
uint16_t SmoothStop(uint16_t t, uint16_t d);
//and the one that starts and ends slow (funcsmoothstep)
uint16_t SmoothStep(uint16_t t, uint16_t d);

//Where something in column col of cols flies in from at the start of a wave of Invaders or Brick
//Breaker, the original's 5 patterns: from the sides, from the top or both. f is how far it is,
//0 to 256 (SmoothStop), px and py are where it ends up and become where it is now. tweenY says
//whether pattern 0 brings it down from the top as well
void FlyIn(uint8_t pattern, uint8_t col, uint8_t cols, bool tweenY, uint16_t f, int32_t* px, int32_t* py);

#endif
