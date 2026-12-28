#include <stdint.h>
#include <stddef.h>
#include "Platform.h"
#include "Commonvars.h"
#include "Sound.h"

//the menus, and a move that can not be made
const uint16_t sndSelect[] = { 880, 0 };
const uint16_t sndConfirm[] = { 660, 990, 1320, 0 };
const uint16_t sndBack[] = { 990, 660, 0 };
const uint16_t sndError[] = { 196, 196, 175, 175, 0 };
//a piece sliding a step, one blowing up, one teleported, as the original's sounds
const uint16_t sndMove[] = { 330, 0 };
const uint16_t sndExplode[] = { 220, 180, 300, 150, 120, 100, 80, 0 };
const uint16_t sndTeleport[] = { 1568, 1175, 1760, 1319, 0 };
//a level solved, and one failed
const uint16_t sndLevelPass[] = { 523, 523, 659, 659, 784, 784, 1047, 1047, 1047, 0 };
const uint16_t sndLevelFail[] = { 440, 392, 349, 311, 277, 247, 220, 196, 175, 156, 0 };

static const uint16_t* soundSeq = NULL;
static uint8_t soundPos = 0;
static bool soundPriority = false;

void PlaySound(const uint16_t* seq)
{
	if (soundPriority && soundSeq)
		return;
	soundSeq = seq;
	soundPos = 0;
	soundPriority = false;
}

void PlaySoundPriority(const uint16_t* seq)
{
	soundSeq = seq;
	soundPos = 0;
	soundPriority = true;
}

void StopSound(void)
{
	soundSeq = NULL;
	soundPriority = false;
}

void ProcessSound(void)
{
	if (!soundSeq)
		return;
	uint16_t freq = soundSeq[soundPos];
	//the end of the list: nothing past it is read
	if (!freq)
	{
		soundSeq = NULL;
		soundPriority = false;
		return;
	}
	//a tone a little longer than the frame, so one frame runs into the next without a gap
	if ((freq != SND_REST) && soundOn)
		Platform_PlayTone(freq, (uint16_t)(1000 / FRAMERATE + 10));
	//the lists have a tone per 1/30 of a second, at 15 frames a second a frame moves on two of
	//them, never past the 0 that ends the list
	for (uint8_t i = 0; (i < LOGIC_STEPS) && soundSeq[soundPos]; i++)
		soundPos++;
}
