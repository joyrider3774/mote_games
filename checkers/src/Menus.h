#ifndef MENUS_H
#define MENUS_H

#include <stdint.h>
#include <stdbool.h>

//the states Main.cpp runs every frame
void Intro(void);
void TitleScreen(void);

//to the main menu, from the game
void GoToTitleScreen(void);

//a panel: dark inside, the gold frame around it
void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h);
//the wood of the menus, or black for the black & white skin
void DrawWood(void);
//a list of entries, centred, the one picked white with an arrow, the others grey
void DrawList(const char* const* entries, uint8_t count, uint8_t sel, int16_t y, int16_t spacing);
//up and down step through count entries and go round, true when it moved
bool ListInput(uint8_t* sel, uint8_t count);
//Text broken into lines to fit w, in a box w by h at x,y. When it does not fit it scrolls up
//slowly by itself, waits at the end and starts again; ticks counts the frames it has shown
void DrawScrollText(int16_t x, int16_t y, int16_t w, int16_t h, const char* text, uint32_t ticks, uint16_t color);
//a step of a panel sliding towards where it goes: a quarter of the way, at least a pixel
int16_t Approach(int16_t pos, int16_t target);

//The rules of the variant chosen (and giveaway), on pages that slide in from the side: moving, taking,
//winning and the buttons
#define RULE_PAGES 4
//the page at x (0 is in place); ticks counts the frames it has shown, for text that scrolls
void DrawRules(int16_t x, uint8_t page, uint32_t ticks);
//left and right turn the pages, A and B close them: true then. With pickVariant up and down go through the
//variants (not during a game: the pages are its rules)
bool RulesInput(uint8_t* page, int16_t* x, uint32_t* ticks, bool pickVariant);

//the difficulties' names, and the variants' (and short ones)
extern const char* const difficultyNames[];
extern const char* const variantNames[];
extern const char* const variantShortNames[];

#endif
