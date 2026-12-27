#include <string.h>
#include <stdio.h>
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Game.h"
#include "SaveData.h"
#include "Platform.h"

// ===========================================================================
// The game
//
// Everything lives in world coordinates, pixels counted from where the cave started, and the
// camera is what moves: the cave, the blocks and the squares stay where they were made and the
// screen slides over them. Positions that move by fractions of a pixel are fixed point, FP_ONE to
// a pixel. y is counted from the top of the cave, PLAY_TOP below the top of the screen.
// ===========================================================================

//the camera, the world x of the left edge of the screen, in fixed point
static uint32_t camFP;
//how far the camera moves a frame, in fixed point
static int32_t tunnelSpeedFP;
static int tunnelSpeedSteps;
static int speedTarget;
//the opening new slices of cave get, narrowing in modes A and D
static int tunnelGap;

//The cave, one slice per TUNNEL_SECTION_WIDTH pixels of the world: slice k covers world x from
//k * TUNNEL_SECTION_WIDTH and its opening runs from secTop down to (not including) secBottom. The
//slices on screen and a few on either side are kept, in a ring indexed by k % MAX_SECTIONS
static uint8_t secTop[MAX_SECTIONS];
static uint8_t secBottom[MAX_SECTIONS];
//the next slice to make, and the first one still on screen
static uint32_t nextSection;
static uint32_t firstSection;

typedef struct Thing Thing;
struct Thing
{
	uint32_t x;       //world x of the left edge
	int16_t y;        //cave y of the top edge
	uint8_t used;
};

static Thing obstacles[MAX_OBSTACLES];
static Thing collectibles[MAX_COLLECTIBLES];
//where the last block and square were put, the next follows a spacing further on
static uint32_t lastObstacleX, lastCollectibleX;
static bool anyObstacle, anyCollectible;

//the worm's head, cave y of its middle, and how fast it climbs (negative: falls), fixed point
static int32_t playerYFP;
static int32_t playerSpeedFP;

//The trail: the worm's y at every world column it passed, 0xFF where it has not been yet. Only the
//columns between the left edge of the screen and the head are ever read, far fewer than the ring
//holds
#define TRAIL_SIZE 128
static uint8_t trailY[TRAIL_SIZE];
//the last world column written into the trail
static uint32_t trailLast;

uint16_t score = 0;
//the level the current game is: 1 to MAX_LEVEL or a random one above them
static uint32_t level = 1;
static bool playing = false;
static int startDelay = 0;
//frames since the worm crashed, the menu waits a moment so the crash can be seen
static int crashFrames = 0;
//true while the cave on screen has to be drawn again
static bool playfieldDirty = true;

// ===========================================================================
// Sound: a short list of tones played one after the other, a frame each
// ===========================================================================

static const uint16_t* soundSeq = NULL;
static uint8_t soundPos = 0;

//every list ends with 0, SND_REST is a frame of silence
#define SND_REST 1
static const uint16_t sndGo[] = { 523, 523, 784, 784, 1047, 1047, 0 };
static const uint16_t sndCrash[] = { 400, 340, 290, 250, 210, 180, 150, 130, 110, 95, 80, 70, 0 };
static const uint16_t sndCollect[] = { 1319, 1568, 0 };
static const uint16_t sndSpeed[] = { 660, 880, 1100, 0 };
static const uint16_t sndHighScore[] = { 784, 784, 988, 988, 1175, 1175, 1568, 1568, 1568, 0 };

static void PlaySound(const uint16_t* seq)
{
	soundSeq = seq;
	soundPos = 0;
}

void ProcessSound()
{
	if (!soundSeq)
		return;
	uint16_t freq = soundSeq[soundPos];
	//the end of the list: nothing past it is read
	if (!freq)
	{
		soundSeq = NULL;
		return;
	}
	//a tone a little longer than the frame, so one frame runs into the next without a gap
	if (freq != SND_REST)
		Platform_PlayTone(freq, (uint16_t)(1000 / FRAMERATE + 10));
	//the lists have a tone per 1/30 of a second, at a lower frame rate a frame moves on that many
	//entries, never past the 0 that ends the list
	for (int i = 0; (i < 30 / FRAMERATE) && soundSeq[soundPos]; i++)
		soundPos++;
}

// ===========================================================================
// The cave
// ===========================================================================

//the slice that covers world column x
static inline uint8_t SectionIndex(uint32_t x)
{
	return (uint8_t)((x / TUNNEL_SECTION_WIDTH) % MAX_SECTIONS);
}

//The next slice, up to TUNNEL_SPACER higher or lower than the one before it. The original keeps the
//top wall above the height of the opening, which on a screen this low would leave the cave hugging
//the top: here the opening can go anywhere between the top and the bottom
static void MakeSection(void)
{
	int top;
	if (nextSection == 0)
		top = WormRandInt(0, PLAY_HEIGHT - tunnelGap + 1);
	else
	{
		uint8_t prev = (uint8_t)((nextSection - 1) % MAX_SECTIONS);
		top = WormRandInt(secTop[prev] - TUNNEL_SPACER, secTop[prev] + TUNNEL_SPACER + 1);
	}
	if (top < 0)
		top = 0;
	if (top > PLAY_HEIGHT - tunnelGap)
		top = PLAY_HEIGHT - tunnelGap;
	uint8_t idx = (uint8_t)(nextSection % MAX_SECTIONS);
	secTop[idx] = (uint8_t)top;
	secBottom[idx] = (uint8_t)(top + tunnelGap);
	nextSection++;
}

//makes slices up to world column x
static void MakeTunnelUpTo(uint32_t x)
{
	while (nextSection * TUNNEL_SECTION_WIDTH <= x)
		MakeSection();
}

//the narrowest the opening is over world columns x to x + w - 1
static void OpeningOver(uint32_t x, int w, int* top, int* bottom)
{
	*top = 0;
	*bottom = PLAY_HEIGHT;
	for (uint32_t c = x; c < x + (uint32_t)w; c++)
	{
		uint8_t s = SectionIndex(c);
		if (secTop[s] > *top)
			*top = secTop[s];
		if (secBottom[s] < *bottom)
			*bottom = secBottom[s];
	}
}

//one slice went off the left of the screen: it scores, and the modes that narrow or speed up do so
static void SectionPassed(void)
{
	if (score < 65535)
		score++;
	int slot = HighScoreSlot();
	if (score > highScores[gameMode][slot])
		highScores[gameMode][slot] = score;

	//A and D narrow
	if ((gameMode == 0) || (gameMode == 3))
		if ((tunnelGap > MIN_GAP) && ((unsigned)score % GAP_SHRINK_SECTIONS == 0))
			tunnelGap--;

	//B, C and D speed up
	if ((gameMode == 1) || (gameMode == 2) || (gameMode == 3))
		//unsigned, so it is never the signed division helper the META's web emulators get wrong
		if ((unsigned)score % (unsigned)speedTarget == 0)
		{
			tunnelSpeedSteps++;
			tunnelSpeedFP = tunnelSpeedSteps * SPEED_STEP_FP;
			speedTarget *= 2;
			PlaySound(sndSpeed);
		}
}

// ===========================================================================
// Blocks and squares
// ===========================================================================

static void AddThing(Thing* list, int count, uint32_t x, int y)
{
	for (int i = 0; i < count; i++)
		if (!list[i].used)
		{
			list[i].x = x;
			list[i].y = (int16_t)y;
			list[i].used = 1;
			return;
		}
}

//the blocks of modes A and C and the squares of mode E come in at the right edge of the screen,
//a spacing apart
static void SpawnThings(uint32_t camPix)
{
	uint32_t right = camPix + WINDOW_WIDTH;
	if ((gameMode == 0) || (gameMode == 2))
	{
		uint32_t spacing = (gameMode == 0) ? OBSTACLE_SPACING_A : OBSTACLE_SPACING_C;
		if (!anyObstacle || (right >= lastObstacleX + spacing))
		{
			int top, bottom;
			OpeningOver(right, OBSTACLE_WIDTH, &top, &bottom);
			int y = top + WormRandInt(OBSTACLE_SPACE_FROM_TUNNEL, bottom - top - OBSTACLE_HEIGHT - OBSTACLE_SPACE_FROM_TUNNEL + 1);
			AddThing(obstacles, MAX_OBSTACLES, right, y);
			lastObstacleX = right;
			anyObstacle = true;
		}
	}
	if (gameMode == 4)
	{
		if (!anyCollectible || (right >= lastCollectibleX + COLLECTIBLE_SPACING))
		{
			int top, bottom;
			OpeningOver(right, COLLECTIBLE_SIZE, &top, &bottom);
			int y = top + WormRandInt(COLLECTIBLE_SPACE_FROM_TUNNEL, bottom - top - COLLECTIBLE_SIZE - COLLECTIBLE_SPACE_FROM_TUNNEL + 1);
			AddThing(collectibles, MAX_COLLECTIBLES, right, y);
			lastCollectibleX = right;
			anyCollectible = true;
		}
	}
}

static inline bool Overlaps(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh)
{
	return (ax < bx + bw) && (bx < ax + aw) && (ay < by + bh) && (by < ay + ah);
}

// ===========================================================================
// Setting up and playing
// ===========================================================================

int HighScoreSlot()
{
	return (level <= MAX_LEVEL) ? (int)level : 0;
}

void ResetGame(bool play)
{
	//the level: a fixed one, one of the fixed ones at random (RND1) or one above them (RND2)
	if (selLevel == LEVEL_RND1)
	{
		WormSrand(Platform_RandomSeed());
		level = (uint32_t)WormRandInt(1, MAX_LEVEL + 1);
	}
	else if (selLevel == LEVEL_RND2)
	{
		WormSrand(Platform_RandomSeed());
		level = (uint32_t)WormRandInt(MAX_LEVEL + 1, 30000);
	}
	else
		level = (uint32_t)selLevel;
	//the mode goes into the seed as well, so A and B of the same level are not the same cave
	WormSrand(level * 7919u + (uint32_t)gameMode);

	camFP = 0;
	tunnelSpeedSteps = START_TUNNEL_SPEED;
	tunnelSpeedFP = tunnelSpeedSteps * SPEED_STEP_FP;
	speedTarget = START_SPEED_TARGET;
	tunnelGap = START_GAP;
	nextSection = 0;
	firstSection = 0;
	MakeTunnelUpTo(WINDOW_WIDTH + OBSTACLE_WIDTH + TUNNEL_SECTION_WIDTH);

	memset(obstacles, 0, sizeof(obstacles));
	memset(collectibles, 0, sizeof(collectibles));
	anyObstacle = false;
	anyCollectible = false;

	//the head starts in the middle of the opening where it flies
	uint8_t s = SectionIndex(PLAYER_X);
	playerYFP = (int32_t)(((unsigned)secTop[s] + secBottom[s]) / 2u) << FP_SHIFT;
	playerSpeedFP = 0;
	memset(trailY, 0xFF, sizeof(trailY));
	trailLast = PLAYER_X;
	trailY[PLAYER_X % TRAIL_SIZE] = (uint8_t)(playerYFP >> FP_SHIFT);

	score = 0;
	crashFrames = 0;
	playing = play;
	startDelay = play ? START_DELAY : 0;
	playfieldDirty = true;
	ForgetPlayfield();
}

static void Crash(void)
{
	playing = false;
	crashFrames = 0;
	playfieldDirty = true;
	saveSaveState();
	int slot = HighScoreSlot();
	//a crash that set the high score plays a tune instead
	if ((score > 0) && (score == highScores[gameMode][slot]))
		PlaySound(sndHighScore);
	else
		PlaySound(sndCrash);
}

//The head with its middle at world column x and cave row py: true when it hit the edge of the
//cave, a wall or a block. A square it touches is collected
static bool HeadHits(uint32_t x, int py)
{
	//out of the cave at the top or the bottom
	if ((py < 0) || (py >= PLAY_HEIGHT))
		return true;

	//the head is PLAYER_SIZE square around x, py
	const int half = PLAYER_SIZE / 2;
	const int hx = (int)x - half;
	const int hy = py - half;

	//the walls over the columns the head covers
	for (int c = 0; c < PLAYER_SIZE; c++)
	{
		uint8_t s = SectionIndex((uint32_t)(hx + c));
		if ((hy < secTop[s]) || (hy + PLAYER_SIZE > secBottom[s]))
			return true;
	}

	if ((gameMode == 0) || (gameMode == 2))
		for (int i = 0; i < MAX_OBSTACLES; i++)
			if (obstacles[i].used && Overlaps(hx, hy, PLAYER_SIZE, PLAYER_SIZE, (int)obstacles[i].x, obstacles[i].y, OBSTACLE_WIDTH, OBSTACLE_HEIGHT))
				return true;

	if (gameMode == 4)
		for (int i = 0; i < MAX_COLLECTIBLES; i++)
			if (collectibles[i].used && Overlaps(hx, hy, PLAYER_SIZE, PLAYER_SIZE, (int)collectibles[i].x, collectibles[i].y, COLLECTIBLE_SIZE, COLLECTIBLE_SIZE))
			{
				collectibles[i].used = 0;
				PlaySound(sndCollect);
			}
	return false;
}

//moves everything one frame on, ends the game when the worm hits something
static void Step(void)
{
	camFP += (uint32_t)tunnelSpeedFP;
	uint32_t camPix = camFP >> FP_SHIFT;

	//the cave ahead, a slice past the right edge for what comes in there
	MakeTunnelUpTo(camPix + WINDOW_WIDTH + OBSTACLE_WIDTH + TUNNEL_SECTION_WIDTH);
	while ((firstSection + 1) * TUNNEL_SECTION_WIDTH <= camPix)
	{
		firstSection++;
		SectionPassed();
	}

	//what went off the left is let go
	for (int i = 0; i < MAX_OBSTACLES; i++)
		if (obstacles[i].used && (obstacles[i].x + OBSTACLE_WIDTH <= camPix))
			obstacles[i].used = 0;
	SpawnThings(camPix);

	//A held climbs, let go falls, the speed carrying over from one frame to the next
	const int32_t fromYFP = playerYFP;
	if (currButtons & BUTTON_A)
		playerSpeedFP += GRAVITY_FP;
	else
		playerSpeedFP -= GRAVITY_FP;
	playerYFP -= playerSpeedFP;
	const int32_t toYFP = playerYFP;

	//Every world column the head went through since the last frame is looked at, with the head at
	//the height it had there on the straight line between the two frames: at 15 frames a second
	//and the fastest speeds a frame moves the cave further than a block is wide, and only looking
	//where the head ends up would let it fly through blocks and the tips of the walls
	const uint32_t headX = camPix + PLAYER_X;
	const uint32_t fromX = trailLast;
	const int32_t columns = (int32_t)(headX - fromX);
	const int32_t steps = (columns > 0) ? columns : 1;
	for (int32_t k = 1; k <= steps; k++)
	{
		const uint32_t x = (columns > 0) ? fromX + (uint32_t)k : headX;
		//The distance is divided as a positive number and given its sign back afterwards. A signed
		//division is a call to libgcc's __divsi3, the Gamebuino META's Cortex-M0+ having no divide
		//instruction, and the web emulators of the META get that helper's sign wrong (-8 / 2 comes back
		//as +4, see Blockdude): the worm climbing would be checked on the wrong side of where it is
		const int32_t dy = toYFP - fromYFP;
		const int32_t part = (int32_t)(((uint32_t)((dy < 0) ? -dy : dy) * (uint32_t)k) / (uint32_t)steps);
		const int32_t yFP = fromYFP + ((dy < 0) ? -part : part);
		const int py = (yFP < 0) ? -1 : (int)(yFP >> FP_SHIFT);

		//the trail, every world column gets the head's height there
		if (columns > 0)
		{
			trailLast = x;
			trailY[x % TRAIL_SIZE] = (py < 0) ? 0 : ((py >= PLAY_HEIGHT) ? (uint8_t)(PLAY_HEIGHT - 1) : (uint8_t)py);
		}

		if (HeadHits(x, py))
		{
			//The head stays where it hit, and the cave goes back with it: the camera already moved the
			//whole frame on, and the trail between here and there was never written. Left like that the
			//columns in front of the crash would show heights from a screen earlier, joined to the real
			//trail by a straight line down
			playerYFP = yFP;
			camFP = (x - PLAYER_X) << FP_SHIFT;
			Crash();
			return;
		}
	}

	if (gameMode == 4)
	{
		//a square that slipped past behind the head was missed, and that ends it
		const int hx = (int)headX - PLAYER_SIZE / 2;
		for (int i = 0; i < MAX_COLLECTIBLES; i++)
			if (collectibles[i].used && ((int)(collectibles[i].x + COLLECTIBLE_SIZE) < hx - 3))
			{
				Crash();
				return;
			}
	}
}

// ===========================================================================
// Drawing
//
// The screen is drawn a column at a time, each column worked out in full first and then sent as
// one rectangle per run of a colour. Nothing is drawn over anything else, so a device that draws
// straight to its display (the GBA, the DS, the Gamebuino META, the CHGame) never shows the black
// of the cave for a moment where the worm or a block is about to go.
//
// Columns and not rows: a column of the cave is a wall, the opening and a wall again, with at most
// a block or a square and the worm in it, 3 to 7 runs. A row along the jagged edge of a wall changes
// colour every few pixels, and working a row out pixel by pixel instead cost the CHGame half its
// frame rate (15 frames a second against 30)
// ===========================================================================

enum { PAL_BLACK, PAL_WALL, PAL_OBSTACLE, PAL_COLLECTIBLE, PAL_WORM };

//a part of the screen DrawPlayfield leaves alone, for a box drawn over the cave: x0 > x1 is none
static int skipX0 = 1, skipY0 = 0, skipX1 = 0, skipY1 = 0;

void SetPlayfieldHole(int x, int y, int w, int h)
{
	skipX0 = x;
	skipY0 = y;
	skipX1 = x + w - 1;
	skipY1 = y + h - 1;
}

void ClearPlayfieldHole()
{
	skipX0 = 1;
	skipX1 = 0;
}

//What every column of the screen showed when the cave was last drawn, as runs of a colour: the
//next frame only sends the stretches that changed. A device that draws straight to its display
//(the CHGame) can not send a whole cave 30 times a second, while a frame of scrolling changes only
//a few pixels at the edges of the walls, the worm and the blocks. COL_RUNS_UNKNOWN: the column is
//not known (never drawn, or something was drawn over it) and goes out in full
#define MAX_COL_RUNS 8
#define COL_RUNS_UNKNOWN 0xFF
static uint8_t shownStart[WINDOW_WIDTH][MAX_COL_RUNS];
static uint8_t shownColor[WINDOW_WIDTH][MAX_COL_RUNS];
static uint8_t shownCount[WINDOW_WIDTH];

void ForgetPlayfield()
{
	memset(shownCount, COL_RUNS_UNKNOWN, sizeof(shownCount));
}

//A column as runs of a colour: run r covers from start[r] to the next run's start (the last one to
//the bottom of the cave). At most a wall, the opening and a wall, with a block or square and the
//worm painted over them, so a handful of runs: far cheaper to work with than the column's pixels
typedef struct ColumnRuns ColumnRuns;
struct ColumnRuns
{
	uint8_t start[MAX_COL_RUNS + 4];
	uint8_t color[MAX_COL_RUNS + 4];
	int count;
};

//paints y0 up to y1 in colour c over the runs
static void PaintRuns(ColumnRuns* r, int y0, int y1, uint8_t c)
{
	if (y0 < 0)
		y0 = 0;
	if (y1 > PLAY_HEIGHT)
		y1 = PLAY_HEIGHT;
	if ((y1 <= y0) || (r->count + 2 > MAX_COL_RUNS + 4))
		return;
	ColumnRuns out;
	out.count = 0;
	bool placed = false;
	for (int i = 0; i < r->count; i++)
	{
		int s0 = r->start[i], s1 = (i + 1 < r->count) ? r->start[i + 1] : PLAY_HEIGHT;
		//the part of this run above the painted span
		if (s0 < y0)
		{
			out.start[out.count] = (uint8_t)s0;
			out.color[out.count++] = r->color[i];
		}
		if (!placed && (s1 > y0))
		{
			out.start[out.count] = (uint8_t)y0;
			out.color[out.count++] = c;
			placed = true;
		}
		//the part of this run below it
		if (s1 > y1)
		{
			out.start[out.count] = (uint8_t)((s0 > y1) ? s0 : y1);
			out.color[out.count++] = r->color[i];
		}
	}
	//runs next to each other in the same colour become one
	r->count = 0;
	for (int i = 0; i < out.count; i++)
		if ((r->count == 0) || (out.color[i] != r->color[r->count - 1]))
		{
			r->start[r->count] = out.start[i];
			r->color[r->count++] = out.color[i];
		}
}

void DrawPlayfield()
{
	const uint16_t palette[5] = { ColorBlack, ColorWall, ColorObstacle, ColorCollectible, ColorWorm };
	uint32_t camPix = camFP >> FP_SHIFT;
	const int half = PLAYER_SIZE / 2;
	int py = (playerYFP < 0) ? -1 : (int)(playerYFP >> FP_SHIFT);
	//the hole in cave rows, PLAY_TOP above the screen's
	const bool anyHole = (skipX0 <= skipX1);
	const int holeY0 = skipY0 - PLAY_TOP, holeY1 = skipY1 - PLAY_TOP;

#if SCREENBUFFER == 0
	Gfx_startWrite();
#endif
	for (int x = 0; x < WINDOW_WIDTH; x++)
	{
		uint32_t wx = camPix + (uint32_t)x;
		uint8_t s = SectionIndex(wx);
		ColumnRuns cr;
		cr.count = 0;
		if (secTop[s] > 0)
		{
			cr.start[cr.count] = 0;
			cr.color[cr.count++] = PAL_WALL;
		}
		cr.start[cr.count] = secTop[s];
		cr.color[cr.count++] = PAL_BLACK;
		if (secBottom[s] < PLAY_HEIGHT)
		{
			cr.start[cr.count] = secBottom[s];
			cr.color[cr.count++] = PAL_WALL;
		}

		if ((gameMode == 0) || (gameMode == 2))
			for (int i = 0; i < MAX_OBSTACLES; i++)
				if (obstacles[i].used && (wx >= obstacles[i].x) && (wx < obstacles[i].x + OBSTACLE_WIDTH))
					PaintRuns(&cr, obstacles[i].y, obstacles[i].y + OBSTACLE_HEIGHT, PAL_OBSTACLE);

		if (gameMode == 4)
			for (int i = 0; i < MAX_COLLECTIBLES; i++)
				if (collectibles[i].used && (wx >= collectibles[i].x) && (wx < collectibles[i].x + COLLECTIBLE_SIZE))
					PaintRuns(&cr, collectibles[i].y, collectibles[i].y + COLLECTIBLE_SIZE, PAL_COLLECTIBLE);

		//the trail up to the head, joined to the column before it so that a steep climb is a solid
		//line and not a row of dots, then the head's last columns
		if (x <= PLAYER_X)
		{
			uint8_t y0 = trailY[wx % TRAIL_SIZE];
			if (y0 != 0xFF)
			{
				int lo = y0, hi = y0;
				uint8_t y1 = trailY[(wx - 1) % TRAIL_SIZE];
				if ((x > 0) && (y1 != 0xFF))
				{
					if (y1 < lo) lo = y1;
					if (y1 > hi) hi = y1;
				}
				PaintRuns(&cr, lo - half, hi - half + PLAYER_SIZE, PAL_WORM);
			}
		}
		else if ((x <= PLAYER_X + half) && (py >= 0))
			PaintRuns(&cr, py - half, py - half + PLAYER_SIZE, PAL_WORM);

		const uint8_t* runStart = cr.start;
		const uint8_t* runColor = cr.color;
		const int runs = cr.count;

		if (anyHole || (shownCount[x] == COL_RUNS_UNKNOWN))
		{
			//in full, one rectangle per run, around the hole when the column crosses it
			const bool holeCol = anyHole && (x >= skipX0) && (x <= skipX1);
			for (int r = 0; r < runs; r++)
			{
				int y0 = runStart[r], y1 = (r + 1 < runs) ? runStart[r + 1] : PLAY_HEIGHT;
				if (holeCol)
				{
					//the parts above and below the hole
					if (y0 < holeY0)
						Gfx_fillRect(x, PLAY_TOP + y0, 1, ((y1 < holeY0) ? y1 : holeY0) - y0, palette[runColor[r]]);
					if (y1 > holeY1 + 1)
					{
						int a0 = (y0 > holeY1 + 1) ? y0 : holeY1 + 1;
						Gfx_fillRect(x, PLAY_TOP + a0, 1, y1 - a0, palette[runColor[r]]);
					}
				}
				else
					Gfx_fillRect(x, PLAY_TOP + y0, 1, y1 - y0, palette[runColor[r]]);
			}
		}
		else
		{
			//only what changed: both lists walked together, a stretch whose colour differs from what
			//is shown goes out, joined to the stretch before it when that went out in the same colour
			const uint8_t* os = shownStart[x];
			const uint8_t* oc = shownColor[x];
			const int on = shownCount[x];
			int i = 0, j = 0, y = 0;
			int pendY = -1, pendEnd = 0;
			uint8_t pendC = 0;
			while (y < PLAY_HEIGHT)
			{
				int newEnd = (i + 1 < runs) ? runStart[i + 1] : PLAY_HEIGHT;
				int oldEnd = (j + 1 < on) ? os[j + 1] : PLAY_HEIGHT;
				int end = (newEnd < oldEnd) ? newEnd : oldEnd;
				if (runColor[i] != oc[j])
				{
					if ((pendY >= 0) && (pendEnd == y) && (pendC == runColor[i]))
						pendEnd = end;
					else
					{
						if (pendY >= 0)
							Gfx_fillRect(x, PLAY_TOP + pendY, 1, pendEnd - pendY, palette[pendC]);
						pendY = y;
						pendEnd = end;
						pendC = runColor[i];
					}
				}
				y = end;
				if (newEnd == end)
					i++;
				if (oldEnd == end)
					j++;
			}
			if (pendY >= 0)
				Gfx_fillRect(x, PLAY_TOP + pendY, 1, pendEnd - pendY, palette[pendC]);
		}

		//what the column shows now, unknown where a hole was left in it or it has too many runs
		if ((anyHole && (x >= skipX0) && (x <= skipX1)) || (runs > MAX_COL_RUNS))
			shownCount[x] = COL_RUNS_UNKNOWN;
		else
		{
			memcpy(shownStart[x], runStart, (size_t)runs);
			memcpy(shownColor[x], runColor, (size_t)runs);
			shownCount[x] = (uint8_t)runs;
		}
	}
#if SCREENBUFFER == 0
	Gfx_endWrite();
#endif
	playfieldDirty = false;
}

void DrawHud(bool force)
{
	static char drawn[32] = "";
	char text[32];
	char lvl[8];
	if (level <= MAX_LEVEL)
		snprintf(lvl, sizeof(lvl), "%d", (int)level);
	else
		snprintf(lvl, sizeof(lvl), "R");
	//21 characters of 6 pixels fill the width, padded so a shorter text covers a longer one
	snprintf(text, sizeof(text), "%c:%-3s S:%-5d H:%-5d", 'A' + gameMode, lvl, (int)score,
	         (int)highScores[gameMode][HighScoreSlot()]);
	if (force)
	{
		//the text paints its own background, so it is not cleared first: nothing blinks
		Gfx_fillRect(0, 0, 1, HUD_HEIGHT - 1, ColorBlack);
		Gfx_fillRect(WINDOW_WIDTH - 1, 0, 1, HUD_HEIGHT - 1, ColorBlack);
		tftPrint(1, 0, text, ColorText, ColorBlack, 1);
		Gfx_fillRect(0, HUD_HEIGHT - 1, WINDOW_WIDTH, 1, ColorBorder);
	}
	else
	{
		//Only the characters that changed, mostly a digit or two of the score. At the faster speeds
		//the score changes nearly every frame, and on a device that draws straight to its display
		//(the CHGame) a character is a handful of rectangles: the whole bar every frame took it
		//from 30 frames a second down to 21
		char one[2] = { 0, 0 };
		bool shorter = false;
		for (int i = 0; text[i]; i++)
		{
			if (!shorter && (drawn[i] == '\0'))
				shorter = true;
			if (shorter || (text[i] != drawn[i]))
			{
				one[0] = text[i];
				tftPrint((int16_t)(1 + i * 6), 0, one, ColorText, ColorBlack, 1);
			}
		}
	}
	strcpy(drawn, text);
}

//where the box of a message in the middle of the cave goes
static void MessageBox(const char* msg, int* x, int* y, int* w, int* h)
{
	int lines = 1;
	for (const char* c = msg; *c; c++)
		if (*c == '\n')
			lines++;
	int tw = MaxLineLen(msg) * 6 - 1;
	int th = (lines - 1) * 9 + 8;
	*x = ((WINDOW_WIDTH - tw) >> 1) - 4;
	*y = PLAY_TOP + ((PLAY_HEIGHT - th) >> 1) - 4;
	*w = tw + 8;
	*h = th + 8;
}

//text in the middle of the cave, on a black box with a border
static void DrawMessage(const char* msg)
{
	int bx, by, bw, bh;
	MessageBox(msg, &bx, &by, &bw, &bh);
	int tx = bx + 4, ty = by + 4, tw = bw - 8, th = bh - 8;
	Gfx_fillRect(bx, by, bw, bh, ColorBlack);
	//the box covers part of the cave, those columns go out in full next time
	ForgetPlayfield();
	Gfx_drawRect(tx - 3, ty - 3, tw + 6, th + 6, ColorText);
	tftPrint(tx, ty, msg, ColorText, ColorText, 1);
}

void Game()
{
	ProcessSound();

	//the debug header is drawn over the top of the cave, once it is turned off the cave there is
	//drawn again in full
	static uint8_t drawnDebug = 0;
	if (drawnDebug && !debugMode)
	{
		ForgetPlayfield();
		playfieldDirty = true;
		DrawHud(true);
	}
	drawnDebug = debugMode;

	if ((currButtons & BUTTON_B) && !(prevButtons & BUTTON_B))
	{
		//leaving a game half way keeps the score it reached
		saveSaveState();
		playing = false;
		GameState = GSTitleScreen;
		TitleRedraw = 1;
		return;
	}

	if (playing && (startDelay > 0))
	{
		//READY, then GO!, over a cave that does not move yet
		static int shown = -1;
		int phase = (startDelay > START_DELAY / 3) ? 0 : 1;
		if (playfieldDirty || (startDelay == START_DELAY) || (phase != shown))
		{
			char msg[32];
			if (phase == 0)
				snprintf(msg, sizeof(msg), "Playing GAME %c\n\n    READY", 'A' + gameMode);
			else
			{
				snprintf(msg, sizeof(msg), "GO!");
				PlaySound(sndGo);
			}
			//the cave around the box, then the box: the box is never drawn over the cave
			int bx, by, bw, bh;
			MessageBox(msg, &bx, &by, &bw, &bh);
			SetPlayfieldHole(bx, by, bw, bh);
			DrawPlayfield();
			ClearPlayfieldHole();
			DrawHud(true);
			DrawMessage(msg);
			shown = phase;
		}
		startDelay--;
		if (startDelay == 0)
			shown = -1;
		return;
	}

	if (playing)
	{
		Step();
		DrawPlayfield();
		DrawHud(false);
		return;
	}

	//crashed: the crash stays on screen for a moment, then the title screen comes back over it
	if (playfieldDirty)
	{
		DrawPlayfield();
		DrawHud(true);
	}
	crashFrames++;
	if (crashFrames >= FRAMERATE)
	{
		GameState = GSTitleScreen;
		TitleRedraw = 1;
	}
}
