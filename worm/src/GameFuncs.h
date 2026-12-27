#ifndef game_h
#define game_h

#include <stdbool.h>
//for PLATFORM_FAST_CODE, which marks the calls that run once for every pixel
#include "Platform.h"
void tftPrint(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size);
uint8_t MaxLineLen(const char* Text);

//The caves come from this generator and not from the C library's rand: rand differs from one
//compiler's library to the next, and level 5 has to be the same cave on every device
void WormSrand(uint32_t seed);
//a whole number from min up to but not including max, as the original's randint. min when the
//range is empty
int WormRandInt(int min, int max);

#endif
