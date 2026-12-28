#ifndef GFX_H
#define GFX_H

#include <stdint.h>
#include <stdbool.h>
#include "Platform.h"

// ===========================================================================
// Drawing
//
// Everything on screen goes through here. A frame is described, not drawn: between Gfx_BeginFrame
// and Gfx_EndFrame the game says what is where (rectangles, sprites, tiled patterns, a grid of
// cells and text) every frame, all of it, the way the original redraws its whole screen every frame.
// Gfx_EndFrame then works out which 8x8 tiles of the screen look different from the frame before
// and puts together only those, a row of tiles at a time in a 128x8 strip, which then goes to the
// display or into the screen buffer.
//
// That is what lets the same game run on every device: one without a screen buffer (the CHGame,
// the Gamebuino META, the GBA ...) has nothing to draw over and nothing to erase, a tile that
// changed is simply sent again whole, and one with a buffer only writes into it what changed. A
// game where little moves costs little, and nothing ever flickers, as a tile is never drawn in
// stages on the display.
//
// Whether a tile changed is told by a hash over everything that covers it, kept from one frame to
// the next: two numbers per tile, no copy of the screen.
// ===========================================================================

//An image: frames stacked on top of each other, every pixel an index into the sheet's own colours,
//0 being transparent: pixel p is palette[p - 1]. bits says how many bits a pixel takes: 4 (up to
//15 colours, two pixels a byte, the left one in the high half, a row being (w + 1) / 2 bytes) or 2
//(the black & white skin's pictures: black and white, four pixels a byte, the leftmost in the top
//two bits, a row being (w + 3) / 4 bytes). bw is the black & white skin's picture for this one, if
//it has one, which is drawn instead while that skin is in use. tools/make_sprites.py makes these out of the original's
//pictures, see Sprites.h. The pixels and colours are in flash, the description is not
typedef struct GfxSheet GfxSheet;
struct GfxSheet
{
	uint8_t w, h, frames, colors, bits;
	const uint16_t* palette;
	const uint8_t* pixels;
	const GfxSheet* bw;
};

//a grid of cells, each a colour picked by the cell's value from colors[], 0 is left empty
typedef struct GfxGrid GfxGrid;
struct GfxGrid
{
	int16_t x, y;
	uint8_t cols, rows, cellW, cellH;
	//1 = a cell leaves its last row and column empty, the gap between cells
	uint8_t gap;
	const uint8_t* cells;
	const uint16_t* colors;
};

//A map of tiles: cols by rows cells of cell x cell pixels, every cell an index into sheets and
//frames (the picture drawn there, which may have see-through pixels), 0 leaving the cell empty
typedef struct GfxTilemap GfxTilemap;
struct GfxTilemap
{
	int16_t x, y;
	uint8_t cols, rows, cell;
	const uint8_t* cells;
	const GfxSheet* const* sheets;
	const uint8_t* frames;
};

//sprite flags
#define GFX_FLIPX 0x01
//a sprite or text drawn twice as big
#define GFX_SCALE2 0x02

//The black & white skin: every sheet with a black & white picture is drawn with that, and every
//pixel of the screen goes out black or white, a colour in between as a pattern of the two (a 4x4
//ordered dither), the way the Playdate version draws. On a 1 bpp buffer it is the only skin
void Gfx_SetBlackWhite(bool on);

//starts a frame on a screen of the given colour
void Gfx_BeginFrame(uint16_t background);
//puts the frame together and sends what changed
void Gfx_EndFrame(void);
//the whole screen is sent again at the end of the next frame: after something else drew on it
void Gfx_Invalidate(void);

//Only what falls inside this rectangle is drawn by whatever is added after it, until the next
//Gfx_Clip or Gfx_NoClip
void Gfx_Clip(int16_t x, int16_t y, int16_t w, int16_t h);
void Gfx_NoClip(void);

void Gfx_Rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
//the border of a rectangle, one pixel wide
void Gfx_Frame(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
//frame of a sheet with its top left corner at x,y
void Gfx_Sprite(const GfxSheet* sheet, uint8_t frame, int16_t x, int16_t y, uint8_t flags);
//the rectangle filled with frame of a sheet over and over, starting ox,oy into it
void Gfx_Pattern(const GfxSheet* sheet, uint8_t frame, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t ox, uint8_t oy);
//the grid is not copied: it has to stay as it is until Gfx_EndFrame
void Gfx_Grid(const GfxGrid* grid);
//the same for the map's cells; only the cells that changed are drawn again
void Gfx_Tilemap(const GfxTilemap* map);

//one line of text, 6 pixels a character (12 with GFX_SCALE2), the text is copied
void Gfx_Text(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t flags);
//the same, centred on x
void Gfx_TextCentered(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t flags);
//the same with a one pixel outline in outline around every letter, readable over anything
void Gfx_TextOutlined(int16_t x, int16_t y, const char* text, uint16_t color, uint16_t outline, uint8_t flags);
int16_t Gfx_TextWidth(const char* text, uint8_t flags);
//text centred across the screen at y, the call the menus make most
void TextC(int16_t y, const char* text, uint16_t color);

#endif
