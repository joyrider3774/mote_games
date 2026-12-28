#ifndef AI_H
#define AI_H

#include <stdint.h>
#include <stdbool.h>
#include "Board.h"

// ===========================================================================
// The computer player: the Playdate version's (ccomputerai.cpp) minimax with alpha-beta and its board
// value (the pieces and kings each side has, how far the men got and where the kings stand, and, with
// the jump heuristic, how many pieces of each side can take or move), made stronger:
// - it looks 1 turn deep, then 2 and so on up to its difficulty's depth (1 to 4 turns after its own),
//   the best turn of every round looked at first in the next, within a time limit
// - past its depth it follows the takes there are to make, so it does not walk into an exchange just
//   beyond what it sees
// - it values men guarding its back row, trades down when ahead and hunts the other side's pieces with
//   its kings in an ending
// - of the equally good turns it picks one at random, and when it is ahead it does not go back to a
//   position the game has had
// - with giveaway on it plays to lose its pieces
//
// It thinks a slice of time every time AiStep is called and can stop in the middle of a turn's search,
// going on the next time, so the game keeps drawing and answering the buttons however long it thinks;
// while it thinks the board has the turns it is trying on it, AiShownBoard is the real one. Its lists of
// turns and what it remembers are asked of the heap once (on the GBA the variables share its 32 KB of
// fast memory with the drawing and the stack)
// ===========================================================================

//thinking about its turn on the board as it is
void AiStart(uint8_t depth, bool jumpHeuristic);
//Thinks on for a slice of time. True when it is done: then AiResult says whether it had a turn to make,
//and which
bool AiStep(void);
bool AiResult(Turn* best);
//the board as it was when it started thinking
const uint8_t* AiShownBoard(void);
//Its list of turns, lent out while it is not thinking (the player's turns go there, so a device short of
//memory does not need room for both), and how many turns it holds
Turn* AiTurnBuffer(uint8_t* capacity);

//the positions of the game, for not going back to one: forgotten at the start of a game, and every
//position after a turn kept
void ResetHistory(void);
void AddHistory(void);

#endif
