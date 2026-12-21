#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

#define musLevelClear ((uint8_t)1)
#define musAllLevelsClear ((uint8_t)2)
#define musNoMusic ((uint8_t)3)

#define sfxSustain ((uint8_t)16)

void initSound();
void SelectMusic(uint8_t musicFile);
void initMusic();
void musicTimer();
void playGameAction();
void playMenuAcknowlege();
void playMenuBackSound();
void playMenuSelectSound();
void playErrorSound();
void playGameMoveSound();
void setMusicOn(uint8_t value);
void setSoundOn(uint8_t value);
uint8_t isMusicOn();
uint8_t isSoundOn();


#endif