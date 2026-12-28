#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Board.h"

uint8_t board[64];
const uint8_t pieceOwners[6] = { 0, PLAYER_HUMAN, PLAYER_HUMAN, PLAYER_CPU, PLAYER_CPU, 0 };

// ---------------------------------------------------------------------------
// The variants: for every one whether men take backwards, kings fly, the take with the most pieces has
// to be made, of those the one with the most kings, a king has to take when one can, what crowning does
// while taking, whether a king taking lands right behind the piece, whether the pieces taken go at once,
// how many rows of men each side starts with, and the turns in a row (both sides') without a take or a
// man moved that make a draw, as each variant's rules have it (English 40 moves each, Russian, Brazilian
// and Czech 15, Spanish 20 each, Pool 25, Thai 16, German none found: 40 each)
// ---------------------------------------------------------------------------

static const uint8_t variantMenBack[VARIANTS] = { 0, 1, 1, 1, 0, 0, 0, 0 };
static const uint8_t variantFlying[VARIANTS] = { 0, 1, 1, 1, 1, 1, 1, 1 };
static const uint8_t variantMostPieces[VARIANTS] = { 0, 0, 1, 0, 1, 0, 0, 0 };
static const uint8_t variantMostKings[VARIANTS] = { 0, 0, 0, 0, 1, 0, 0, 0 };
static const uint8_t variantKingFirst[VARIANTS] = { 0, 0, 0, 0, 0, 1, 0, 0 };
static const uint8_t variantCrown[VARIANTS] = { CROWN_STOPS, CROWN_GOES_ON_AS_KING, CROWN_AT_END, CROWN_AT_END,
	CROWN_STOPS, CROWN_STOPS, CROWN_STOPS, CROWN_STOPS };
static const uint8_t variantLandNext[VARIANTS] = { 0, 0, 0, 0, 0, 0, 1, 1 };
static const uint8_t variantRemoveNow[VARIANTS] = { 0, 0, 0, 0, 0, 0, 1, 0 };
static const uint8_t variantRows[VARIANTS] = { 3, 3, 3, 3, 3, 3, 2, 3 };
static const uint8_t variantDrawTurns[VARIANTS] = { 80, 30, 30, 50, 40, 30, 32, 80 };

uint8_t ruleMenBack = 0, ruleFlying = 0, ruleMostPieces = 0, ruleMostKings = 0, ruleKingFirst = 0;
uint8_t ruleCrown = CROWN_STOPS, ruleLandNext = 0, ruleRemoveNow = 0, ruleRows = 3, ruleDrawTurns = 80;
bool ruleGiveaway = false;

void SetVariant(uint8_t v)
{
	if (v >= VARIANTS)
		v = VARIANT_ENGLISH;
	ruleMenBack = variantMenBack[v];
	ruleFlying = variantFlying[v];
	ruleMostPieces = variantMostPieces[v];
	ruleMostKings = variantMostKings[v];
	ruleKingFirst = variantKingFirst[v];
	ruleCrown = variantCrown[v];
	ruleLandNext = variantLandNext[v];
	ruleRemoveNow = variantRemoveNow[v];
	ruleRows = variantRows[v];
	ruleDrawTurns = variantDrawTurns[v];
}

//the four diagonals
static const int8_t dirX[4] = { -1, 1, 1, -1 };
static const int8_t dirY[4] = { 1, 1, -1, -1 };

//For every square and diagonal the square next to it, 0xFF off the board (a jump lands on the next one's
//next one), and the dark squares in order: the search looks these up rather than working out the board's
//edges and its colours again every time
static uint8_t stepTo[64][4];

static inline uint8_t JumpSquare(uint8_t s, uint8_t d)
{
	const uint8_t over = stepTo[s][d];
	return (over == 0xFF) ? 0xFF : stepTo[over][d];
}
uint8_t darkSquares[32];
//the diagonals a piece moves along: forward only for a man (down for the computer, which is diagonals
//0 and 1, up for the player, 2 and 3), all four for a king
static const uint8_t pieceDirs[6] = { 0, 0x0C, 0x0F, 0x03, 0x0F, 0 };

static void MakeTables(void)
{
	uint8_t n = 0;
	for (uint8_t s = 0; s < 64; s++)
	{
		const int8_t x = (int8_t)SQ_X(s), y = (int8_t)SQ_Y(s);
		if (IS_DARK(x, y))
			darkSquares[n++] = s;
		for (uint8_t d = 0; d < 4; d++)
		{
			const int8_t sx = (int8_t)(x + dirX[d]), sy = (int8_t)(y + dirY[d]);
			stepTo[s][d] = ((sx >= 0) && (sx < 8) && (sy >= 0) && (sy < 8)) ? SQ(sx, sy) : 0xFF;
		}
	}
}

void BoardReset(void)
{
	MakeTables();
	for (uint8_t y = 0; y < 8; y++)
		for (uint8_t x = 0; x < 8; x++)
			board[SQ(x, y)] = !IS_DARK(x, y) ? SQ_EMPTY : (y < ruleRows) ? CPU_PAWN : (y > 7 - ruleRows) ? HUMAN_PAWN : SQ_EMPTY;
}

static inline bool OnBoard(int8_t x, int8_t y)
{
	return (x >= 0) && (x < 8) && (y >= 0) && (y < 8);
}

static inline uint8_t KingOf(uint8_t piece)
{
	return (piece == HUMAN_PAWN) ? HUMAN_KING : (piece == CPU_PAWN) ? CPU_KING : piece;
}

//the diagonals a piece takes along
static inline uint8_t TakeDirs(uint8_t piece)
{
	return (IsKing(piece) || ruleMenBack) ? 0x0F : pieceDirs[piece];
}

//whether the piece on s is the other side's, and can be taken (a piece taken already can not)
static inline bool Takeable(uint8_t s, uint8_t player)
{
	const uint8_t owner = PieceOwner(board[s]);
	return owner && (owner != player);
}

PLATFORM_FAST_CODE bool SquareCanJump(uint8_t s)
{
	const uint8_t piece = board[s];
	const uint8_t player = PieceOwner(piece);
	const uint8_t dirs = TakeDirs(piece);
	const bool flies = IsKing(piece) && ruleFlying;
	for (uint8_t d = 0; d < 4; d++)
	{
		if (!(dirs & (1u << d)))
			continue;
		if (flies)
		{
			int8_t x = (int8_t)(SQ_X(s) + dirX[d]), y = (int8_t)(SQ_Y(s) + dirY[d]);
			while (OnBoard(x, y) && (board[SQ(x, y)] == SQ_EMPTY))
			{
				x = (int8_t)(x + dirX[d]);
				y = (int8_t)(y + dirY[d]);
			}
			if (!OnBoard(x, y) || !Takeable(SQ(x, y), player))
				continue;
			x = (int8_t)(x + dirX[d]);
			y = (int8_t)(y + dirY[d]);
			if (OnBoard(x, y) && (board[SQ(x, y)] == SQ_EMPTY))
				return true;
			continue;
		}
		const uint8_t to = JumpSquare(s, d);
		if ((to != 0xFF) && (board[to] == SQ_EMPTY) && Takeable(stepTo[s][d], player))
			return true;
	}
	return false;
}

PLATFORM_FAST_CODE bool SquareCanMove(uint8_t s)
{
	const uint8_t dirs = pieceDirs[board[s]];
	for (uint8_t d = 0; d < 4; d++)
	{
		if (!(dirs & (1u << d)))
			continue;
		const uint8_t to = stepTo[s][d];
		if ((to != 0xFF) && (board[to] == SQ_EMPTY))
			return true;
	}
	return false;
}

PLATFORM_FAST_CODE bool PlayerCanTake(uint8_t player)
{
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t s = darkSquares[n];
		if ((PieceOwner(board[s]) == player) && SquareCanJump(s))
			return true;
	}
	return false;
}

bool PlayerCanMove(uint8_t player)
{
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t s = darkSquares[n];
		if ((PieceOwner(board[s]) == player) && (SquareCanJump(s) || SquareCanMove(s)))
			return true;
	}
	return false;
}

uint8_t BitCount(uint32_t bits)
{
	uint8_t n = 0;
	while (bits)
	{
		bits &= bits - 1;
		n++;
	}
	return n;
}

// ---------------------------------------------------------------------------
// The turns a player can make
// ---------------------------------------------------------------------------

//the turns being written by GenerateTurns
static Turn* genOut;
static uint8_t genCount, genMax;

PLATFORM_FAST_CODE static void Emit(uint8_t from, uint8_t to, uint8_t crowned, uint32_t taken, uint32_t takenKings)
{
	if (genCount >= genMax)
		return;
	Turn* t = &genOut[genCount++];
	t->from = from;
	t->to = to;
	t->crowned = crowned;
	t->taken = taken;
	t->takenKings = takenKings;
}

PLATFORM_FAST_CODE static void Jumps(uint8_t from, uint8_t s, uint8_t player, uint32_t taken, uint32_t takenKings, uint8_t crowned);

//One take of the piece at s: over the piece at over, landing on to. Made on the board (the piece taken
//stays, marked taken, or goes at once in Thai draughts), the takes after it looked for, and taken back
PLATFORM_FAST_CODE static void JumpTo(uint8_t from, uint8_t s, uint8_t over, uint8_t to, uint8_t player, uint32_t taken, uint32_t takenKings, uint8_t crowned)
{
	const uint8_t piece = board[s];
	const uint8_t victim = board[over];
	const uint32_t bit = DARK_BIT(over);
	const uint32_t kings = IsKing(victim) ? (takenKings | bit) : takenKings;
	board[s] = SQ_EMPTY;
	board[over] = ruleRemoveNow ? SQ_EMPTY : SQ_TAKEN;
	board[to] = piece;
	if (IsMan(piece) && (SQ_Y(to) == CrownRow(player)))
	{
		if (ruleCrown == CROWN_STOPS)
			Emit(from, to, 1, taken | bit, kings);
		else if (ruleCrown == CROWN_GOES_ON_AS_KING)
		{
			board[to] = KingOf(piece);
			Jumps(from, to, player, taken | bit, kings, 1);
		}
		else
			Jumps(from, to, player, taken | bit, kings, crowned);
	}
	else
		Jumps(from, to, player, taken | bit, kings, crowned);
	board[to] = SQ_EMPTY;
	board[over] = victim;
	board[s] = piece;
}

//Every run of takes of the piece now at s, which started at from: each take is made on the board, the
//next ones looked for from where it lands, and taken back. A run ends when the piece can not take again
//(or, in English draughts and the like, when a man is crowned)
PLATFORM_FAST_CODE static void Jumps(uint8_t from, uint8_t s, uint8_t player, uint32_t taken, uint32_t takenKings, uint8_t crowned)
{
	const uint8_t piece = board[s];
	const uint8_t dirs = TakeDirs(piece);
	const bool flies = IsKing(piece) && ruleFlying;
	bool any = false;
	for (uint8_t d = 0; d < 4; d++)
	{
		if (!(dirs & (1u << d)))
			continue;
		if (flies)
		{
			//over the empty squares to the first piece, then the empty squares behind it
			int8_t x = (int8_t)(SQ_X(s) + dirX[d]), y = (int8_t)(SQ_Y(s) + dirY[d]);
			while (OnBoard(x, y) && (board[SQ(x, y)] == SQ_EMPTY))
			{
				x = (int8_t)(x + dirX[d]);
				y = (int8_t)(y + dirY[d]);
			}
			if (!OnBoard(x, y) || !Takeable(SQ(x, y), player))
				continue;
			const uint8_t over = SQ(x, y);
			x = (int8_t)(x + dirX[d]);
			y = (int8_t)(y + dirY[d]);
			//the squares it can land on; when it can take again from some of them it has to land on one
			//of those (in Thai and German draughts only the one right behind)
			const int8_t firstX = x, firstY = y;
			uint8_t lands = 0, goOn = 0;
			const uint8_t victim = board[over];
			board[s] = SQ_EMPTY;
			board[over] = ruleRemoveNow ? SQ_EMPTY : SQ_TAKEN;
			while (OnBoard(x, y) && (board[SQ(x, y)] == SQ_EMPTY))
			{
				const uint8_t to = SQ(x, y);
				board[to] = piece;
				if (SquareCanJump(to))
					goOn = (uint8_t)(goOn | (1u << lands));
				board[to] = SQ_EMPTY;
				lands++;
				if (ruleLandNext)
					break;
				x = (int8_t)(x + dirX[d]);
				y = (int8_t)(y + dirY[d]);
			}
			board[over] = victim;
			board[s] = piece;
			x = firstX;
			y = firstY;
			for (uint8_t i = 0; i < lands; i++)
			{
				if (!goOn || (goOn & (1u << i)))
				{
					any = true;
					JumpTo(from, s, over, SQ(x, y), player, taken, takenKings, crowned);
				}
				x = (int8_t)(x + dirX[d]);
				y = (int8_t)(y + dirY[d]);
			}
			continue;
		}
		const uint8_t to = JumpSquare(s, d);
		if ((to == 0xFF) || (board[to] != SQ_EMPTY) || !Takeable(stepTo[s][d], player))
			continue;
		any = true;
		JumpTo(from, s, stepTo[s][d], to, player, taken, takenKings, crowned);
	}
	if (!any && taken)
	{
		//a man that ends his move on the far row is crowned
		if (IsMan(piece) && (SQ_Y(s) == CrownRow(player)))
			crowned = 1;
		Emit(from, s, crowned, taken, takenKings);
	}
}

//Keeps only the takes the variant lets a player make out of the genCount written: the kings' when a king
//can take, the ones taking the most pieces, and of those the most kings
static void FilterTakes(void)
{
	if (ruleKingFirst)
	{
		bool king = false;
		for (uint8_t i = 0; i < genCount; i++)
			if (IsKing(board[genOut[i].from]))
				king = true;
		if (king)
		{
			uint8_t n = 0;
			for (uint8_t i = 0; i < genCount; i++)
				if (IsKing(board[genOut[i].from]))
					genOut[n++] = genOut[i];
			genCount = n;
		}
	}
	for (uint8_t pass = 0; pass < 2; pass++)
	{
		if ((pass == 0) ? !ruleMostPieces : !ruleMostKings)
			continue;
		uint8_t most = 0;
		for (uint8_t i = 0; i < genCount; i++)
		{
			const uint8_t c = BitCount((pass == 0) ? genOut[i].taken : genOut[i].takenKings);
			if (c > most)
				most = c;
		}
		uint8_t n = 0;
		for (uint8_t i = 0; i < genCount; i++)
			if (BitCount((pass == 0) ? genOut[i].taken : genOut[i].takenKings) == most)
				genOut[n++] = genOut[i];
		genCount = n;
	}
}

PLATFORM_FAST_CODE uint8_t GenerateTurns(uint8_t player, Turn* out, uint8_t max)
{
	genOut = out;
	genCount = 0;
	genMax = max;
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t s = darkSquares[n];
		if ((PieceOwner(board[s]) == player) && SquareCanJump(s))
			Jumps(s, s, player, 0, 0, 0);
	}
	if (genCount)
	{
		FilterTakes();
		return genCount;
	}
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t s = darkSquares[n];
		const uint8_t piece = board[s];
		if (PieceOwner(piece) != player)
			continue;
		if (IsKing(piece) && ruleFlying)
		{
			//a flying king to any empty square along a diagonal
			for (uint8_t d = 0; d < 4; d++)
			{
				int8_t x = (int8_t)(SQ_X(s) + dirX[d]), y = (int8_t)(SQ_Y(s) + dirY[d]);
				while (OnBoard(x, y) && (board[SQ(x, y)] == SQ_EMPTY))
				{
					Emit(s, SQ(x, y), 0, 0, 0);
					x = (int8_t)(x + dirX[d]);
					y = (int8_t)(y + dirY[d]);
				}
			}
			continue;
		}
		const uint8_t dirs = pieceDirs[piece];
		for (uint8_t d = 0; d < 4; d++)
		{
			if (!(dirs & (1u << d)))
				continue;
			const uint8_t to = stepTo[s][d];
			if ((to != 0xFF) && (board[to] == SQ_EMPTY))
				Emit(s, to, (IsMan(piece) && (SQ_Y(to) == CrownRow(player))) ? 1 : 0, 0, 0);
		}
	}
	return genCount;
}

PLATFORM_FAST_CODE void ApplyTurn(const Turn* t)
{
	uint8_t piece = board[t->from];
	board[t->from] = SQ_EMPTY;
	uint32_t taken = t->taken;
	for (uint8_t n = 0; taken; n++, taken >>= 1)
		if (taken & 1)
			board[darkSquares[n]] = SQ_EMPTY;
	board[t->to] = t->crowned ? KingOf(piece) : piece;
}

PLATFORM_FAST_CODE void UndoTurn(const Turn* t)
{
	uint8_t piece = board[t->to];
	if (t->crowned)
		piece = (piece == HUMAN_KING) ? HUMAN_PAWN : CPU_PAWN;
	board[t->to] = SQ_EMPTY;
	board[t->from] = piece;
	//what was taken was the other side's
	const bool human = (PieceOwner(piece) == PLAYER_HUMAN);
	uint32_t taken = t->taken, kings = t->takenKings;
	for (uint8_t n = 0; taken; n++, taken >>= 1, kings >>= 1)
		if (taken & 1)
			board[darkSquares[n]] = human ? ((kings & 1) ? CPU_KING : CPU_PAWN) : ((kings & 1) ? HUMAN_KING : HUMAN_PAWN);
}

// ---------------------------------------------------------------------------
// The squares of a turn, for showing it a take at a time and for the player picking them
// ---------------------------------------------------------------------------

static uint8_t findPathLen;

//the squares a piece can land on or fly over: empty, the square the turn started from (it is left), or
//in Thai draughts the square of a piece it took already (they go at once); left: the pieces not taken yet
static bool LandOn(const Turn* t, int8_t x, int8_t y, uint32_t left)
{
	const uint8_t s = SQ(x, y);
	if ((board[s] == SQ_EMPTY) || (s == t->from))
		return true;
	if (ruleRemoveNow && IS_DARK(x, y))
	{
		const uint32_t bit = DARK_BIT(s);
		return (t->taken & bit) && !(left & bit);
	}
	return false;
}

//The path of a run of takes, looked for again: takes of only the turn's pieces (the ones already taken
//block, except in Thai draughts) that end where it does with all of them taken. king: whether the piece
//is a king by now
static bool FindPath(const Turn* t, uint8_t s, uint32_t left, uint8_t* path, uint8_t n, bool king, uint8_t player)
{
	path[n] = s;
	if (!left)
	{
		if (s != t->to)
			return false;
		findPathLen = (uint8_t)(n + 1);
		return true;
	}
	if (n >= 14)
		return false;
	const bool flies = king && ruleFlying;
	for (uint8_t d = 0; d < 4; d++)
	{
		int8_t x = (int8_t)(SQ_X(s) + dirX[d]), y = (int8_t)(SQ_Y(s) + dirY[d]);
		if (flies)
			while (OnBoard(x, y) && LandOn(t, x, y, left))
			{
				x = (int8_t)(x + dirX[d]);
				y = (int8_t)(y + dirY[d]);
			}
		if (!OnBoard(x, y) || !IS_DARK(x, y))
			continue;
		const uint32_t bit = DARK_BIT(SQ(x, y));
		if (!(left & bit))
			continue;
		x = (int8_t)(x + dirX[d]);
		y = (int8_t)(y + dirY[d]);
		while (OnBoard(x, y) && LandOn(t, x, y, left ^ bit))
		{
			const uint8_t to = SQ(x, y);
			const bool k = king || ((ruleCrown == CROWN_GOES_ON_AS_KING) && (SQ_Y(to) == CrownRow(player)));
			if (FindPath(t, to, left ^ bit, path, (uint8_t)(n + 1), k, player))
				return true;
			if (!flies || ruleLandNext)
				break;
			x = (int8_t)(x + dirX[d]);
			y = (int8_t)(y + dirY[d]);
		}
	}
	return false;
}

uint8_t TurnPath(const Turn* t, uint8_t* path)
{
	path[0] = t->from;
	path[1] = t->to;
	if (!t->taken)
		return 2;
	const uint8_t piece = board[t->from];
	findPathLen = 2;
	if (!FindPath(t, t->from, t->taken, path, 0, IsKing(piece), PieceOwner(piece)))
	{
		path[0] = t->from;
		path[1] = t->to;
		return 2;
	}
	return findPathLen;
}

PLATFORM_FAST_CODE void CountPieces(uint8_t* human, uint8_t* cpu)
{
	*human = 0;
	*cpu = 0;
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t owner = PieceOwner(board[darkSquares[n]]);
		if (owner == PLAYER_HUMAN)
			(*human)++;
		else if (owner == PLAYER_CPU)
			(*cpu)++;
	}
}

PLATFORM_FAST_CODE bool GameEndedWith(uint8_t human, uint8_t cpu)
{
	if ((human == 0) || (cpu == 0))
		return true;
	//in giveaway one piece each goes on: each wants to lose it
	if (ruleGiveaway)
		return false;
	return (human == 1) && (cpu == 1) && !PlayerCanTake(PLAYER_HUMAN) && !PlayerCanTake(PLAYER_CPU);
}

PLATFORM_FAST_CODE bool GameEnded(void)
{
	uint8_t human, cpu;
	CountPieces(&human, &cpu);
	return GameEndedWith(human, cpu);
}
