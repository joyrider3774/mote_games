#ifndef BOARD_H
#define BOARD_H

#include <stdint.h>
#include <stdbool.h>
#include "Platform.h"

// ===========================================================================
// The board and the rules: 8 by 8 squares, the pieces on the dark ones, where (x + y) is odd. The
// computer starts at the top and moves down, the player at the bottom and moves up.
//
// The rules are the variant picked before a game (the Playdate version plays the first):
// - English draughts / American checkers: men move and take forward only, kings move one square, a man
//   reaching the far row is crowned and that ends his move; any take may be chosen
// - Russian draughts: men also take backwards, kings fly (move and take any distance along a diagonal),
//   a man reaching the far row while taking is crowned at once and goes on taking as a king
// - Brazilian draughts (the international rules on 8 by 8): men also take backwards, kings fly, the take
//   that takes the most pieces has to be made, a man is only crowned if his move ends on the far row
// - Pool checkers: men also take backwards, kings fly, a man is only crowned if his move ends on the far
//   row; any take may be chosen
// - Spanish draughts: men move and take forward only, kings fly, the take that takes the most pieces
//   has to be made, and of those the one that takes the most kings
// - Czech draughts: men move and take forward only, kings fly, when a king can take a king has to
// - Thai draughts: 8 men each on 2 rows, men move and take forward only, kings fly but a king taking lands
//   right behind the piece, the pieces taken go at once; any take may be chosen
// - German draughts (Dame): men move and take forward only, kings fly but a king taking lands right behind
//   the piece; any take may be chosen
// A flying king takes a piece from afar and lands on any empty square behind it (in Thai and German
// draughts right behind it), but when it can take again from some of those squares it has to land on one
// of them. In all of them taking is compulsory, a piece that took goes on taking while it can, the pieces
// taken stay on the board until the move is done (except in Thai draughts), and a side with no pieces
// left, or no move to make, loses (wins, with giveaway on); one piece each that can not take is a draw.
//
// The squares are numbered 0 to 63, y * 8 + x. The 32 dark ones are also numbered 0 to 31 (square / 2),
// which is the bit a turn sets for each piece it takes
// ===========================================================================

#define SQ_EMPTY 0
#define HUMAN_PAWN 1
#define HUMAN_KING 2
#define CPU_PAWN 3
#define CPU_KING 4
//a piece taken in the move being worked out: it stays where it is until the move is done
#define SQ_TAKEN 5

#define PLAYER_HUMAN 1
#define PLAYER_CPU 2

#define SQ(x, y) ((uint8_t)(((y) << 3) | (x)))
#define SQ_X(s) ((uint8_t)((s) & 7))
#define SQ_Y(s) ((uint8_t)((s) >> 3))
#define DARK_BIT(s) (1UL << ((s) >> 1))
#define IS_DARK(x, y) ((((x) + (y)) & 1) != 0)

#define VARIANT_ENGLISH 0
#define VARIANT_RUSSIAN 1
#define VARIANT_BRAZILIAN 2
#define VARIANT_POOL 3
#define VARIANT_SPANISH 4
#define VARIANT_CZECH 5
#define VARIANT_THAI 6
#define VARIANT_GERMAN 7
#define VARIANTS 8

//what a man that reaches the far row while taking does: his move ends, he goes on taking as a king, or
//he goes on taking as a man (and is only crowned if his move ends there)
#define CROWN_STOPS 0
#define CROWN_GOES_ON_AS_KING 1
#define CROWN_AT_END 2

//the rules being played (SetVariant), and giveaway (whoever loses all their pieces wins)
extern uint8_t ruleMenBack, ruleFlying, ruleMostPieces, ruleMostKings, ruleKingFirst, ruleCrown;
extern uint8_t ruleLandNext, ruleRemoveNow, ruleRows, ruleDrawTurns;
extern bool ruleGiveaway;
void SetVariant(uint8_t v);

//the pieces, board[SQ(x, y)]
extern uint8_t board[64];

//A whole turn: a piece from one square to another, the pieces it took on the way (and which of them
//were kings, to put them back) and whether it was crowned
typedef struct Turn Turn;
struct Turn
{
	uint8_t from, to;
	uint8_t crowned;
	uint32_t taken;
	uint32_t takenKings;
};

//the pieces at the start of a game (of the variant set)
void BoardReset(void);
//whose piece it is, PLAYER_HUMAN, PLAYER_CPU or 0 (a look up: the search asks it all the time)
extern const uint8_t pieceOwners[6];
static inline uint8_t PieceOwner(uint8_t piece)
{
	return pieceOwners[piece];
}
static inline bool IsKing(uint8_t piece)
{
	return (piece == HUMAN_KING) || (piece == CPU_KING);
}
static inline bool IsMan(uint8_t piece)
{
	return (piece == HUMAN_PAWN) || (piece == CPU_PAWN);
}
//the far row of a player's men
static inline uint8_t CrownRow(uint8_t player)
{
	return (player == PLAYER_HUMAN) ? 0 : 7;
}

//The rules the computer's search uses run thousands of times a move: PLATFORM_FAST_CODE puts them in a
//device's fast memory (the GBA's IWRAM), the way Gfx.cpp does its drawing. Only those: the GBA's 32 KB
//of it also hold the drawing and every variable

//a take the piece on square s can make, and a step it can make
PLATFORM_FAST_CODE bool SquareCanJump(uint8_t s);
PLATFORM_FAST_CODE bool SquareCanMove(uint8_t s);
//the dark squares, numbered 0 to 31 from top left to bottom right as DARK_BIT numbers them
extern uint8_t darkSquares[32];
//whether any of the player's pieces can take, and whether the player can move at all
PLATFORM_FAST_CODE bool PlayerCanTake(uint8_t player);
bool PlayerCanMove(uint8_t player);

//Every turn the player can make into out, at most max of them: every whole run of takes when there is
//one to make (it has to be made then, those the variant allows), else every step. The number written
PLATFORM_FAST_CODE uint8_t GenerateTurns(uint8_t player, Turn* out, uint8_t max);
PLATFORM_FAST_CODE void ApplyTurn(const Turn* t);
PLATFORM_FAST_CODE void UndoTurn(const Turn* t);
//The squares a turn goes through, its first and last included, for showing it a take at a time and for
//the player picking them; the number of them (at most 16)
uint8_t TurnPath(const Turn* t, uint8_t* path);

//no pieces left for a side, or one each and neither can take (not with giveaway)
PLATFORM_FAST_CODE bool GameEnded(void);
//the same for a board with this many pieces on each side, which the search keeps count of itself
PLATFORM_FAST_CODE bool GameEndedWith(uint8_t human, uint8_t cpu);
PLATFORM_FAST_CODE void CountPieces(uint8_t* human, uint8_t* cpu);
//the bits set in a mask: how many pieces a turn takes
uint8_t BitCount(uint32_t bits);

#endif
