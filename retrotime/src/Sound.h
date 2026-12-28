#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

//A sound is a list of tones, one for every 1/30 of a second it lasts, ended by 0. SND_REST
//is a frame of silence. Every device plays one tone at a time, so a new sound takes over from the
//one playing unless that one asked not to be cut short (see PlaySoundPriority)
#define SND_REST 1

extern const uint16_t sndSelect[];
extern const uint16_t sndConfirm[];
extern const uint16_t sndBack[];
extern const uint16_t sndReady[];
extern const uint16_t sndGo[];
extern const uint16_t sndCount[];
extern const uint16_t sndTimeUp[];
extern const uint16_t sndOneMinute[];
extern const uint16_t sndDie[];
extern const uint16_t sndSuccess[];
extern const uint16_t sndScore[];
extern const uint16_t sndShoot[];
extern const uint16_t sndEnemyShoot[];
extern const uint16_t sndExplode[];
extern const uint16_t sndBat[];
extern const uint16_t sndBrick[];
extern const uint16_t sndHop[];
extern const uint16_t sndCollect[];
extern const uint16_t sndFood[];
extern const uint16_t sndPop[];
extern const uint16_t sndRotate[];
extern const uint16_t sndDrop[];
extern const uint16_t sndLine[];
extern const uint16_t sndHit[];
extern const uint16_t sndJump[];
extern const uint16_t sndCoin[];

void PlaySound(const uint16_t* seq);
//the same, but no other sound cuts it short until it has played
void PlaySoundPriority(const uint16_t* seq);
void StopSound(void);
//once a frame
void ProcessSound(void);

#endif
