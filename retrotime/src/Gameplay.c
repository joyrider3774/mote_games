#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "Platform.h"
#include "Commonvars.h"
#include "GameFuncs.h"
#include "Gfx.h"
#include "Sound.h"
#include "Texts.h"
#include "Game.h"
#include "Games.h"
#include "Menus.h"

uint8_t subState = SG_READYGO;
int16_t lives = 0;
int16_t level = 1;
uint32_t gameMemory[GAME_MEMORY_SIZE / 4];
uint32_t gameTicks = 0;

static const GameDef* const gameDefs[GAMES] = {
	&gameInvaders, &gameBreakout, &gameToady, &gameSnakey,
	&gameBubbles, &gameBlocks, &gameColors, &gameDave
};

//frames left in the timed modes, frames played in Lives mode
static uint32_t timerFrames = 0;
//the count down: the number showing (0 = GO) and the frames until the next
static uint8_t countDown = 0;
static uint8_t countFrames = 0;
//frames Time Up or Game Over still shows
static uint8_t endFrames = 0;
//the pause menu
static uint8_t pauseSel = 0;
static uint8_t pausedFrom = SG_GAME;
static uint32_t helpTicks = 0;

static void StartCountDown(uint8_t from)
{
	subState = SG_READYGO;
	countDown = from;
	//half a second a number, as the original
	countFrames = LOGIC_RATE / 2;
	PlaySound(from ? sndReady : sndGo);
}

void RestartCountDown(void)
{
	StartCountDown(0);
}

uint8_t deathFrames = 0;

void PlayerDie(int32_t penalty)
{
	if (deathFrames)
		return;
	deathFrames = LOGIC_RATE / 2;
	PlaySoundPriority(sndDie);
	AddScore(-penalty);
}

uint8_t DeathTick(void)
{
	if (!deathFrames)
		return DEATH_NONE;
	return (--deathFrames) ? DEATH_WAIT : DEATH_DONE;
}

bool PlayerShown(void)
{
	return !deathFrames || (deathFrames & 4);
}

void StartGame(uint8_t game)
{
	activeGame = game;
	score = 0;
	level = 1;
	lives = 3;
	timerFrames = (gameMode == GM_LIVES) ? 0 :
		(uint32_t)((gameMode == GM_CAROUSEL) ? CAROUSEL_SECONDS : TIMEATTACK_SECONDS) * LOGIC_RATE;
	gameTicks = 0;
	deathFrames = 0;
	memset(gameMemory, 0, sizeof(gameMemory));
	gameDefs[game]->init();
	StartCountDown(3);
	GameState = GSGame;
}

void AddScore(int32_t value)
{
	//points are only ever taken off in the timed modes
	if ((value < 0) && (gameMode == GM_LIVES))
		return;
	score += value;
	if (score < 0)
		score = 0;
}

static void EndGame(void)
{
	subState = SG_TIMEUP;
	endFrames = LOGIC_RATE * 3 / 2;
	PlaySoundPriority((gameMode == GM_LIVES) ? sndDie : sndTimeUp);
}

void LoseLife(int32_t penalty, bool countDown)
{
	PlaySoundPriority(sndDie);
	if (gameMode == GM_LIVES)
	{
		if (lives > 0)
			lives--;
		if (lives == 0)
		{
			EndGame();
			return;
		}
	}
	else
		AddScore(-penalty);
	if (countDown)
		RestartCountDown();
}

static void UpdateTimer(void)
{
	if (gameMode == GM_LIVES)
	{
		timerFrames++;
		return;
	}
	if (timerFrames)
		timerFrames--;
	//a whole second just started
	if ((timerFrames % LOGIC_RATE) == 0)
	{
		uint32_t secs = timerFrames / LOGIC_RATE;
		if (secs == 60)
			PlaySound(sndOneMinute);
		else if ((secs >= 1) && (secs <= 3))
			PlaySound(sndCount);
		else if (secs == 0)
			EndGame();
	}
}

void DrawPanel(int16_t x, int16_t y, int16_t w, int16_t h)
{
	Gfx_Rect(x, y, w, h, ColorPanel);
	Gfx_Frame(x, y, w, h, ColorFrame);
	Gfx_Frame((int16_t)(x + 2), (int16_t)(y + 2), (int16_t)(w - 4), (int16_t)(h - 4), ColorDark);
}

void DrawHud(void)
{
	char num[12];
	char text[24];
	Gfx_Rect(0, 0, WINDOW_WIDTH, HUD_HEIGHT, ColorHud);
	//the score on the left
	IntToStr(num, score);
	Gfx_Text(0, 0, num, ColorWhite, 0);
	//the high score of this game and mode in the middle
	strcpy(text, "HI");
	IntToStr(&text[2], highScores[activeGame][gameMode]);
	Gfx_TextCentered(58, 0, text, ColorGrey, 0);
	//on the right the level, and the lives or the time
	text[0] = '\0';
	if (gameDefs[activeGame]->usesLevels)
	{
		strcpy(text, "L");
		IntToStr(&text[1], level);
		strcat(text, " ");
	}
	if (gameMode == GM_LIVES)
	{
		strcat(text, "x");
		IntToStr(num, lives);
	}
	else
	{
		strcat(text, "T");
		//up to a second left counts as that second, as the original's count down
		IntToStr(num, (int32_t)((timerFrames + LOGIC_RATE - 1) / LOGIC_RATE));
	}
	strcat(text, num);
	Gfx_Text((int16_t)(WINDOW_WIDTH - Gfx_TextWidth(text, 0)), 0, text, ColorTitle, 0);
}

//the big text in the middle of the play field: the count down, Time Up, Game Over
static void DrawBigMessage(const char* text)
{
	Gfx_TextOutlined(HALFWINDOWWIDTH - (Gfx_TextWidth(text, GFX_SCALE2) >> 1), 52, text, ColorWhite, ColorBlack, GFX_SCALE2);
}

#define PAUSE_ITEMS 4
static const char* const pauseItems[PAUSE_ITEMS] = { "Continue", "Game Help", NULL, "Quit" };

static void UpdatePause(void)
{
	if (subState == SG_HELP)
	{
		helpTicks += LOGIC_STEPS;
		if (PRESSED(BUTTON_A) || PRESSED(BUTTON_B))
		{
			PlaySound(sndBack);
			subState = SG_PAUSE;
		}
		return;
	}
	if (MenuRepeat(BUTTON_DOWN))
	{
		PlaySound(sndSelect);
		pauseSel = (uint8_t)((pauseSel + 1u) % PAUSE_ITEMS);
	}
	if (MenuRepeat(BUTTON_UP))
	{
		PlaySound(sndSelect);
		pauseSel = (uint8_t)((pauseSel + PAUSE_ITEMS - 1u) % PAUSE_ITEMS);
	}
	if ((pauseSel == 2) && (PRESSED(BUTTON_LEFT) || PRESSED(BUTTON_RIGHT)))
	{
		soundOn = soundOn ? 0 : 1;
		PlaySound(sndSelect);
	}
	if (PRESSED(BUTTON_B))
	{
		PlaySound(sndBack);
		subState = pausedFrom;
		return;
	}
	if (PRESSED(BUTTON_A))
	{
		PlaySound(sndConfirm);
		switch (pauseSel)
		{
			case 0:
				subState = pausedFrom;
				break;
			case 1:
				subState = SG_HELP;
				helpTicks = 0;
				break;
			case 2:
				soundOn = soundOn ? 0 : 1;
				break;
			default:
				GoToTitleScreen();
				break;
		}
	}
}

static void DrawPause(void)
{
	if (subState == SG_HELP)
	{
		DrawPanel(4, 12, 120, 112);
		TextC(17, gameNames[activeGame], ColorTitle);
		DrawScrollText(10, 28, 108, 82, gameHelp[activeGame], helpTicks, ColorText);
		TextC(113, "A/B: back", ColorGrey);
		return;
	}
	const char* items[PAUSE_ITEMS] = { pauseItems[0], pauseItems[1], soundOn ? "Sound: On" : "Sound: Off", pauseItems[3] };
	DrawPanel(14, 30, 100, 70);
	TextC(36, "PAUSED", ColorTitle);
	DrawList(items, PAUSE_ITEMS, pauseSel, 50, 11);
}

void DrawActiveGame(void)
{
	gameDefs[activeGame]->draw();
}

void Game(void)
{
	const GameDef* g = gameDefs[activeGame];
	Gfx_BeginFrame(ColorBlack);
	//The game takes LOGIC_STEPS steps for every frame that is drawn, so it plays the same at 15
	//frames a second as at 30 (see FRAMERATE in Defines.h). A button pressed counts in the first
	//step only, one held in all of them
	for (uint8_t step = 0; (step < LOGIC_STEPS) && (GameState == GSGame); step++)
	{
		if (step)
			prevButtons = currButtons;
		switch (subState)
		{
			case SG_READYGO:
				g->update(false);
				if (countFrames)
					countFrames--;
				if (!countFrames)
				{
					if (countDown)
					{
						countDown--;
						//GO shows for a shorter time than the numbers, as the original
						countFrames = countDown ? (LOGIC_RATE / 2) : (LOGIC_RATE / 3);
						PlaySound(countDown ? sndReady : sndGo);
					}
					else
						subState = SG_GAME;
				}
				break;
			case SG_GAME:
				//B pauses every game, Block Stacker drops with Up instead of the original's B
				if (PRESSED(BUTTON_B))
				{
					PlaySound(sndConfirm);
					pausedFrom = SG_GAME;
					pauseSel = 0;
					subState = SG_PAUSE;
					break;
				}
				gameTicks++;
				g->update(true);
				if (subState == SG_GAME)
					UpdateTimer();
				break;
			case SG_TIMEUP:
				g->update(false);
				if (endFrames)
					endFrames--;
				else
				{
					GameState = GSSubScore;
					InitSubScore();
				}
				break;
			case SG_PAUSE:
			case SG_HELP:
				//the menu's held direction repeats by frames drawn, so once a frame
				if (step == 0)
					UpdatePause();
				break;
			default:
				break;
		}
	}
	if (GameState == GSGame)
	{
		g->draw();
		DrawHud();
		if (subState == SG_READYGO)
		{
			char t[4] = { (char)('0' + countDown), '\0', '\0', '\0' };
			DrawBigMessage(countDown ? t : "GO");
		}
		else if (subState == SG_TIMEUP)
			DrawBigMessage((gameMode == GM_LIVES) ? "GAME OVER" : "TIME UP");
		else if ((subState == SG_PAUSE) || (subState == SG_HELP))
			DrawPause();
		Gfx_EndFrame();
	}
	ProcessSound();
}
