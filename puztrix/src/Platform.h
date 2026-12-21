#ifndef PLATFORM_H
#define PLATFORM_H

//Everything the game needs from the device goes through here: where drawing goes, the buttons,
//sound, saving and the clock. This port only runs on Mote (github.com/austinio7116/mote), the
//native game engine and console OS for the TinyCircuits Thumby Color, so there is one device and
//its settings are in PlatformMote.h. The functions are implemented in PlatformMote.c, and game.c
//is the Mote module that calls Game_Setup and Game_Loop.

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "defines.h"

// ===========================================================================
// Settings
// ===========================================================================

//bytes of save storage the game uses, every save and load goes through one block this size. The
//record is 32 bytes (see savestate.c), so 64 leaves room, as in the game's own Platform.h
#ifndef PLATFORM_STORAGE_SIZE
#define PLATFORM_STORAGE_SIZE 64
#endif

// ===========================================================================
// The device
// ===========================================================================

#include "PlatformDevice.h"

#ifndef SCREENBUFFER
#error "PlatformMote.h has to define SCREENBUFFER"
#endif

//Only the Game Boy Advance builds of these games had a use for these, on Mote they are nothing
#ifndef PLATFORM_FAST_CODE
#define PLATFORM_FAST_CODE
#endif
#ifndef PLATFORM_HOT_CODE
#define PLATFORM_HOT_CODE
#endif
#ifndef CHGAME_TIMING
#define CHGAME_TIMING 0
#endif

//data in flash is plain memory that can be read through a pointer of its own type
#ifndef PLATFORM_DIRECT_FLASH
#define PLATFORM_DIRECT_FLASH 1
#endif

//Reads one pixel of an image: images are byte arrays holding little endian RGB565
#ifndef PLATFORM_READ_PIXEL
#define PLATFORM_READ_PIXEL(addr) PLATFORM_READ_WORD(addr)
#endif

//The game draws into a screen buffer that is copied to Mote's framebuffer once a frame, so a half
//drawn frame is never shown and the band renderer some games carry has nothing to do
#ifndef PLATFORM_OFFSCREEN_DRAW
#define PLATFORM_OFFSCREEN_DRAW 1
#endif
//the buffer is kept from one frame to the next, so what did not change need not be drawn again
#ifndef PLATFORM_KEEPS_FRAME
#define PLATFORM_KEEPS_FRAME 1
#endif
#ifndef PLATFORM_SHARES_FONT
#define PLATFORM_SHARES_FONT 0
#endif

// ===========================================================================
// What the game supplies
// ===========================================================================

//Game_Setup runs once when Mote has loaded the game, Game_Loop then once every frame
void Game_Setup(void);
void Game_Loop(void);

// ===========================================================================
// Display
//
// The game was written against LovyanGFX: GFX.fillRect(...), SCREEN.color565(...). In C those
// calls are written Gfx_fillRect(...) and Gfx_color565(...). SCREEN and GFX are the same thing
// here, the screen buffer: there is no drawing straight to the display on Mote.
// ===========================================================================

#if SCREENBUFFER == 16
//writes one RGB565 pixel into the buffer, x and y have to be on screen already. The buffer keeps
//its pixels byte swapped the way a LovyanGFX sprite does, which is what the game's own drawing
//code writes; PlatformMote.c swaps them back when the frame goes to Mote's framebuffer
static inline void SetBufferPixel(void* dst, int16_t x, int16_t y, uint16_t color)
{
	((uint16_t*)dst)[y * WINDOW_WIDTH + x] = (uint16_t)((color >> 8) | (color << 8));
}
#endif

//starts the device and creates the screen buffer
void Platform_Init(const char* appName);

//Only means something to a 1 bpp buffer, which Mote has no use for. Does nothing
void Platform_SetBufferColors(uint16_t setColor, uint16_t clearColor);

//the frame is finished: it is copied to Mote's framebuffer by game.c's render_band
void Platform_PresentFrame(void);

// ===========================================================================
// Buttons
// ===========================================================================

#define BUTTON_LEFT   0x01
#define BUTTON_UP     0x02
#define BUTTON_DOWN   0x04
#define BUTTON_RIGHT  0x08
#define BUTTON_A      0x10
#define BUTTON_B      0x20
//the two side buttons, the Thumby Color's bumpers
#define BUTTON_L      0x40
#define BUTTON_R      0x80

//the BUTTON_ bits of every button held down right now
uint8_t Platform_GetButtons(void);

//Leaves the game for Mote's launcher
#define PLATFORM_HAS_EXIT 1
void Platform_Exit(void);

// ===========================================================================
// Time, sound and memory
// ===========================================================================

//microseconds since the device started, wraps around after about 71 minutes
uint32_t Platform_Micros(void);
//the same clock in milliseconds
uint32_t Platform_Millis(void);

//plays freq Hz for duration ms, a duration of 0 keeps it playing until the next tone
void Platform_PlayTone(uint16_t freq, uint16_t duration);
//silences the tone that is playing
void Platform_StopTone(void);

//free memory in bytes: what is left of the heap PlatformMote.c keeps in Mote's arena
uint32_t Platform_FreeHeap(void);

//Mote does not measure the stack, this is 0
uint32_t Platform_FreeStack(void);

//a value to seed srand with that differs from one start to the next
uint32_t Platform_RandomSeed(void);

//printf style message for whoever is debugging, it goes to Mote's log (mote logs, Studio console)
#ifdef __GNUC__
void Platform_Log(const char* format, ...) __attribute__((format(printf, 1, 2)));
#else
void Platform_Log(const char* format, ...);
#endif

#if PLATFORM_SHARES_FONT
//the font: 5 bytes a character, a byte a column, the lowest bit the top row
const uint8_t* Platform_Font(void);
#endif

// ===========================================================================
// Saved data
// ===========================================================================

//Reads or writes length bytes at offset in the save storage, offset + length has to stay
//within PLATFORM_STORAGE_SIZE. A write of bytes that are already stored costs nothing
void Platform_StorageRead(uint16_t offset, uint8_t* data, uint16_t length);
void Platform_StorageWrite(uint16_t offset, const uint8_t* data, uint16_t length);

//There is no card on Mote: the art is in the module's flash
#define PLATFORM_HAS_CARD 0

#endif
