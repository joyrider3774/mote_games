#ifndef GAME_H
#define GAME_H

#include <stdint.h>

//a level starts, from the level select or the panels after one
void StartLevel(uint8_t lvl);
//the state Main.cpp runs every frame while a level is played
void Game(void);
//the floor and the pieces of a field of 16 by 16, the whole screen
void DrawField(const uint8_t* field);

#endif
