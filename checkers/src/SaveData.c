#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include <assert.h>
#include "Platform.h"
#include "Commonvars.h"
#include "SaveData.h"
#include "Board.h"

// ===========================================================================
// Saved data, kept in the platform's save storage
//
// Everything is one record, stamped with a magic value and ended by a CRC over the bytes before
// it. That is what tells a never written sector, an older layout or a half finished write apart
// from real data. Anything that does not check out is replaced by the defaults rather than
// trusted. The magic value changes when the layout does.
//
// The record is whether the sound is on, the skin, the difficulty, the jump heuristic, the variant,
// giveaway and the games won, lost and drawn at every difficulty: 34 bytes with the stamp and the sum, well inside the 244
// the CHGame fits in one flash page beside its own stamp
// ===========================================================================

#define SAVE_MAGIC        0x434C
#define STORE_SAVE_ADDR   0

typedef struct SaveRecord SaveRecord;
struct SaveRecord
{
	uint16_t magic;
	uint8_t soundOn;
	uint8_t skin;
	uint8_t difficulty;
	uint8_t jumpHeuristic;
	uint8_t variant;
	uint8_t giveaway;
	uint16_t won[DIFFICULTIES];
	uint16_t lost[DIFFICULTIES];
	uint16_t drawn[DIFFICULTIES];
	uint16_t crc;                         //covers every byte before it
};

#define STORE_TOTAL (STORE_SAVE_ADDR + sizeof(SaveRecord))

//the record has to fit in what the platform stores
static_assert(STORE_TOTAL <= PLATFORM_STORAGE_SIZE, "the saved record does not fit in PLATFORM_STORAGE_SIZE");
//record addresses, lengths and the loops over them are uint8_t
static_assert(STORE_TOTAL <= 255, "store offsets do not fit in uint8_t");

//CRC16 CCITT, small and more than enough to spot a corrupted record
static uint16_t SaveCrc(const uint8_t* data, uint8_t len)
{
	uint16_t crc = 0xFFFF;
	while (len--)
	{
		crc ^= (uint16_t)(*data++) << 8;
		for (uint8_t bit = 0; bit < 8; bit++)
			crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
	}
	return crc;
}

static void defaultSaveState(void)
{
	memset(gamesWon, 0, sizeof(gamesWon));
	memset(gamesLost, 0, sizeof(gamesLost));
	memset(gamesDrawn, 0, sizeof(gamesDrawn));
	difficulty = DIFF_HARD;
	jumpHeuristic = 1;
	variant = 0;
	giveaway = 0;
	soundOn = 1;
	skin = SKIN_COLOR;
}

//true when the storage held a record we can trust, the values are only taken over then
static bool loadSaveState(void)
{
	SaveRecord rec;
	uint8_t* bytes = (uint8_t*)&rec;
	Platform_StorageRead(STORE_SAVE_ADDR, bytes, sizeof(SaveRecord));

	if ((rec.magic != SAVE_MAGIC) || (rec.crc != SaveCrc(bytes, offsetof(SaveRecord, crc))))
		return false;

	memcpy(gamesWon, rec.won, sizeof(gamesWon));
	memcpy(gamesLost, rec.lost, sizeof(gamesLost));
	memcpy(gamesDrawn, rec.drawn, sizeof(gamesDrawn));
	difficulty = (rec.difficulty < DIFFICULTIES) ? rec.difficulty : DIFF_HARD;
	jumpHeuristic = rec.jumpHeuristic ? 1 : 0;
	variant = (rec.variant < VARIANTS) ? rec.variant : 0;
	giveaway = rec.giveaway ? 1 : 0;
	soundOn = rec.soundOn ? 1 : 0;
	skin = (rec.skin == SKIN_BLACKWHITE) ? SKIN_BLACKWHITE : SKIN_COLOR;
	return true;
}

void saveSaveState(void)
{
	SaveRecord rec;
	//padding (if any) has to be the same every time, it is part of the crc
	memset(&rec, 0, sizeof(rec));
	rec.magic = SAVE_MAGIC;
	rec.soundOn = soundOn;
	rec.skin = skin;
	rec.difficulty = difficulty;
	rec.jumpHeuristic = jumpHeuristic;
	rec.variant = variant;
	rec.giveaway = giveaway;
	memcpy(rec.won, gamesWon, sizeof(gamesWon));
	memcpy(rec.lost, gamesLost, sizeof(gamesLost));
	memcpy(rec.drawn, gamesDrawn, sizeof(gamesDrawn));
	rec.crc = SaveCrc((const uint8_t*)&rec, offsetof(SaveRecord, crc));

	//saving an unchanged record costs no write at all
	Platform_StorageWrite(STORE_SAVE_ADDR, (const uint8_t*)&rec, sizeof(SaveRecord));
}

//the games won, lost and drawn at every difficulty forgotten, saved
void resetScores(void)
{
	memset(gamesWon, 0, sizeof(gamesWon));
	memset(gamesLost, 0, sizeof(gamesLost));
	memset(gamesDrawn, 0, sizeof(gamesDrawn));
	saveSaveState();
}

void initSaveState(void)
{
	//never written, written by an older layout or damaged, start clean so the
	//next save has something valid to build on
	if (!loadSaveState())
	{
		defaultSaveState();
		saveSaveState();
	}
	ApplySkin();
}
