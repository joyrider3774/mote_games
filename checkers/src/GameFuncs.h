#ifndef GAMEFUNCS_H
#define GAMEFUNCS_H

#include <stdint.h>
#include <stdbool.h>
#include "Platform.h"

//text straight to the screen, for the debug header Main.cpp draws over everything
void tftPrint(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size);

//The games' own random numbers rather than the C library's rand, which differs from one compiler's
//library to the next and on some of them is a lot of code
void RandSeed(uint32_t seed);
//0 up to but not including n (n > 0)
uint16_t Rand(uint16_t n);

//a number as text, value can be negative
void IntToStr(char* out, int32_t value);

//Breaks text into lines of at most maxChars characters at the spaces (and at '\n'). lineStart gets
//where each line starts and lineLen how long it is; returns the number of lines, at most maxLines
uint8_t WrapText(const char* text, uint8_t maxChars, uint16_t* lineStart, uint8_t* lineLen, uint8_t maxLines);

//a held d-pad direction in the menus: true on the press and then every MENU_REPEAT_RATE frames
//after MENU_REPEAT_DELAY
bool MenuRepeat(uint8_t button);

#endif
