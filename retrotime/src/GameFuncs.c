#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "GameFuncs.h"
#include "Commonvars.h"

//multi line text straight to the screen. tft.drawChar already matches what the
//framebuffer version did per character, a 6x8 cell with the background only
//painted when it differs from the text colour, so only the line breaks are
//handled here. Advances match the old code, 6 pixels per char and 9 per line
void tftPrint(int16_t x, int16_t y, const char* str, uint16_t color, uint16_t bg, uint8_t size)
{
	int16_t cursorX = x;
	int16_t cursorY = y;
	if (!str)
		return;
#if LOVYANGFX
	//LovyanGFX's drawChar that takes the colours hands them to the font the other way
	//round, set them as the text colour instead. Its default font is the same 6x8 GLCD
	//font and a background equal to the text colour is left out here as well
	Gfx_setTextColor(color, bg);
	Gfx_setTextSize(size);
#endif
#if SCREENBUFFER == 0
	//Straight to the display every character would be a write transaction of its own, and
	//the chip select sits on the I/O expander: that is I2C traffic per character. One
	//transaction for the whole text instead. Into a buffer nothing is sent, so nothing to do
	Gfx_startWrite();
#endif
	while (*str)
	{
		if (*str == '\n')
		{
			cursorY += 9 * size;
			cursorX = x;
			str++;
			continue;
		}
#if LOVYANGFX
		Gfx_drawChar((uint8_t)*str, cursorX, cursorY);
#else
		Gfx_drawChar(cursorX, cursorY, *str, color, bg, size);
#endif
		cursorX += 6 * size;
		str++;
	}
#if SCREENBUFFER == 0
	Gfx_endWrite();
#endif
}

//A 32 bit linear congruential generator with the constants of Numerical Recipes. Its low bits
//repeat quickly, so the answer is taken from the top 16
static uint32_t rngState = 1;

void RandSeed(uint32_t seed)
{
	rngState = seed;
	//the first values after a small seed are small as well, step past them
	for (int i = 0; i < 4; i++)
		rngState = rngState * 1664525u + 1013904223u;
}

uint16_t Rand(uint16_t n)
{
	rngState = rngState * 1664525u + 1013904223u;
	if (n == 0)
		return 0;
	return (uint16_t)((rngState >> 16) % n);
}

void IntToStr(char* out, int32_t value)
{
	char tmp[12];
	uint8_t n = 0;
	//worked out as unsigned: a signed division is what both Gamebuino META web emulators get
	//wrong, see Platform.h
	uint32_t v = (value < 0) ? (uint32_t)(-value) : (uint32_t)value;
	do
	{
		tmp[n++] = (char)('0' + (v % 10u));
		v /= 10u;
	} while (v && (n < sizeof(tmp)));
	if (value < 0)
		*out++ = '-';
	while (n)
		*out++ = tmp[--n];
	*out = '\0';
}

uint8_t WrapText(const char* text, uint8_t maxChars, uint16_t* lineStart, uint8_t* lineLen, uint8_t maxLines)
{
	uint8_t lines = 0;
	uint16_t pos = 0;
	while (text[pos] && (lines < maxLines))
	{
		//the longest stretch that fits, ending at a space or the end
		uint16_t start = pos;
		uint16_t lastBreak = 0xFFFF;
		uint16_t i = pos;
		while (text[i] && (text[i] != '\n') && (i - start < maxChars))
		{
			if (text[i] == ' ')
				lastBreak = i;
			i++;
		}
		uint16_t end;
		if (!text[i] || (text[i] == '\n'))
			end = i;
		else if (text[i] == ' ')
			end = i;
		else if (lastBreak != 0xFFFF)
			end = lastBreak;
		else
			end = i;
		lineStart[lines] = start;
		lineLen[lines] = (uint8_t)(end - start);
		lines++;
		pos = end;
		//the space or newline the line was broken at is not shown on either line
		if ((text[pos] == ' ') || (text[pos] == '\n'))
			pos++;
	}
	return lines;
}

bool MenuRepeat(uint8_t button)
{
	static uint8_t heldButton = 0;
	static int heldSince = 0;
	if (!(currButtons & button))
	{
		if (heldButton == button)
			heldButton = 0;
		return false;
	}
	if (!(prevButtons & button))
	{
		heldButton = button;
		heldSince = framecount;
		return true;
	}
	if (heldButton != button)
		return false;
	//framecount only goes up, so the difference is never negative
	uint32_t held = (uint32_t)(framecount - heldSince);
	return (held >= MENU_REPEAT_DELAY) && (((held - MENU_REPEAT_DELAY) % MENU_REPEAT_RATE) == 0);
}
