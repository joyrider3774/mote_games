#include <stdint.h>
#include <stddef.h>
#include "Platform.h"
#include "Commonvars.h"
#include "Sound.h"

//the menus
const uint16_t sndSelect[] = { 880, 0 };
const uint16_t sndConfirm[] = { 660, 990, 1320, 0 };
const uint16_t sndBack[] = { 990, 660, 0 };
//the count down before a game, a beep a step and a higher one for GO
const uint16_t sndReady[] = { 523, 523, 0 };
const uint16_t sndGo[] = { 1047, 1047, 1047, 1047, 0 };
//the last seconds of a timed game, the time running out and a minute to go
const uint16_t sndCount[] = { 1175, 1175, 0 };
const uint16_t sndTimeUp[] = { 784, 784, 659, 659, 523, 523, 392, 392, 392, 392, 0 };
const uint16_t sndOneMinute[] = { 880, 880, SND_REST, 880, 880, 0 };
//every game
const uint16_t sndDie[] = { 440, 392, 349, 311, 277, 247, 220, 196, 175, 156, 139, 123, 0 };
const uint16_t sndSuccess[] = { 523, 523, 659, 659, 784, 784, 1047, 1047, 1047, 0 };
const uint16_t sndScore[] = { 784, 784, 988, 988, 1175, 1175, 1568, 1568, 1568, 0 };
//Invaders, Bubble Buster and Color Invasion
const uint16_t sndShoot[] = { 1568, 1245, 988, 0 };
const uint16_t sndEnemyShoot[] = { 494, 415, 349, 0 };
const uint16_t sndExplode[] = { 220, 180, 300, 150, 120, 100, 0 };
//Brick Breaker
const uint16_t sndBat[] = { 523, 0 };
const uint16_t sndBrick[] = { 1047, 0 };
//Toady
const uint16_t sndHop[] = { 660, 880, 0 };
const uint16_t sndCollect[] = { 1319, 1568, 2093, 0 };
//Snakey
const uint16_t sndFood[] = { 988, 1319, 0 };
//Bubble Buster
const uint16_t sndPop[] = { 1760, 1397, 0 };
//Block Stacker
const uint16_t sndRotate[] = { 1175, 0 };
const uint16_t sndDrop[] = { 196, 147, 0 };
const uint16_t sndLine[] = { 784, 988, 1175, 1568, 1568, 0 };
//Color Invasion
const uint16_t sndHit[] = { 330, 262, 0 };
//Faster Dave
const uint16_t sndJump[] = { 392, 494, 587, 698, 0 };
const uint16_t sndCoin[] = { 1976, 2637, 2637, 0 };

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
