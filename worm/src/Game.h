#ifndef GAME_H
#define GAME_H

#include <stdint.h>

//one frame of the game itself, GameState GSGame
void Game();

//Sets up a game in the mode and with the level picked on the title screen: the cave, the worm in
//the middle of its opening, no blocks or squares yet. With play false nothing is started, it is
//only the cave the title screen shows behind its menu
void ResetGame(bool play);

//draws the whole cave, the worm and what is in the cave, as they are now
void DrawPlayfield();

//A part of the screen DrawPlayfield leaves alone until ClearPlayfieldHole: a box drawn over the
//cave, so the cave is never drawn under it first (which flickers on a device without a buffer)
void SetPlayfieldHole(int x, int y, int w, int h);
void ClearPlayfieldHole();

//DrawPlayfield sends only what changed since it last drew. After anything else drew over the
//cave this makes it draw everything again the next time
void ForgetPlayfield();

//draws the score bar along the top when what it says changed, or always with force
void DrawHud(bool force);

//the score of the game going on or the last one played
extern uint16_t score;
//the slot of highScores the current level keeps its score in
int HighScoreSlot();

//one frame of the tones queued by the game, the game and the title screen call it every frame
void ProcessSound();

#endif
