#ifndef GAME_H
#define GAME_H

#include <stdint.h>

//the frames of sprBoard: the two squares and the four pieces on a dark square
#define BOARD_LIGHT 0
#define BOARD_DARK 1
#define BOARD_WHITE 2
#define BOARD_WHITE_KING 3
#define BOARD_BLACK 4
#define BOARD_BLACK_KING 5
//the frames of sprMarks: the cursor, the piece picked, a square it can go to, the computer's last move
#define MARK_CURSOR 0
#define MARK_PICKED 1
#define MARK_TARGET 2
#define MARK_LAST 3

//a new game, from the title screen and the panels after one
void StartGame(void);
//the state Main.cpp runs every frame while a game is played
void Game(void);

#endif
