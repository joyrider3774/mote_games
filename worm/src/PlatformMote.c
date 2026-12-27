//Platform.h for Mote (github.com/austinio7116/mote) on the TinyCircuits Thumby Color:
//  display  the game's 128x128 screen buffer is copied into Mote's 128x128 framebuffer every frame
//  buttons  d-pad, A, B, left bumper = L, right bumper = R. MENU is left to Mote: held for three
//           seconds it opens the engine menu (volume, brightness, return to lobby)
//  sound    a square wave, generated in a stream Mote mixes in at 22050 Hz
//  saves    a record in a table in one save slot, shared with the other games of this series
//           (on ThumbyOne a file in /mote/saves/<game>/, on the standalone Mote OS a flash sector)

#include "Platform.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "mote_api.h"
#include "PlatformGamebuinoFont.h"

static const MoteApi* api = NULL;

// ===========================================================================
// Display
// ===========================================================================

//the whole frame is drawn in here, byte swapped RGB565 as a LovyanGFX sprite keeps it
static uint16_t screenBuffer[WINDOW_WIDTH * WINDOW_HEIGHT];
static uint16_t textColor = 0xFFFF;
static uint16_t textBackground = 0x0000;
static uint8_t textSize = 1;

void* Platform_ScreenPixels(void)
{
	return screenBuffer;
}

//clips x, y, w, h to the game's screen, false when nothing of it is left
static bool ClipRect(int32_t* x, int32_t* y, int32_t* w, int32_t* h)
{
	if (*x < 0) { *w += *x; *x = 0; }
	if (*y < 0) { *h += *y; *y = 0; }
	if (*x + *w > WINDOW_WIDTH) *w = WINDOW_WIDTH - *x;
	if (*y + *h > WINDOW_HEIGHT) *h = WINDOW_HEIGHT - *y;
	return (*w > 0) && (*h > 0);
}

void Gfx_fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color)
{
	if (!ClipRect(&x, &y, &w, &h))
		return;
	const uint16_t value = (uint16_t)((color >> 8) | (color << 8));
	for (int32_t row = y; row < y + h; row++)
	{
		uint16_t* d = &screenBuffer[row * WINDOW_WIDTH + x];
		for (int32_t column = 0; column < w; column++)
			d[column] = value;
	}
}

void Gfx_drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t color)
{
	if ((w <= 0) || (h <= 0))
		return;
	Gfx_fillRect(x, y, w, 1, color);
	Gfx_fillRect(x, y + h - 1, w, 1, color);
	if (h > 2)
	{
		Gfx_fillRect(x, y + 1, 1, h - 2, color);
		Gfx_fillRect(x + w - 1, y + 1, 1, h - 2, color);
	}
}

void Gfx_setTextColor(uint16_t fg, uint16_t bg)
{
	textColor = fg;
	textBackground = bg;
}

void Gfx_setTextSize(uint8_t size)
{
	textSize = size ? size : 1;
}

//Draws the character the way LovyanGFX draws its default font: a 6x8 cell times the text size,
//the 5 columns of the glyph and a column of background, the background only when it differs from
//the text colour. Every column goes out as runs of one colour
size_t Gfx_drawChar(uint16_t c, int32_t x, int32_t y)
{
	const int32_t size = textSize;
	//the 'classic' character set LovyanGFX uses unless told otherwise
	if (c >= 176)
		c++;
	if (c > 255)
		return 6 * size;
	const bool fillBackground = (textBackground != textColor);
	const uint8_t* glyph = &platformFont[c * 5];
	for (int32_t column = 0; column < 5; column++)
	{
		const uint8_t bits = glyph[column];
		int32_t row = 0;
		while (row < 8)
		{
			const bool set = ((bits >> row) & 1) != 0;
			int32_t end = row + 1;
			while ((end < 8) && ((((bits >> end) & 1) != 0) == set))
				end++;
			if (set || fillBackground)
				Gfx_fillRect(x + column * size, y + row * size, size, (end - row) * size, set ? textColor : textBackground);
			row = end;
		}
	}
	if (fillBackground)
		Gfx_fillRect(x + 5 * size, y, size, 8 * size, textBackground);
	return 6 * size;
}

void Platform_Init(const char* appName)
{
	(void)appName;
	memset(screenBuffer, 0, sizeof(screenBuffer));
}

void Platform_SetBufferColors(uint16_t setColor, uint16_t clearColor)
{
	(void)setColor;
	(void)clearColor;
}

void Platform_PresentFrame(void)
{
	//the buffer is copied to Mote's framebuffer by game.c's render_band, see PlatformMote_Blit
}

void PlatformMote_Blit(uint16_t* fb, int y0, int y1)
{
	//the buffer is byte swapped, Mote's framebuffer is plain RGB565. Two pixels at a time
	const uint32_t* src = (const uint32_t*)(const void*)&screenBuffer[y0 * WINDOW_WIDTH];
	uint32_t* dst = (uint32_t*)(void*)&fb[y0 * WINDOW_WIDTH];
	for (int i = 0; i < ((y1 - y0) * WINDOW_WIDTH) / 2; i++)
	{
		const uint32_t v = src[i];
		dst[i] = ((v & 0x00FF00FFu) << 8) | ((v >> 8) & 0x00FF00FFu);
	}
}

// ===========================================================================
// Buttons
// ===========================================================================

static uint8_t buttons = 0;
//Buttons that were already down when the game started, the A that launched it from Mote's menu
//above all: they read as up until they have been let go, or the game would take that press
static uint8_t heldAtStart = 0;
static bool firstFrame = true;

void PlatformMote_BeginFrame(void)
{
	const MoteInput* in = api->input();
	uint8_t b = 0;
	if (mote_pressed(in, MOTE_BTN_LEFT))
		b |= BUTTON_LEFT;
	if (mote_pressed(in, MOTE_BTN_UP))
		b |= BUTTON_UP;
	if (mote_pressed(in, MOTE_BTN_DOWN))
		b |= BUTTON_DOWN;
	if (mote_pressed(in, MOTE_BTN_RIGHT))
		b |= BUTTON_RIGHT;
	if (mote_pressed(in, MOTE_BTN_A))
		b |= BUTTON_A;
	if (mote_pressed(in, MOTE_BTN_B))
		b |= BUTTON_B;
	if (mote_pressed(in, MOTE_BTN_LB))
		b |= BUTTON_L;
	if (mote_pressed(in, MOTE_BTN_RB))
		b |= BUTTON_R;
	if (firstFrame)
	{
		heldAtStart = b;
		firstFrame = false;
	}
	heldAtStart &= b;
	buttons = b & (uint8_t)~heldAtStart;
}

uint8_t Platform_GetButtons(void)
{
	return buttons;
}

void Platform_Exit(void)
{
	api->exit_to_launcher();
}

// ===========================================================================
// Time
// ===========================================================================

uint32_t Platform_Micros(void)
{
	return (uint32_t)api->micros();
}

uint32_t Platform_Millis(void)
{
	return (uint32_t)(api->micros() / 1000u);
}

// ===========================================================================
// Sound: a square wave, generated in the stream Mote pulls from its audio mixer
// ===========================================================================

#define AUDIO_RATE 22050
#ifndef AUDIO_VOLUME
#define AUDIO_VOLUME 5000
#endif

//Written by the game, read by the stream. toneHalfWave is cleared first and set last, so the stream
//never plays a half set up tone
static volatile uint32_t toneHalfWave = 0;      //samples per half wave, 0 is silence
static volatile uint32_t toneSamplesLeft = 0;   //samples until the tone stops, unless it plays on
static volatile bool tonePlaysOn = false;
static uint32_t tonePosition = 0;

static int AudioFill(int16_t* out, int n)
{
	const uint32_t halfWave = toneHalfWave;
	if (!halfWave || (!tonePlaysOn && !toneSamplesLeft))
		return 0;
	for (int i = 0; i < n; i++)
	{
		if (tonePlaysOn || toneSamplesLeft)
		{
			out[i] = ((tonePosition / halfWave) & 1) ? AUDIO_VOLUME : -AUDIO_VOLUME;
			tonePosition++;
			if (!tonePlaysOn)
				toneSamplesLeft--;
		}
		else
			out[i] = 0;
	}
	return n;
}

void Platform_PlayTone(uint16_t freq, uint16_t duration)
{
	toneHalfWave = 0;
	//a frequency of 0 is a rest
	if (!freq)
		return;
	uint32_t halfWave = (uint32_t)(AUDIO_RATE / (2 * (uint32_t)freq));
	if (!halfWave)
		halfWave = 1;
	tonePlaysOn = (duration == 0);
	toneSamplesLeft = (uint32_t)duration * AUDIO_RATE / 1000;
	tonePosition = 0;
	toneHalfWave = halfWave;
}

void Platform_StopTone(void)
{
	toneHalfWave = 0;
	tonePlaysOn = false;
	toneSamplesLeft = 0;
}

// ===========================================================================
// The heap: first fit over one block of Mote's arena. Every chunk starts with a header that holds
// its size, free chunks are kept in address order and joined to their neighbours when freed, so
// a game that frees and allocates the same buffers every level does not cut the heap into pieces
// ===========================================================================

//how much of the arena is left alone when the heap takes the rest
#ifndef HEAP_RESERVE
#define HEAP_RESERVE 4096
#endif
#define HEAP_ALIGN 8u

typedef struct HeapChunk
{
	uint32_t size;               //bytes of the chunk, this header included
	struct HeapChunk* next;      //the next free chunk, only while this one is free
} HeapChunk;

//the header of a chunk that is in use, kept to a multiple of HEAP_ALIGN so what follows is aligned
#define HEAP_HEADER ((uint32_t)((sizeof(HeapChunk) + HEAP_ALIGN - 1) & ~(HEAP_ALIGN - 1)))

static HeapChunk* heapFree = NULL;
static uint32_t heapFreeBytes = 0;

static void HeapStart(void)
{
	uint32_t bytes = api->arena_free();
	bytes = (bytes > HEAP_RESERVE) ? bytes - HEAP_RESERVE : 0;
	bytes &= ~(HEAP_ALIGN - 1);
	void* block = bytes ? api->alloc(bytes) : NULL;
	if (!block)
	{
		Platform_Log("no memory for the heap");
		return;
	}
	heapFree = (HeapChunk*)block;
	heapFree->size = bytes;
	heapFree->next = NULL;
	heapFreeBytes = bytes;
}

void* Platform_Malloc(size_t size)
{
	if (size == 0)
		size = 1;
	if (size > 0x7FFFFFF0u)
		return NULL;
	uint32_t need = (uint32_t)((size + HEAP_HEADER + HEAP_ALIGN - 1) & ~(size_t)(HEAP_ALIGN - 1));
	if (need < sizeof(HeapChunk))
		need = sizeof(HeapChunk);
	HeapChunk** link = &heapFree;
	for (HeapChunk* c = heapFree; c; link = &c->next, c = c->next)
	{
		if (c->size < need)
			continue;
		if (c->size - need >= HEAP_HEADER + HEAP_ALIGN)
		{
			//split: the rest stays free where this chunk was
			HeapChunk* rest = (HeapChunk*)((uint8_t*)c + need);
			rest->size = c->size - need;
			rest->next = c->next;
			*link = rest;
			c->size = need;
		}
		else
			*link = c->next;
		heapFreeBytes -= c->size;
		return (uint8_t*)c + HEAP_HEADER;
	}
	Platform_Log("out of memory asking for %u bytes", (unsigned)size);
	return NULL;
}

void* Platform_Calloc(size_t count, size_t size)
{
	if (size && (count > ((size_t)-1) / size))
		return NULL;
	void* p = Platform_Malloc(count * size);
	if (p)
		memset(p, 0, count * size);
	return p;
}

void Platform_Free(void* p)
{
	if (!p)
		return;
	HeapChunk* c = (HeapChunk*)((uint8_t*)p - HEAP_HEADER);
	heapFreeBytes += c->size;
	//find its place in the address ordered list
	HeapChunk* prev = NULL;
	HeapChunk* next = heapFree;
	while (next && (next < c))
	{
		prev = next;
		next = next->next;
	}
	//join the chunk after it
	if (next && ((uint8_t*)c + c->size == (uint8_t*)next))
	{
		c->size += next->size;
		c->next = next->next;
	}
	else
		c->next = next;
	//and the one before it
	if (prev && ((uint8_t*)prev + prev->size == (uint8_t*)c))
	{
		prev->size += c->size;
		prev->next = c->next;
	}
	else if (prev)
		prev->next = c;
	else
		heapFree = c;
}

void* Platform_Realloc(void* p, size_t size)
{
	if (!p)
		return Platform_Malloc(size);
	if (size == 0)
	{
		Platform_Free(p);
		return NULL;
	}
	HeapChunk* c = (HeapChunk*)((uint8_t*)p - HEAP_HEADER);
	const size_t have = c->size - HEAP_HEADER;
	if (have >= size)
		return p;
	void* q = Platform_Malloc(size);
	if (!q)
		return NULL;
	memcpy(q, p, have);
	Platform_Free(p);
	return q;
}

// ===========================================================================
// Memory, randomness and the log
// ===========================================================================

uint32_t Platform_FreeHeap(void)
{
	return heapFreeBytes;
}

uint32_t Platform_FreeStack(void)
{
	return 0;
}

uint32_t Platform_RandomSeed(void)
{
	//the microsecond clock when the game asks, mixed so seeds a few microseconds apart differ well
	uint32_t x = (uint32_t)api->micros() ^ 0x9E3779B9u;
	x ^= x >> 16;
	x *= 0x7FEB352Du;
	x ^= x >> 15;
	x *= 0x846CA68Bu;
	x ^= x >> 16;
	return x;
}

void Platform_Log(const char* format, ...)
{
	char text[128];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	//Mote's log takes a line at a time, the game's messages end in a newline of their own
	size_t n = strlen(text);
	while (n && ((text[n - 1] == '\n') || (text[n - 1] == '\r')))
		text[--n] = '\0';
	if (api && api->log)
		api->log(text);
}

// ===========================================================================
// Saved data
//
// The whole storage block is kept in memory and written out at the end of a frame in which the game
// changed it: on the device every write is a flash write. Bytes that were never saved read as 0xFF,
// the way erased flash does, which is what the game expects of a new store.
//
// Where it goes depends on the firmware. Under ThumbyOne every game has save slots of its own, but the
// standalone Mote OS has 8 slots of 4 KB that every game shares, and these games are meant to sit side
// by side there. So the save is a record in a small table that all of them keep in one slot:
//   u32 'MGT1', then records of: u32 the game's magic, u32 length, the data padded to 4 bytes,
//   until a record with magic 0 or the end of the slot
// A game rewriting the table keeps every other game's record as it found it.
//
// The table's slot is found again before every read and write: the slot that starts with 'MGT1', or
// else the first empty one counting down from the last (the first slot is the one other games are
// likeliest to use). A slot holding anything else is another game's save and is never written to:
// with every slot taken the game does not save rather than destroy someone else's. Under ThumbyOne
// every slot of the game is its own, so that is always the last one.
// ===========================================================================

#define SAVE_TABLE_MAGIC 0x3154474Du   // 'MGT1'
//what a standalone slot holds: a 4 KB flash sector less Mote's own 8 byte header
#define SAVE_SLOT_BYTES 4088

static uint8_t storage[PLATFORM_STORAGE_SIZE];
static uint32_t storageMagic = 0;
static bool storageDirty = false;
//the slot as read and as written, the other games' records included
static uint32_t saveTable[SAVE_SLOT_BYTES / 4];

//The slot the table is in, or the one it can go in, -1 when every slot holds another game's save
static int SaveSlot(void)
{
	if (!api->load || !api->save_slots)
		return -1;
	const int slots = api->save_slots();
	int empty = -1;
	for (int slot = slots - 1; slot >= 0; slot--)
	{
		uint32_t first = 0;
		const int got = api->load(slot, &first, (int)sizeof(first));
		if ((got >= 4) && (first == SAVE_TABLE_MAGIC))
			return slot;
		if ((got <= 0) && (empty < 0))
			empty = slot;
	}
	return empty;
}

//Reads the table into saveTable, returns its length in bytes: 4 for an empty one
static int SaveTableLoad(int slot)
{
	memset(saveTable, 0, sizeof(saveTable));
	int got = (slot >= 0) ? api->load(slot, saveTable, (int)sizeof(saveTable)) : 0;
	if ((got < 4) || (saveTable[0] != SAVE_TABLE_MAGIC))
	{
		memset(saveTable, 0, sizeof(saveTable));
		got = 4;
	}
	saveTable[0] = SAVE_TABLE_MAGIC;
	return got & ~3;
}

//the word index of the first record and the one after it, walking the table
static int SaveRecordWords(int at, int words)
{
	if ((at + 2 > words) || (saveTable[at] == 0))
		return 0;
	const uint32_t length = saveTable[at + 1];
	const int size = 2 + (int)((length + 3) / 4);
	return ((length > SAVE_SLOT_BYTES) || (at + size > words)) ? 0 : size;
}

static void StorageLoad(void)
{
	memset(storage, 0xFF, sizeof(storage));
	const int words = SaveTableLoad(SaveSlot()) / 4;
	int at = 1, size;
	while ((size = SaveRecordWords(at, words)) > 0)
	{
		if (saveTable[at] == storageMagic)
		{
			//a save from a build with a smaller block still gives what it has
			uint32_t length = saveTable[at + 1];
			if (length > sizeof(storage))
				length = sizeof(storage);
			memcpy(storage, &saveTable[at + 2], length);
			return;
		}
		at += size;
	}
}

static void StorageSave(void)
{
	if (!api->save)
		return;
	const int slot = SaveSlot();
	if (slot < 0)
	{
		Platform_Log("every save slot holds another game's save, not saving");
		return;
	}
	//the table as it is in the slot now: another game may have written it since this one started
	const int words = SaveTableLoad(slot) / 4;
	//keep every other game's record, packed to the front
	int at = 1, to = 1, size;
	while ((size = SaveRecordWords(at, words)) > 0)
	{
		if (saveTable[at] != storageMagic)
		{
			if (to != at)
				memmove(&saveTable[to], &saveTable[at], (size_t)size * 4);
			to += size;
		}
		at += size;
	}
	//and this game's own at the end
	const int mine = 2 + (int)((sizeof(storage) + 3) / 4);
	if ((to + mine) * 4 > SAVE_SLOT_BYTES)
	{
		Platform_Log("no room for the save");
		return;
	}
	saveTable[to] = storageMagic;
	saveTable[to + 1] = sizeof(storage);
	saveTable[to + mine - 1] = 0;
	memcpy(&saveTable[to + 2], storage, sizeof(storage));
	to += mine;
	api->save(slot, saveTable, to * 4);
}

void Platform_StorageRead(uint16_t offset, uint8_t* data, uint16_t length)
{
	if ((uint32_t)offset + length > PLATFORM_STORAGE_SIZE)
		return;
	memcpy(data, storage + offset, length);
}

void Platform_StorageWrite(uint16_t offset, const uint8_t* data, uint16_t length)
{
	if ((uint32_t)offset + length > PLATFORM_STORAGE_SIZE)
		return;
	//storing what is already there does not touch the flash
	if (memcmp(storage + offset, data, length) == 0)
		return;
	memcpy(storage + offset, data, length);
	storageDirty = true;
}

// ===========================================================================
// The glue game.c calls
// ===========================================================================

void PlatformMote_Start(const struct MoteApi* moteApi, uint32_t saveMagic)
{
	api = moteApi;
	HeapStart();
	storageMagic = saveMagic;
	StorageLoad();
	if (api->audio_set_stream)
		api->audio_set_stream(AudioFill);
}

void PlatformMote_EndFrame(void)
{
	if (storageDirty)
	{
		storageDirty = false;
		StorageSave();
	}
}
