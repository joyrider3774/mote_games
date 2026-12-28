#ifndef MENUS_H
#define MENUS_H

#include <stdint.h>
#include <stdbool.h>

//the states Main.cpp runs every frame
void Intro(void);
void TitleScreen(void);
void LevelSelect(void);

//to the main menu, from the game menu and the panels after a level
void GoToTitleScreen(void);
//to picking a level, at the level given
void GoToLevelSelect(uint8_t lvl);

//a panel: dark inside, the sand frame around it
void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h);
//a list of entries, centred, the one picked white with an arrow, the others grey
void DrawList(const char* const* entries, uint8_t count, uint8_t sel, int16_t y, int16_t spacing);
//up and down step through count entries and go round, true when it moved
bool ListInput(uint8_t* sel, uint8_t count);
//Text broken into lines to fit w, in a box w by h at x,y. When it does not fit it scrolls up
//slowly by itself, waits at the end and starts again; ticks counts the frames it has shown
void DrawScrollText(int16_t x, int16_t y, int16_t w, int16_t h, const char* text, uint32_t ticks, uint16_t color);
//a step of a panel sliding towards where it goes: a quarter of the way, at least a pixel
int16_t Approach(int16_t pos, int16_t target);

//The rules, the original's panel on the right of the field, on pages that slide in from the side:
//what blows up what, stuck and mobile pieces, the special pieces and the buttons
#define RULE_PAGES 4
//the page at x (0 is in place)
void DrawRules(int16_t x, uint8_t page);
//left and right turn the pages, A and B close them: true then
bool RulesInput(uint8_t* page, int16_t* x);

#endif
