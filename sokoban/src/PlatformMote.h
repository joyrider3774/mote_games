#ifndef PLATFORM_MOTE_H
#define PLATFORM_MOTE_H

//The Mote part of Platform.h, included by it. Mote (github.com/austinio7116/mote) runs the game
//as a native module on the Thumby Color: an RP2350 with a 128x128 RGB565 display, the size of
//the game's own screen, so a frame goes out 1:1 with nothing to scale or centre.
//
//The game draws everything into a 16 bpp screen buffer of its own, which game.c copies into
//Mote's framebuffer from its render_band callback: Mote only lets a game touch the framebuffer there.

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>
//stdlib.h comes in here, before the macros below, so its own malloc and free are declared first
#include <stdlib.h>

//The drawing calls the game makes are the ones LovyanGFX takes, so the game takes its LovyanGFX
//drawing paths
#define LOVYANGFX 1

//where drawing goes: always the 16 bpp buffer, 32 KB of Mote's static game RAM
#define SCREENBUFFER 16

//Mote paces the frames itself (game.c asks it for FRAMERATE frames a second), so the game does
//not hold frames back on its own as well
#define FPSLOCK 0

//image set to build with: 2 = images2 (8x8 tiles), which shows more of a level on the 128x128
//display, the same as the Thumby Color's own build
#define IMAGESET 2
//every skin is built in and can be picked in the options: the module's flash holds them easily
#define FORCESKIN -1
//every level pack is built in, the module's flash has room for all of them. See LEVELPACKS in Defines.h
#define LEVELPACKS LP_ALL

// ---------------------------------------------------------------------------
// The display. Gfx_ is what the game's GFX. and SCREEN. calls became in C
// ---------------------------------------------------------------------------

//RGB565 from 8 bit channels, a constant expression so it can start a constant
#define Gfx_color565(r, g, b) \
	((uint16_t)((((uint16_t)(r) & 0xF8) << 8) | (((uint16_t)(g) & 0xFC) << 3) | ((uint16_t)(b) >> 3)))

void Gfx_fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
void Gfx_drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color);
//a background the same as the text colour is not painted, as in LovyanGFX
void Gfx_setTextColor(uint16_t fg, uint16_t bg);
void Gfx_setTextSize(uint8_t size);
//draws character c of the GLCD font at x,y and returns how far the text moves on
size_t Gfx_drawChar(uint16_t c, int32_t x, int32_t y);
//a transaction around a group of drawing calls, nothing to do with a screen buffer
static inline void Gfx_startWrite(void) {}
static inline void Gfx_endWrite(void) {}

//the screen buffer's pixels, byte swapped RGB565, WINDOW_WIDTH x WINDOW_HEIGHT
void* Platform_ScreenPixels(void);
#define SCREENBUFFER_PIXELS() Platform_ScreenPixels()

// ---------------------------------------------------------------------------
// Flash data is ordinary memory on Mote (the module's code and const data execute in place)
// ---------------------------------------------------------------------------

#define PLATFORM_PROGMEM
#define PLATFORM_READ_BYTE(addr) (*(const uint8_t*)(addr))

//the images are little endian RGB565 like the RP2350, memcpy keeps a read from an odd address
//inside a byte array well defined
static inline uint16_t PlatformMote_ReadWord(const void* addr)
{
	uint16_t value;
	memcpy(&value, addr, sizeof(value));
	return value;
}
#define PLATFORM_READ_WORD(addr) PlatformMote_ReadWord(addr)
#define PLATFORM_READ_BYTES(dst, addr, len) memcpy((dst), (addr), (len))

// ---------------------------------------------------------------------------
// The heap. Mote has no libc heap (its arena only hands out memory, nothing is given back), so the
// game's malloc and free go to a small heap of PlatformMote.c's own, carved out of the arena when
// the game starts. Macros rather than functions named malloc: on the PC the game is a shared
// library inside the emulator, and a malloc of its own would take over the emulator's as well
// ---------------------------------------------------------------------------

void* Platform_Malloc(size_t size);
void* Platform_Calloc(size_t count, size_t size);
void* Platform_Realloc(void* p, size_t size);
void Platform_Free(void* p);
#define malloc(size) Platform_Malloc(size)
#define calloc(count, size) Platform_Calloc((count), (size))
#define realloc(p, size) Platform_Realloc((p), (size))
#define free(p) Platform_Free(p)

// ---------------------------------------------------------------------------
// What game.c calls, the glue between the Mote module and the game
// ---------------------------------------------------------------------------

struct MoteApi;
//hands over Mote's jump table, before anything else
void PlatformMote_Start(const struct MoteApi* api, uint32_t saveMagic);
//once a frame, before Game_Loop: reads the buttons
void PlatformMote_BeginFrame(void);
//once a frame, after Game_Loop: writes the save storage if the game changed it
void PlatformMote_EndFrame(void);
//copies rows y0 to y1 of the screen buffer into Mote's framebuffer, from render_band
void PlatformMote_Blit(uint16_t* fb, int y0, int y1);

#endif
