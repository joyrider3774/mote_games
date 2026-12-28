#ifndef MENUS_H
#define MENUS_H

#include <stdint.h>

//the states Main.cpp runs every frame
void Intro(void);
void TitleScreen(void);
void SubScoreScreen(void);

//back to the main menu, from the pause menu or the results
void GoToTitleScreen(void);
//the results after a game, once when the game ends
void InitSubScore(void);

//a list of entries, centred, the one picked white with an arrow, the others grey
void DrawList(const char* const* entries, uint8_t count, uint8_t sel, int16_t y, int16_t spacing);

//Text broken into lines to fit w, in a box w by h at x,y. When it does not fit it scrolls up
//slowly by itself, waits at the end and starts again; ticks counts the frames it has shown
void DrawScrollText(int16_t x, int16_t y, int16_t w, int16_t h, const char* text, uint32_t ticks, uint16_t color);

#endif
