#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "Platform.h"
#include "Defines.h"
#include "Board.h"
#include "Ai.h"

#define VALUE_MIN (-2147483647L - 1)
#define VALUE_MAX 2147483647L

//Every list of turns of the search, one after the other, its own turns (the most it looks at) and the
//positions of the game it remembers. A list that does not fit any more is cut short. They are asked of
//the heap once, the biggest of these sets there is room for with HEAP_RESERVE left for the stack: a
//device short of memory like the CHGame gets the small one, and searches a little less wide
#define AI_SETS 3
static const uint16_t setStack[AI_SETS] = { 320, 160, 72 };
static const uint8_t setRoot[AI_SETS] = { 64, 64, 48 };
static const uint8_t setHistory[AI_SETS] = { 160, 96, 48 };
#define HEAP_RESERVE 1024
//how many moves further than its depth the search follows a run of takes, and so the most positions it
//has open at once
#define CAPTURE_PLIES 6
#define MAX_PLY 16

//The time it thinks: a slice of a logic step every AiStep (60% of it); after AI_DEEPEN_US (a fifth of
//AI_HARD_US: a round takes several times as long as the one before) it starts no deeper round, and after
//AI_HARD_US it gives the round it is in up and plays what the last whole one found
#define AI_SLICE_US ((1000000UL / LOGIC_RATE) * 6 / 10)
#define AI_DEEPEN_US (AI_HARD_US / 5)
#define AI_HARD_US 8000000UL
//Some devices' clocks only move on once a frame (the libretro core's and the web version's): where the
//clock has not moved after this many positions looked at in a slice, the slice ends, and the time it has
//thought counts at least a logic step for every AiStep
#define AI_SLICE_NODES 3000u
#define AI_STEP_US (1000000UL / LOGIC_RATE)

static Turn* stack = NULL;
static Turn* rootTurns = NULL;
static int32_t* rootValues = NULL;
static int32_t* doneValues = NULL;
static uint16_t* historyHash = NULL;
static uint16_t stackTurns = 0;
static uint8_t rootTurnsMax = 0, historySize = 0;
static uint8_t historyCount = 0;
static uint8_t shownBoard[64];

static uint16_t stackTop = 0;
static uint8_t rootCount = 0, rootNext = 0;
static int32_t bestValue, doneBest;
static int16_t bestIndex = -1;
static uint8_t searchDepth = 3, roundDepth = 1, doneDepth = 0;
static bool useJumps = true;
//the pieces each side has on the board being searched, kept up to date as turns are tried and taken back
static uint8_t humanLeft, cpuLeft;

//when it started thinking, the slice it is in, the AiSteps so far, the positions looked at in this slice,
//and whether it gave up
static uint32_t startUs, sliceUs, aiSteps;
static uint16_t sliceNodes;
static bool giveUp = false;

//how long it has thought: by the clock, but at least a logic step an AiStep
static uint32_t Thought(uint32_t now)
{
	const uint32_t byClock = (uint32_t)(now - startUs);
	const uint32_t bySteps = aiSteps * AI_STEP_US;
	return (byClock > bySteps) ? byClock : bySteps;
}

// ---------------------------------------------------------------------------
// The board's value
// ---------------------------------------------------------------------------

//how far a king is from the middle (how far a man got is his row)
static inline int32_t KingPlace(uint8_t s)
{
	const uint8_t x = SQ_X(s), y = SQ_Y(s);
	return ((y >= 3) && (y <= 4)) ? (((x <= 1) || (x >= 6)) ? 3 : 4) : ((y < 3) ? y : (7 - y));
}

//how close a king is to the nearest of some pieces, in king steps (high is close)
static int32_t Closeness(uint8_t king, const uint8_t* squares, uint8_t count)
{
	uint8_t best = 14;
	for (uint8_t i = 0; i < count; i++)
	{
		const uint8_t dx = (uint8_t)((SQ_X(king) > SQ_X(squares[i])) ? SQ_X(king) - SQ_X(squares[i]) : SQ_X(squares[i]) - SQ_X(king));
		const uint8_t dy = (uint8_t)((SQ_Y(king) > SQ_Y(squares[i])) ? SQ_Y(king) - SQ_Y(squares[i]) : SQ_Y(squares[i]) - SQ_Y(king));
		const uint8_t d = (dx > dy) ? dx : dy;
		if (d < best)
			best = d;
	}
	return 14 - best;
}

//The Playdate version's EvaluateBord, good for the computer high, with men guarding their back row,
//trading down when ahead, and in an ending the kings of the side that is ahead going after the other
//side's pieces. With giveaway on it is the other way round
PLATFORM_FAST_CODE static int32_t Evaluate(void)
{
	int32_t value = 0;
	int16_t humanPawns = 0, humanKings = 0, cpuPawns = 0, cpuKings = 0;
	int16_t humanJumps = 0, humanMoves = 0, cpuJumps = 0, cpuMoves = 0;
	uint8_t cpuSquares[12], humanSquares[12];
	uint8_t nCpu = 0, nHuman = 0;
	for (uint8_t n = 0; n < 32; n++)
	{
		const uint8_t s = darkSquares[n];
		const uint8_t p = board[s];
		if (p == SQ_EMPTY)
			continue;
		const bool human = (PieceOwner(p) == PLAYER_HUMAN);
		if (useJumps)
		{
			if (SquareCanJump(s))
			{
				if (human) humanJumps++; else cpuJumps++;
			}
			else if (SquareCanMove(s))
			{
				if (human) humanMoves++; else cpuMoves++;
			}
		}
		switch (p)
		{
			case HUMAN_PAWN: humanPawns++; value -= 7 - SQ_Y(s); if (SQ_Y(s) == 7) value -= 4; break;
			case HUMAN_KING: humanKings++; value -= KingPlace(s); break;
			case CPU_PAWN: cpuPawns++; value += SQ_Y(s); if (SQ_Y(s) == 0) value += 4; break;
			default: cpuKings++; value += KingPlace(s); break;
		}
		if (human)
		{
			if (nHuman < 12)
				humanSquares[nHuman++] = s;
		}
		else if (nCpu < 12)
			cpuSquares[nCpu++] = s;
	}
	//a king that flies is worth three men, one that does not two
	const int32_t kingValue = ruleFlying ? 120 : 80;
	value += (int32_t)(cpuPawns - humanPawns) * 40 + (int32_t)(cpuKings - humanKings) * kingValue;
	if (useJumps)
	{
		value -= humanJumps ? humanJumps * 3 : humanMoves;
		value += cpuJumps ? cpuJumps * 3 : cpuMoves;
	}
	//the side that is ahead trades down, and in an ending its kings go after the other side's pieces
	const int32_t material = (int32_t)(cpuPawns * 2 + cpuKings * 3) - (int32_t)(humanPawns * 2 + humanKings * 3);
	const int32_t total = cpuPawns + cpuKings + humanPawns + humanKings;
	if (material > 0)
		value += (24 - total) * 3;
	else if (material < 0)
		value -= (24 - total) * 3;
	if (ruleGiveaway)
		return -value;
	if (total <= 10)
	{
		for (uint8_t i = 0; i < nCpu; i++)
			if ((material > 0) && IsKing(board[cpuSquares[i]]))
				value += Closeness(cpuSquares[i], humanSquares, nHuman) * 2;
		for (uint8_t i = 0; i < nHuman; i++)
			if ((material < 0) && IsKing(board[humanSquares[i]]))
				value -= Closeness(humanSquares[i], cpuSquares, nCpu) * 2;
	}
	return value;
}

// ---------------------------------------------------------------------------
// The search, without calling itself: every position being looked at keeps its own entry in these, so
// the search can stop when its slice of time is used up and go on where it was the next time. depth is
// what is left to look ahead, the turns its list on the stack of turns from base, count of them, the
// one being tried and the pieces it took, alpha and beta as usual, and whose turn it is
// ---------------------------------------------------------------------------

static uint16_t nodeBase[MAX_PLY];
static uint8_t nodeCount[MAX_PLY], nodeNext[MAX_PLY], nodeTaken[MAX_PLY], nodeCpu[MAX_PLY];
static int8_t nodeDepth[MAX_PLY];
static int32_t nodeAlpha[MAX_PLY], nodeBeta[MAX_PLY];
static int8_t nodeTop = -1;
static int32_t leafValue = 0, rootValue = 0;
static bool rootRunning = false;

//Starts looking at the position on the board: true when it has turns to think through (it gets an
//entry), false when its value is known at once (leafValue). Past its depth the search goes on while the
//side to move has a take to make (it has to make it), so it never judges a board in the middle of an
//exchange
PLATFORM_FAST_CODE static bool OpenNode(int8_t depth, int32_t alpha, int32_t beta, bool cpu)
{
	const uint8_t player = cpu ? PLAYER_CPU : PLAYER_HUMAN;
	if (GameEndedWith(humanLeft, cpuLeft) || (nodeTop >= MAX_PLY - 1) ||
		((depth <= 0) && ((depth <= -CAPTURE_PLIES) || !PlayerCanTake(player))))
	{
		leafValue = Evaluate();
		return false;
	}
	const uint16_t base = stackTop;
	const uint8_t n = GenerateTurns(player, &stack[base], (uint8_t)((stackTurns - base > 255) ? 255 : stackTurns - base));
	if (n == 0)
	{
		leafValue = Evaluate();
		return false;
	}
	stackTop = (uint16_t)(base + n);
	nodeTop++;
	nodeBase[nodeTop] = base;
	nodeCount[nodeTop] = n;
	nodeNext[nodeTop] = 0;
	nodeAlpha[nodeTop] = alpha;
	nodeBeta[nodeTop] = beta;
	nodeDepth[nodeTop] = depth;
	nodeCpu[nodeTop] = cpu;
	return true;
}

static void ChildDone(int32_t v);

//the position on top is done, worth v: back to the one before it
static void CloseNode(int32_t v)
{
	stackTop = nodeBase[nodeTop];
	nodeTop--;
	if (nodeTop < 0)
	{
		rootValue = v;
		rootRunning = false;
		return;
	}
	ChildDone(v);
}

//The turn the position on top was trying is worth v: taken back, and alpha or beta moved. When the rest
//of its turns can not change its value it is done
static void ChildDone(int32_t v)
{
	const int8_t k = nodeTop;
	UndoTurn(&stack[nodeBase[k] + nodeNext[k]]);
	if (nodeCpu[k])
	{
		humanLeft = (uint8_t)(humanLeft + nodeTaken[k]);
		if (v > nodeAlpha[k])
			nodeAlpha[k] = v;
		if (nodeAlpha[k] > nodeBeta[k])
		{
			CloseNode(nodeBeta[k]);
			return;
		}
	}
	else
	{
		cpuLeft = (uint8_t)(cpuLeft + nodeTaken[k]);
		if (v < nodeBeta[k])
			nodeBeta[k] = v;
		if (nodeBeta[k] < nodeAlpha[k])
		{
			CloseNode(nodeAlpha[k]);
			return;
		}
	}
	nodeNext[k]++;
}

//Takes back every turn the search has on the board, giving the turn of its own being looked at up
static void AbandonSearch(void)
{
	for (int8_t k = (int8_t)(nodeTop - 1); k >= 0; k--)
		UndoTurn(&stack[nodeBase[k] + nodeNext[k]]);
	nodeTop = -1;
	stackTop = 0;
	rootRunning = false;
}

//whether the slice is used up (and whether it has to give up), looked at now and then: the clock is not
//free on every device
static uint8_t clockCount = 0;
static bool TimeUp(void)
{
	//a clock that has not moved since the slice began only moves once a frame: then the positions count
	if (++sliceNodes >= AI_SLICE_NODES)
	{
		if (Platform_Micros() == sliceUs)
			return true;
		sliceNodes = 0;
	}
	if (++clockCount & 15)
		return false;
	const uint32_t now = Platform_Micros();
	if (Thought(now) > AI_HARD_US)
		giveUp = true;
	return giveUp || ((uint32_t)(now - sliceUs) > AI_SLICE_US);
}

//the search goes on until it is done (true) or its slice of time is used up
static bool RunSearch(void)
{
	while (rootRunning)
	{
		if (TimeUp())
		{
			if (giveUp)
			{
				AbandonSearch();
				return true;
			}
			return false;
		}
		const int8_t k = nodeTop;
		if (nodeNext[k] >= nodeCount[k])
		{
			//every turn tried: the best the side to move can get
			CloseNode(nodeCpu[k] ? nodeAlpha[k] : nodeBeta[k]);
			continue;
		}
		const Turn* t = &stack[nodeBase[k] + nodeNext[k]];
		const uint8_t taken = BitCount(t->taken);
		nodeTaken[k] = taken;
		ApplyTurn(t);
		if (nodeCpu[k])
			humanLeft = (uint8_t)(humanLeft - taken);
		else
			cpuLeft = (uint8_t)(cpuLeft - taken);
		if (!OpenNode((int8_t)(nodeDepth[k] - 1), nodeAlpha[k], nodeBeta[k], !nodeCpu[k]))
			ChildDone(leafValue);
	}
	return true;
}

// ---------------------------------------------------------------------------
// The positions of the game so far, for not going round in circles
// ---------------------------------------------------------------------------

static uint16_t BoardHash(void)
{
	uint32_t h = 0;
	for (uint8_t n = 0; n < 32; n++)
		h = h * 7u + board[darkSquares[n]] + 1u;
	return (uint16_t)(h ^ (h >> 16));
}

//the bytes a set takes
static uint32_t SetBytes(uint8_t i)
{
	return (uint32_t)sizeof(Turn) * (setStack[i] + setRoot[i]) + (uint32_t)sizeof(int32_t) * 2u * setRoot[i] +
		(uint32_t)sizeof(uint16_t) * setHistory[i];
}

static void AiAlloc(void)
{
	if (stack)
		return;
	const uint32_t freeHeap = Platform_FreeHeap();
	uint8_t set = 0;
	while ((set < AI_SETS - 1) && (SetBytes(set) + HEAP_RESERVE > freeHeap))
		set++;
	stackTurns = setStack[set];
	rootTurnsMax = setRoot[set];
	historySize = setHistory[set];
	stack = (Turn*)malloc(sizeof(Turn) * (stackTurns + rootTurnsMax));
	rootValues = (int32_t*)malloc(sizeof(int32_t) * 2u * rootTurnsMax);
	historyHash = (uint16_t*)malloc(sizeof(uint16_t) * historySize);
	if (!stack || !rootValues || !historyHash)
	{
		free(stack);
		free(rootValues);
		free(historyHash);
		stack = NULL;
		rootValues = NULL;
		historyHash = NULL;
		stackTurns = 0;
		return;
	}
	rootTurns = &stack[stackTurns];
	doneValues = &rootValues[rootTurnsMax];
}

Turn* AiTurnBuffer(uint8_t* capacity)
{
	AiAlloc();
	*capacity = (uint8_t)((stackTurns > 255) ? 255 : stackTurns);
	return stack;
}

void ResetHistory(void)
{
	historyCount = 0;
}

void AddHistory(void)
{
	AiAlloc();
	if (!historyHash)
		return;
	if (historyCount >= historySize)
	{
		//the oldest quarter forgotten
		const uint8_t drop = (uint8_t)(historySize >> 2);
		memmove(historyHash, &historyHash[drop], sizeof(uint16_t) * (historySize - drop));
		historyCount = (uint8_t)(historySize - drop);
	}
	historyHash[historyCount++] = BoardHash();
}

static uint8_t TimesSeen(uint16_t h)
{
	uint8_t n = 0;
	for (uint8_t i = 0; i < historyCount; i++)
		if (historyHash[i] == h)
			n++;
	return n;
}

// ---------------------------------------------------------------------------
// Its own turns, round after round
// ---------------------------------------------------------------------------

static void StartRound(uint8_t depth)
{
	roundDepth = depth;
	rootNext = 0;
	rootRunning = false;
	nodeTop = -1;
	bestIndex = -1;
	bestValue = VALUE_MIN;
	for (uint8_t i = 0; i < rootCount; i++)
		rootValues[i] = VALUE_MIN;
}

//A round is done: its values kept, and its best turn put first, to be looked at first in the next
static void EndRound(void)
{
	if (bestIndex > 0)
	{
		const Turn t = rootTurns[bestIndex];
		const int32_t v = rootValues[bestIndex];
		for (int16_t i = bestIndex; i > 0; i--)
		{
			rootTurns[i] = rootTurns[i - 1];
			rootValues[i] = rootValues[i - 1];
		}
		rootTurns[0] = t;
		rootValues[0] = v;
		bestIndex = 0;
	}
	memcpy(doneValues, rootValues, sizeof(int32_t) * rootCount);
	doneBest = bestValue;
	doneDepth = roundDepth;
}

const uint8_t* AiShownBoard(void)
{
	return shownBoard;
}

void AiStart(uint8_t depth, bool jumpHeuristic)
{
	memcpy(shownBoard, board, sizeof(shownBoard));
	AiAlloc();
	rootCount = 0;
	doneDepth = 0;
	giveUp = false;
	aiSteps = 0;
	startUs = Platform_Micros();
	if (!stack)
		return;
	searchDepth = depth;
	useJumps = jumpHeuristic;
	stackTop = 0;
	rootCount = GenerateTurns(PLAYER_CPU, rootTurns, rootTurnsMax);
	StartRound(1);
}

bool AiStep(void)
{
	sliceUs = Platform_Micros();
	clockCount = 0;
	sliceNodes = 0;
	aiSteps++;
	if (!stack)
		return true;
	while (!giveUp)
	{
		if (rootNext >= rootCount)
		{
			//a round done: another, deeper, while there is time for it
			EndRound();
			//a round takes several times as long as the one before it: one that would not end in time is
			//not started
			if ((roundDepth >= searchDepth) || (rootCount <= 1) || (Thought(Platform_Micros()) > AI_DEEPEN_US))
				return true;
			StartRound((uint8_t)(roundDepth + 1));
		}
		const Turn* t = &rootTurns[rootNext];
		if (!rootRunning)
		{
			if (TimeUp())
			{
				if (giveUp)
					break;
				return false;
			}
			CountPieces(&humanLeft, &cpuLeft);
			ApplyTurn(t);
			humanLeft = (uint8_t)(humanLeft - BitCount(t->taken));
			//The best so far (one below it) as the floor of the search: a turn that can not reach it is
			//given up as soon as that is certain, and a turn as good as the best gets its true value, to
			//pick between the equally good ones
			nodeTop = -1;
			rootRunning = OpenNode((int8_t)roundDepth, (bestIndex < 0) ? VALUE_MIN : bestValue - 1, VALUE_MAX, false);
			if (!rootRunning)
				rootValue = leafValue;
		}
		if (!RunSearch())
			return false;
		if (giveUp)
		{
			UndoTurn(t);
			break;
		}
		//ahead, it does not go back to a position the game has had
		const uint8_t seen = TimesSeen(BoardHash());
		if (seen && (Evaluate() > 0))
			rootValue -= 40 * (int32_t)seen;
		UndoTurn(t);
		rootValues[rootNext] = rootValue;
		if ((bestIndex < 0) || (rootValue > bestValue))
		{
			bestValue = rootValue;
			bestIndex = rootNext;
		}
		rootNext++;
	}
	//the round given up: the last whole round's best played (the first turn when not even the first
	//round is done)
	if (!doneDepth && rootCount)
	{
		for (uint8_t i = 0; i < rootCount; i++)
			doneValues[i] = VALUE_MIN;
		doneValues[0] = 0;
		doneBest = 0;
		doneDepth = 1;
	}
	return true;
}

//The turn picked: one of the best of the last whole round, at random, so it does not play the same game
//every time
bool AiResult(Turn* best)
{
	if (!rootCount || !doneDepth)
		return false;
	uint32_t count = 0;
	for (uint8_t i = 0; i < rootCount; i++)
		if (doneValues[i] == doneBest)
			count++;
	if (!count)
	{
		*best = rootTurns[0];
		return true;
	}
	uint32_t pick = (uint32_t)rand() % count;
	for (uint8_t i = 0; i < rootCount; i++)
		if (doneValues[i] == doneBest)
		{
			if (!pick)
			{
				*best = rootTurns[i];
				return true;
			}
			pick--;
		}
	*best = rootTurns[0];
	return true;
}
