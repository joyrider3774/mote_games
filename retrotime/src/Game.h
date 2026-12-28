#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <stdbool.h>
#include "Defines.h"

// ===========================================================================
// What every game shares: the score bar, the count down before a game starts, the time, the
// lives, the pause menu, and the memory the game being played keeps its state in
// ===========================================================================

//where a game is
#define SG_READYGO 0
#define SG_GAME 1
#define SG_TIMEUP 2
#define SG_PAUSE 3
#define SG_HELP 4

extern uint8_t subState;
//lives in Lives mode (the original's HealthPoints), the level a game is on
extern int16_t lives;
extern int16_t level;

//Only one game is played at a time, so they all keep their state in this one block, each laying
//its own struct over it (see GAME_STATE). The largest of them decides the size: Snakey's grid
//with the snake's body
#define GAME_MEMORY_SIZE 1400
extern uint32_t gameMemory[GAME_MEMORY_SIZE / 4];
#define GAME_STATE(type) ((type*)(void*)gameMemory)

//what a game supplies
typedef struct GameDef GameDef;
struct GameDef
{
	void (*init)(void);
	//once a frame while the game runs, playing is false during the count down and Time Up
	void (*update)(bool playing);
	void (*draw)(void);
	//the score bar shows the level
	bool usesLevels;
};

//starts game (GAME_xxx) in the current mode
void StartGame(uint8_t game);
//the game state, Main.cpp calls it every frame while GameState is GSGame
void Game(void);

//points scored, taken off when negative; never below 0 and never taken off in Lives mode
void AddScore(int32_t value);
//Lose a life (Lives mode) or points (the timed modes). With countDown the count down (only GO, as
//the original) runs before play goes on. The last life lost ends the game
void LoseLife(int32_t penalty, bool countDown);
//The count down before play goes on, after a life was lost
void RestartCountDown(void);

//The player dying, as most games have it: the death sound, the points off in the timed modes, and
//half a second (the original's) of the player blinking before the life goes
void PlayerDie(int32_t penalty);
//once a frame while dying: DEATH_NONE when not, DEATH_WAIT while it lasts, DEATH_DONE on the frame
//it is over, when the game puts its player back and calls LoseLife
#define DEATH_NONE 0
#define DEATH_WAIT 1
#define DEATH_DONE 2
uint8_t DeathTick(void);
//false on the frames a dying player is not drawn, for the blinking
bool PlayerShown(void);
extern uint8_t deathFrames;
//the score bar along the top
void DrawHud(void);
//the frame counter of the game, stops while paused
extern uint32_t gameTicks;

//draws the game being played as it is, behind the results
void DrawActiveGame(void);

//the panel the menus and the pause menu are drawn in
void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h);

#endif
