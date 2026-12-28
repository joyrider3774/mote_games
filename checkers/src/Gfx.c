#include <stdint.h>
#include <string.h>
#include "Platform.h"
#include "Commonvars.h"
#include "Gfx.h"
#include "Font.h"

// ===========================================================================
// The list of what makes up a frame
// ===========================================================================

//How much a frame can hold. The CHGame has 20 KB of RAM in all, so it gets the smallest list that
//the busiest frame (Brick Breaker's blocks falling with the ball and the score bar) fits in
#ifndef GFX_MAX_ITEMS
#if defined(PLATFORM_CHGAME)
#define GFX_MAX_ITEMS 150
#else
#define GFX_MAX_ITEMS 220
#endif
#endif
//characters of text a frame can hold, all of its text together
#ifndef GFX_TEXT_POOL
#define GFX_TEXT_POOL 640
#endif
#define GFX_MAX_GRIDS 2
//the widest picture a sheet can hold, every row of one is unpacked into a line this long
#define GFX_MAX_SHEET_W 32
#define GFX_MAX_CLIPS 4

#define TILE 8
#define TILES_X (WINDOW_WIDTH / TILE)
#define TILES_Y (WINDOW_HEIGHT / TILE)

#define ITEM_RECT 0
#define ITEM_SPRITE 1
#define ITEM_PATTERN 2
#define ITEM_GRID 3
#define ITEM_TEXT 4
#define ITEM_TILEMAP 5

typedef struct GfxItem GfxItem;
struct GfxItem
{
	//the rectangle it covers on the screen, not clipped
	int16_t x, y;
	uint8_t w, h;
	uint8_t type;
	//the GFX_ flags in the low half, the clip rectangle it is drawn through in the high half
	uint8_t flags;
	uint16_t color;
	//the sheet, the grid or the text
	const void* data;
	//the frame of a sheet, the length of a text, the start into a pattern
	uint16_t a, b;
};

typedef struct GfxClipRect GfxClipRect;
struct GfxClipRect
{
	int16_t x0, y0, x1, y1;
};

static GfxItem items[GFX_MAX_ITEMS];
static uint8_t itemCount;
static char textPool[GFX_TEXT_POOL];
static uint16_t textUsed;
static GfxGrid grids[GFX_MAX_GRIDS];
static uint8_t gridCount;
static GfxTilemap tilemap;
static bool tilemapUsed;
static GfxClipRect clips[GFX_MAX_CLIPS];
static uint8_t clipCount;
static uint8_t currentClip;
static uint16_t backColor;

//what every tile looked like the frame before, as a hash, and what it looks like in this one
static uint32_t tileHash[TILES_X * TILES_Y];
static uint32_t newHash[TILES_X * TILES_Y];
static bool redrawAll = true;
static bool blackWhite = false;
static uint8_t lastDebugMode = 0;

//one row of tiles is put together here before it goes to the screen, plain RGB565
static uint16_t strip[WINDOW_WIDTH * TILE];

static GfxItem* NewItem(uint8_t type, int16_t x, int16_t y, int16_t w, int16_t h)
{
	if ((itemCount >= GFX_MAX_ITEMS) || (w <= 0) || (h <= 0))
		return NULL;
	//off the screen (or out of the clip) altogether, nothing to remember
	const GfxClipRect* c = &clips[currentClip];
	if ((x >= c->x1) || (y >= c->y1) || (x + w <= c->x0) || (y + h <= c->y0))
		return NULL;
	GfxItem* it = &items[itemCount++];
	it->x = x;
	it->y = y;
	it->w = (uint8_t)((w > 255) ? 255 : w);
	it->h = (uint8_t)((h > 255) ? 255 : h);
	it->type = type;
	it->flags = (uint8_t)(currentClip << 4);
	it->color = 0;
	it->data = NULL;
	it->a = 0;
	it->b = 0;
	return it;
}

void Gfx_BeginFrame(uint16_t background)
{
	itemCount = 0;
	textUsed = 0;
	gridCount = 0;
	tilemapUsed = false;
	backColor = background;
	clips[0].x0 = 0;
	clips[0].y0 = 0;
	clips[0].x1 = WINDOW_WIDTH;
	clips[0].y1 = WINDOW_HEIGHT;
	clipCount = 1;
	currentClip = 0;
}

void Gfx_Invalidate(void)
{
	redrawAll = true;
}

void Gfx_SetBlackWhite(bool on)
{
	if (blackWhite != on)
		redrawAll = true;
	blackWhite = on;
}

//the sheet that is drawn for this one in the skin in use
static const GfxSheet* SkinSheet(const GfxSheet* sheet)
{
#if BLACKWHITE_SKIN
	return (blackWhite && sheet->bw) ? sheet->bw : sheet;
#else
	return sheet;
#endif
}

void Gfx_Clip(int16_t x, int16_t y, int16_t w, int16_t h)
{
	if (clipCount >= GFX_MAX_CLIPS)
		return;
	GfxClipRect* c = &clips[clipCount];
	c->x0 = (x < 0) ? 0 : x;
	c->y0 = (y < 0) ? 0 : y;
	c->x1 = (x + w > WINDOW_WIDTH) ? WINDOW_WIDTH : (int16_t)(x + w);
	c->y1 = (y + h > WINDOW_HEIGHT) ? WINDOW_HEIGHT : (int16_t)(y + h);
	currentClip = clipCount++;
}

void Gfx_NoClip(void)
{
	currentClip = 0;
}

void Gfx_Rect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
	GfxItem* it = NewItem(ITEM_RECT, x, y, w, h);
	if (it)
		it->color = color;
}

void Gfx_Frame(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
	Gfx_Rect(x, y, w, 1, color);
	Gfx_Rect(x, (int16_t)(y + h - 1), w, 1, color);
	Gfx_Rect(x, (int16_t)(y + 1), 1, (int16_t)(h - 2), color);
	Gfx_Rect((int16_t)(x + w - 1), (int16_t)(y + 1), 1, (int16_t)(h - 2), color);
}

void Gfx_Sprite(const GfxSheet* sheet, uint8_t frame, int16_t x, int16_t y, uint8_t flags)
{
	if (!sheet || (frame >= sheet->frames))
		return;
	sheet = SkinSheet(sheet);
	const uint8_t scale = (flags & GFX_SCALE2) ? 2 : 1;
	GfxItem* it = NewItem(ITEM_SPRITE, x, y, (int16_t)(sheet->w * scale), (int16_t)(sheet->h * scale));
	if (!it)
		return;
	it->data = sheet;
	it->a = frame;
	it->flags |= (uint8_t)(flags & 0x0F);
}

void Gfx_Pattern(const GfxSheet* sheet, uint8_t frame, int16_t x, int16_t y, int16_t w, int16_t h, uint8_t ox, uint8_t oy)
{
	if (!sheet || (frame >= sheet->frames))
		return;
	sheet = SkinSheet(sheet);
	GfxItem* it = NewItem(ITEM_PATTERN, x, y, w, h);
	if (!it)
		return;
	it->data = sheet;
	it->a = frame;
	it->b = (uint16_t)(ox | (oy << 8));

}

void Gfx_Grid(const GfxGrid* grid)
{
	if (!grid || (gridCount >= GFX_MAX_GRIDS))
		return;
	GfxItem* it = NewItem(ITEM_GRID, grid->x, grid->y, grid->cols * grid->cellW, grid->rows * grid->cellH);
	if (!it)
		return;
	grids[gridCount] = *grid;
	it->data = &grids[gridCount];
	gridCount++;
}

void Gfx_Tilemap(const GfxTilemap* map)
{
	if (!map || tilemapUsed)
		return;
	GfxItem* it = NewItem(ITEM_TILEMAP, map->x, map->y, map->cols * map->cell, map->rows * map->cell);
	if (!it)
		return;
	tilemap = *map;
	tilemapUsed = true;
	it->data = &tilemap;
}

int16_t Gfx_TextWidth(const char* text, uint8_t flags)
{
	int16_t len = (int16_t)strlen(text);
	if (len == 0)
		return 0;
	int16_t w = (int16_t)(len * FONT_CELL_W - 1);
	return (flags & GFX_SCALE2) ? (int16_t)(w * 2) : w;
}

void Gfx_Text(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t flags)
{
	if (!text)
		return;
	uint16_t len = (uint16_t)strlen(text);
	if ((len == 0) || (textUsed + len > GFX_TEXT_POOL))
		return;
	const uint8_t scale = (flags & GFX_SCALE2) ? 2 : 1;
	GfxItem* it = NewItem(ITEM_TEXT, x, y, (int16_t)(len * FONT_CELL_W * scale), (int16_t)(FONT_CELL_H * scale));
	if (!it)
		return;
	memcpy(&textPool[textUsed], text, len);
	it->data = &textPool[textUsed];
	it->a = len;
	it->color = color;
	it->flags |= (uint8_t)(flags & 0x0F);
	textUsed = (uint16_t)(textUsed + len);
}

void Gfx_TextCentered(int16_t x, int16_t y, const char* text, uint16_t color, uint8_t flags)
{
	//the width is never negative, so the halving is a shift and not a signed division
	Gfx_Text((int16_t)(x - (Gfx_TextWidth(text, flags) >> 1)), y, text, color, flags);
}

void TextC(int16_t y, const char* text, uint16_t color)
{
	Gfx_TextCentered(HALFWINDOWWIDTH, y, text, color, 0);
}

void Gfx_TextOutlined(int16_t x, int16_t y, const char* text, uint16_t color, uint16_t outline, uint8_t flags)
{
	const uint8_t d = (flags & GFX_SCALE2) ? 2 : 1;
	Gfx_Text((int16_t)(x - d), y, text, outline, flags);
	Gfx_Text((int16_t)(x + d), y, text, outline, flags);
	Gfx_Text(x, (int16_t)(y - d), text, outline, flags);
	Gfx_Text(x, (int16_t)(y + d), text, outline, flags);
	Gfx_Text(x, y, text, color, flags);
}

// ===========================================================================
// Which tiles changed
// ===========================================================================

static inline uint32_t Mix(uint32_t h, uint32_t v)
{
	h ^= v;
	h *= 16777619u;
	return h ^ (h >> 13);
}

//everything about an item that changes how it looks, except what a grid holds per cell
static uint32_t ItemHash(const GfxItem* it)
{
	uint32_t h = 2166136261u;
	h = Mix(h, (uint32_t)(uint16_t)it->x | ((uint32_t)(uint16_t)it->y << 16));
	h = Mix(h, (uint32_t)it->w | ((uint32_t)it->h << 8) | ((uint32_t)it->type << 16) | ((uint32_t)it->flags << 24));
	h = Mix(h, (uint32_t)it->color | ((uint32_t)it->a << 16));
	h = Mix(h, (uint32_t)it->b ^ (uint32_t)(uintptr_t)it->data);
	if (it->type == ITEM_TEXT)
	{
		const char* s = (const char*)it->data;
		for (uint16_t i = 0; i < it->a; i++)
			h = Mix(h, (uint8_t)s[i]);
	}
	return h;
}

//the tiles an item covers, through its clip rectangle, as tile columns and rows tx0..tx1, ty0..ty1
//(inclusive). False when none
static bool ItemTiles(const GfxItem* it, int16_t* tx0, int16_t* ty0, int16_t* tx1, int16_t* ty1)
{
	const GfxClipRect* c = &clips[it->flags >> 4];
	int16_t x0 = (it->x > c->x0) ? it->x : c->x0;
	int16_t y0 = (it->y > c->y0) ? it->y : c->y0;
	int16_t x1 = (it->x + it->w < c->x1) ? (int16_t)(it->x + it->w) : c->x1;
	int16_t y1 = (it->y + it->h < c->y1) ? (int16_t)(it->y + it->h) : c->y1;
	if ((x0 >= x1) || (y0 >= y1))
		return false;
	//all of them on the screen by now, so the shifts never see a negative number
	*tx0 = (int16_t)(x0 >> 3);
	*ty0 = (int16_t)(y0 >> 3);
	*tx1 = (int16_t)((x1 - 1) >> 3);
	*ty1 = (int16_t)((y1 - 1) >> 3);
	return true;
}

static void HashFrame(void)
{
	const uint32_t start = Mix(2166136261u, backColor);
	for (uint16_t i = 0; i < TILES_X * TILES_Y; i++)
		newHash[i] = start;
	for (uint8_t i = 0; i < itemCount; i++)
	{
		const GfxItem* it = &items[i];
		int16_t tx0, ty0, tx1, ty1;
		if (!ItemTiles(it, &tx0, &ty0, &tx1, &ty1))
			continue;
		const uint32_t h = ItemHash(it);
		if (it->type == ITEM_TILEMAP)
		{
			//what the cells over each tile hold, so a tile changes only when they do
			const GfxTilemap* m = (const GfxTilemap*)it->data;
			for (int16_t ty = ty0; ty <= ty1; ty++)
				for (int16_t tx = tx0; tx <= tx1; tx++)
				{
					uint16_t px0 = (uint16_t)((tx << 3) - m->x), py0 = (uint16_t)((ty << 3) - m->y);
					if ((int16_t)((tx << 3) - m->x) < 0) px0 = 0;
					if ((int16_t)((ty << 3) - m->y) < 0) py0 = 0;
					uint16_t cx0 = (uint16_t)((uint32_t)px0 / m->cell), cy0 = (uint16_t)((uint32_t)py0 / m->cell);
					uint16_t cx1 = (uint16_t)((uint32_t)((tx << 3) + 7 - m->x) / m->cell);
					uint16_t cy1 = (uint16_t)((uint32_t)((ty << 3) + 7 - m->y) / m->cell);
					if (cx1 >= m->cols) cx1 = (uint16_t)(m->cols - 1);
					if (cy1 >= m->rows) cy1 = (uint16_t)(m->rows - 1);
					uint32_t th = Mix(newHash[ty * TILES_X + tx], h);
					for (uint16_t cy = cy0; cy <= cy1; cy++)
						for (uint16_t cx = cx0; cx <= cx1; cx++)
							th = Mix(th, m->cells[cy * m->cols + cx]);
					newHash[ty * TILES_X + tx] = th;
				}
			continue;
		}
		if (it->type != ITEM_GRID)
		{
			for (int16_t ty = ty0; ty <= ty1; ty++)
				for (int16_t tx = tx0; tx <= tx1; tx++)
					newHash[ty * TILES_X + tx] = Mix(newHash[ty * TILES_X + tx], h);
			continue;
		}
		//a grid adds what the cells over each tile hold, so a tile changes only when they do
		const GfxGrid* g = (const GfxGrid*)it->data;
		for (int16_t ty = ty0; ty <= ty1; ty++)
		{
			//rows of cells over this row of tiles, the tile being inside the grid and on the screen
			uint16_t py0 = (uint16_t)((ty << 3) - g->y);
			uint16_t py1 = (uint16_t)((ty << 3) + 7 - g->y);
			if ((int16_t)((ty << 3) - g->y) < 0)
				py0 = 0;
			uint16_t cy0 = (uint16_t)((uint32_t)py0 / g->cellH);
			uint16_t cy1 = (uint16_t)((uint32_t)py1 / g->cellH);
			if (cy1 >= g->rows)
				cy1 = (uint16_t)(g->rows - 1);
			for (int16_t tx = tx0; tx <= tx1; tx++)
			{
				uint16_t px0 = (uint16_t)((tx << 3) - g->x);
				uint16_t px1 = (uint16_t)((tx << 3) + 7 - g->x);
				if ((int16_t)((tx << 3) - g->x) < 0)
					px0 = 0;
				uint16_t cx0 = (uint16_t)((uint32_t)px0 / g->cellW);
				uint16_t cx1 = (uint16_t)((uint32_t)px1 / g->cellW);
				if (cx1 >= g->cols)
					cx1 = (uint16_t)(g->cols - 1);
				uint32_t th = Mix(newHash[ty * TILES_X + tx], h);
				for (uint16_t cy = cy0; cy <= cy1; cy++)
					for (uint16_t cx = cx0; cx <= cx1; cx++)
						th = Mix(th, g->cells[cy * g->cols + cx]);
				newHash[ty * TILES_X + tx] = th;
			}
		}
	}
}

// ===========================================================================
// Putting a row of tiles together
// ===========================================================================

//Every item is drawn into the strip through the part of it inside its clip rectangle, the row of
//tiles (y0 .. y0 + 7) and the columns that changed (sx0 .. sx1 - 1). x0..x1, y0..y1 below are that
//part, in screen pixels, the strip holding screen rows y0 .. y0 + 7

//gcc turns a loop that copies into a call to memcpy, which on the GBA runs from the cartridge: kept
//a loop, in the fast memory with the rest of the drawing
#if defined(__GNUC__) && !defined(__clang__)
#define GFX_KEEP_LOOP __attribute__((optimize("no-tree-loop-distribute-patterns")))
#else
#define GFX_KEEP_LOOP
#endif

//Copies n pixels from s to d, front to back, so d may overlap s as long as it lies before it: what
//the patterns' blocks and the rows of a window moved up need. Two pixels at a time when both are
//on a four byte boundary
PLATFORM_FAST_CODE GFX_KEEP_LOOP static void CopyPixels(uint16_t* d, const uint16_t* s, int16_t n)
{
	if ((((uintptr_t)d | (uintptr_t)s) & 2) == 0)
	{
		uint32_t* d32 = (uint32_t*)(void*)d;
		const uint32_t* s32 = (const uint32_t*)(const void*)s;
		for (; n >= 2; n = (int16_t)(n - 2))
			*d32++ = *s32++;
		d = (uint16_t*)(void*)d32;
		s = (const uint16_t*)(const void*)s32;
	}
	while (n-- > 0)
		*d++ = *s++;
}

PLATFORM_FAST_CODE PLATFORM_HOT_CODE static void DrawItem(const GfxItem* it, int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t rowY)
{
	switch (it->type)
	{
		case ITEM_RECT:
		{
			for (int16_t y = y0; y < y1; y++)
			{
				uint16_t* d = &strip[(y - rowY) * WINDOW_WIDTH];
				for (int16_t x = x0; x < x1; x++)
					d[x] = it->color;
			}
			break;
		}
		case ITEM_SPRITE:
		case ITEM_PATTERN:
		{
			const GfxSheet* s = (const GfxSheet*)it->data;
			const uint8_t twoBits = (s->bits == 2);
			const uint8_t rowBytes = (uint8_t)(twoBits ? ((s->w + 3) >> 2) : ((s->w + 1) >> 1));
			const uint8_t* frameData = s->pixels + (uint32_t)it->a * s->h * rowBytes;
			uint16_t pal[16];
			for (uint8_t i = 0; i < s->colors; i++)
				pal[i + 1] = PLATFORM_READ_WORD(&s->palette[i]);
			const bool flip = (it->type == ITEM_SPRITE) && (it->flags & GFX_FLIPX);
			const uint8_t shift = ((it->type == ITEM_SPRITE) && (it->flags & GFX_SCALE2)) ? 1 : 0;
			const uint8_t ox = (uint8_t)(it->b & 0xFF);
			const uint8_t oy = (uint8_t)(it->b >> 8);
			for (int16_t y = y0; y < y1; y++)
			{
				uint16_t* d = &strip[(y - rowY) * WINDOW_WIDTH];
				//x and y are inside the item, so these are never negative
				uint16_t v = (uint16_t)((uint16_t)(y - it->y) >> shift);
				if (it->type == ITEM_PATTERN)
					v = (uint16_t)((uint32_t)(v + oy) % s->h);
				const uint8_t* src = frameData + v * rowBytes;
				//The picture's row is unpacked once into finished colours and a mask of the pixels
				//that show, then laid down from there: the unpacking is the row's width (16 at
				//most), the laying down the part on the screen, a pattern's often the whole width
				uint16_t line[GFX_MAX_SHEET_W];
				uint32_t mask = 0;
				for (uint8_t u = 0; u < s->w; u++)
				{
					uint8_t p;
#if BLACKWHITE_SKIN
					if (twoBits)
						p = (uint8_t)((PLATFORM_READ_BYTE(&src[u >> 2]) >> (6 - ((u & 3) << 1))) & 3);
					else
#endif
					{
						const uint8_t b = PLATFORM_READ_BYTE(&src[u >> 1]);
						p = (u & 1) ? (uint8_t)(b & 0x0F) : (uint8_t)(b >> 4);
					}
					line[u] = pal[p];
					if (p)
						mask |= (1ul << u);
				}
				//x is inside the item, so this is never negative
				uint16_t ux = (uint16_t)(x0 - it->x);
				if (it->type == ITEM_PATTERN)
				{
					//over and over from ox into it
					uint16_t u = (uint16_t)((uint32_t)(ux + ox) % s->w);
					const bool solid = (mask == ((s->w >= 32) ? 0xFFFFFFFFul : ((1ul << s->w) - 1)));
					if (solid && (x1 - x0 > s->w))
					{
						//One that shows every pixel is the same w pixels over and over: the first w
						//are laid down one by one, the rest copied from what is already there in
						//blocks that double, which a device copies far quicker than pixel by pixel
						for (int16_t x = x0; x < x0 + s->w; x++)
						{
							d[x] = line[u];
							if (++u == s->w)
								u = 0;
						}
						int16_t done = s->w;
						const int16_t total = (int16_t)(x1 - x0);
						while (done < total)
						{
							const int16_t n = (done < total - done) ? done : (int16_t)(total - done);
							CopyPixels(&d[x0 + done], &d[x0], n);
							done = (int16_t)(done + n);
						}
					}
					else
						for (int16_t x = x0; x < x1; x++)
						{
							if (mask & (1ul << u))
								d[x] = line[u];
							if (++u == s->w)
								u = 0;
						}
				}
				else
				{
					//a mirrored sprite goes backwards through the row, one twice as big takes every
					//pixel twice
					for (int16_t x = x0; x < x1; x++, ux++)
					{
						uint16_t u = (uint16_t)(ux >> shift);
						if (flip)
							u = (uint16_t)(s->w - 1 - u);
						if (mask & (1ul << u))
							d[x] = line[u];
					}
				}
			}
			break;
		}
		case ITEM_GRID:
		{
			const GfxGrid* g = (const GfxGrid*)it->data;
			for (int16_t y = y0; y < y1; y++)
			{
				uint16_t* d = &strip[(y - rowY) * WINDOW_WIDTH];
				const uint16_t py = (uint16_t)(y - g->y);
				const uint16_t cy = (uint16_t)((uint32_t)py / g->cellH);
				const uint16_t iy = (uint16_t)(py - cy * g->cellH);
				if (g->gap && (iy == g->cellH - 1))
					continue;
				const uint8_t* row = &g->cells[cy * g->cols];
				for (int16_t x = x0; x < x1; x++)
				{
					const uint16_t px = (uint16_t)(x - g->x);
					const uint16_t cx = (uint16_t)((uint32_t)px / g->cellW);
					if (g->gap && (px - cx * g->cellW == g->cellW - 1))
						continue;
					const uint8_t cell = row[cx];
					if (cell)
						d[x] = g->colors[cell];
				}
			}
			break;
		}
		case ITEM_TILEMAP:
		{
			const GfxTilemap* m = (const GfxTilemap*)it->data;
			for (int16_t y = y0; y < y1; y++)
			{
				uint16_t* d = &strip[(y - rowY) * WINDOW_WIDTH];
				const uint16_t py = (uint16_t)(y - m->y);
				const uint16_t cy = (uint16_t)((uint32_t)py / m->cell);
				const uint16_t v = (uint16_t)(py - cy * m->cell);
				int16_t x = x0;
				while (x < x1)
				{
					const uint16_t px = (uint16_t)(x - m->x);
					const uint16_t cx = (uint16_t)((uint32_t)px / m->cell);
					const int16_t cellEnd = (int16_t)(m->x + (cx + 1) * m->cell);
					const int16_t xe = (cellEnd < x1) ? cellEnd : x1;
					const uint8_t c = m->cells[cy * m->cols + cx];
					if (c && m->sheets[c])
					{
						const GfxSheet* s = SkinSheet(m->sheets[c]);
						const uint8_t twoBits = (s->bits == 2);
						const uint8_t rowBytes = (uint8_t)(twoBits ? ((s->w + 3) >> 2) : ((s->w + 1) >> 1));
						const uint8_t* src = s->pixels + ((uint32_t)m->frames[c] * s->h + v) * rowBytes;
						for (int16_t xx = x; xx < xe; xx++)
						{
							const uint16_t u = (uint16_t)(xx - (m->x + cx * m->cell));
							uint8_t p;
#if BLACKWHITE_SKIN
							if (twoBits)
								p = (uint8_t)((PLATFORM_READ_BYTE(&src[u >> 2]) >> (6 - ((u & 3) << 1))) & 3);
							else
#endif
							{
								const uint8_t b = PLATFORM_READ_BYTE(&src[u >> 1]);
								p = (u & 1) ? (uint8_t)(b & 0x0F) : (uint8_t)(b >> 4);
							}
							if (p)
								d[xx] = PLATFORM_READ_WORD(&s->palette[p - 1]);
						}
					}
					x = xe;
				}
			}
			break;
		}
		case ITEM_TEXT:
		{
			const char* s = (const char*)it->data;
			const uint8_t shift = (it->flags & GFX_SCALE2) ? 1 : 0;
			const int16_t cellW = (int16_t)(FONT_CELL_W << shift);
			//the characters the part being drawn covers, never negative: x0 is inside the item
			const uint16_t chFirst = (uint16_t)((uint16_t)(x0 - it->x) / (unsigned)cellW);
			const uint16_t chLast = (uint16_t)((uint16_t)(x1 - 1 - it->x) / (unsigned)cellW);
			for (int16_t y = y0; y < y1; y++)
			{
				uint16_t* d = &strip[(y - rowY) * WINDOW_WIDTH];
				const uint8_t gy = (uint8_t)((uint16_t)(y - it->y) >> shift);
				if (gy >= FONT_CELL_H)
					continue;
				const uint8_t bit = (uint8_t)(1u << gy);
				//a character at a time and a column of it at a time: each column's byte is read
				//once for the row, rather than worked out again for every pixel
				for (uint16_t ch = chFirst; ch <= chLast; ch++)
				{
					uint8_t c = (uint8_t)s[ch];
					if ((c < FONT_FIRST) || (c > FONT_LAST))
						c = '?';
					const uint8_t* glyph = &fontData[(c - FONT_FIRST) * 5];
					int16_t px = (int16_t)(it->x + ch * cellW);
					for (uint8_t col = 0; col < 5; col++, px = (int16_t)(px + (1 << shift)))
					{
						if (!(PLATFORM_READ_BYTE(&glyph[col]) & bit))
							continue;
						for (int16_t k = 0; k < (1 << shift); k++)
							if ((px + k >= x0) && (px + k < x1))
								d[px + k] = it->color;
					}
				}
			}
			break;
		}
		default:
			break;
	}
}

#if BLACKWHITE_SKIN
//The black & white skin: every pixel of the run black or white, by its brightness against the 4x4
//Bayer pattern, so black and white stay as they are and a colour in between becomes a pattern of
//the two that stands still on the screen
static void BlackWhiteRun(int16_t x0, int16_t w, int16_t rowY)
{
	static const uint8_t bayer[4][4] = {
		{ 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 }
	};
	for (int16_t l = 0; l < TILE; l++)
	{
		uint16_t* p = &strip[l * WINDOW_WIDTH];
		const uint8_t* row = bayer[(rowY + l) & 3];
		for (int16_t x = x0; x < x0 + w; x++)
		{
			const uint16_t c = p[x];
			//brightness 0 to 255 from the 5, 6 and 5 bits
			const uint16_t lum = (uint16_t)((((c >> 11) & 0x1F) * 8u * 77u + ((c >> 5) & 0x3F) * 4u * 150u + (c & 0x1F) * 8u * 29u) >> 8);
			p[x] = (lum > (uint16_t)(row[x & 3] * 16u + 8u)) ? 0xFFFF : 0x0000;
		}
	}
}
#endif

//sends screen columns x0 .. x0 + w - 1 of the strip to screen rows rowY .. rowY + 7
static void SendRun(int16_t x0, int16_t w, int16_t rowY)
{
#if BLACKWHITE_SKIN
	if (blackWhite)
		BlackWhiteRun(x0, w, rowY);
#endif
#if SCREENBUFFER == 0
	for (int16_t l = 0; l < TILE; l++)
	{
		Gfx_setAddrWindow(x0, rowY + l, w, 1);
		//true: the values are plain RGB565, the display class puts them in its own order
		Gfx_writePixels(&strip[l * WINDOW_WIDTH + x0], w, true);
	}
#else
	void* dst = SCREENBUFFER_PIXELS();
	if (!dst)
		return;
	for (int16_t l = 0; l < TILE; l++)
	{
		const uint16_t* src = &strip[l * WINDOW_WIDTH];
		for (int16_t x = x0; x < x0 + w; x++)
			SetBufferPixel(dst, x, (int16_t)(rowY + l), src[x]);
	}
#endif
}

#if SCREENBUFFER == 0
//Sends screen columns x0 .. x0 + w - 1 of the strip as one window of w by 8. The window's pixels
//have to follow each other, so the eight rows of the run are first moved up together at the start
//of the strip. A row only ever moves to a lower place, never past one still to be moved
static void SendSpan(int16_t x0, int16_t w, int16_t rowY)
{
#if BLACKWHITE_SKIN
	if (blackWhite)
		BlackWhiteRun(x0, w, rowY);
#endif
	if (w != WINDOW_WIDTH)
		for (int16_t l = 0; l < TILE; l++)
			CopyPixels(&strip[l * w], &strip[l * WINDOW_WIDTH + x0], w);
	Gfx_setAddrWindow(x0, rowY, w, TILE);
	//true: the values are plain RGB565, the display class puts them in its own order
	Gfx_writePixels(strip, (int32_t)w * TILE, true);
}
#endif

PLATFORM_FAST_CODE PLATFORM_HOT_CODE void Gfx_EndFrame(void)
{
	//The debug header is drawn over the screen after this, behind its back. When it goes away
	//nothing here knows what it covered, so everything is sent again
	if (lastDebugMode && !debugMode)
		redrawAll = true;
	lastDebugMode = debugMode;

	HashFrame();
#if SCREENBUFFER == 0
	Gfx_startWrite();
#endif
	for (int16_t ty = 0; ty < TILES_Y; ty++)
	{
		//the columns of tiles in this row that look different from the frame before
		uint16_t dirty = 0;
		for (int16_t tx = 0; tx < TILES_X; tx++)
			if (redrawAll || (newHash[ty * TILES_X + tx] != tileHash[ty * TILES_X + tx]))
				dirty |= (uint16_t)(1u << tx);
		if (!dirty)
			continue;
		int16_t first = 0, last = TILES_X - 1;
		while (!(dirty & (1u << first)))
			first++;
		while (!(dirty & (1u << last)))
			last--;
		const int16_t rowY = (int16_t)(ty * TILE);
		const int16_t sx0 = (int16_t)(first * TILE);
		const int16_t sx1 = (int16_t)((last + 1) * TILE);
		for (int16_t l = 0; l < TILE; l++)
			for (int16_t x = sx0; x < sx1; x++)
				strip[l * WINDOW_WIDTH + x] = backColor;
		for (uint8_t i = 0; i < itemCount; i++)
		{
			const GfxItem* it = &items[i];
			//most items are in another band altogether, which is quicker to see from their own
			//top and bottom than after clipping them
			if ((it->y >= rowY + TILE) || (it->y + it->h <= rowY))
				continue;
			const GfxClipRect* c = &clips[it->flags >> 4];
			int16_t x0 = it->x, y0 = it->y;
			int16_t x1 = (int16_t)(it->x + it->w), y1 = (int16_t)(it->y + it->h);
			if (x0 < c->x0) x0 = c->x0;
			if (y0 < c->y0) y0 = c->y0;
			if (x1 > c->x1) x1 = c->x1;
			if (y1 > c->y1) y1 = c->y1;
			if (x0 < sx0) x0 = sx0;
			if (x1 > sx1) x1 = sx1;
			if (y0 < rowY) y0 = rowY;
			if (y1 > rowY + TILE) y1 = (int16_t)(rowY + TILE);
			if ((x0 < x1) && (y0 < y1))
				DrawItem(it, x0, y0, x1, y1, rowY);
		}
#if SCREENBUFFER == 0
		//Without a buffer every window that is sent costs display commands of its own, on the SPI
		//panels a handful of bytes and the chip select each time. So the row goes out as one
		//window from the first changed tile to the last when the tiles in between that did not
		//change are few: they were put together in the strip all the same and come out as they
		//are. 3 of them a stretch saved is about where sending them costs what the window would
		{
			uint8_t runs = 0, changed = 0;
			for (int16_t t = first; t <= last; t++)
				if (dirty & (1u << t))
				{
					changed++;
					if ((t == first) || !(dirty & (1u << (t - 1))))
						runs++;
				}
			if ((last - first + 1) - changed <= 3 * (runs - 1))
			{
				SendSpan(sx0, (int16_t)(sx1 - sx0), rowY);
				continue;
			}
		}
#endif
		//every stretch of changed tiles goes out as one
		int16_t tx = first;
		while (tx <= last)
		{
			if (!(dirty & (1u << tx)))
			{
				tx++;
				continue;
			}
			int16_t runStart = tx;
			while ((tx <= last) && (dirty & (1u << tx)))
				tx++;
			SendRun((int16_t)(runStart * TILE), (int16_t)((tx - runStart) * TILE), rowY);
		}
	}
#if SCREENBUFFER == 0
	Gfx_endWrite();
#endif
	memcpy(tileHash, newHash, sizeof(tileHash));
	redrawAll = false;
}
