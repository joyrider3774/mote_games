#include <stdint.h>
#include "SPoint.h"
#include "Defines.h"
#include "Common.h"
#include "CLevelPackFile.h"

uint16_t ColorWhite, ColorBlack;
GameStates GameState = GSTitleScreenInit;
uint8_t InstalledLevelPacksCount = 0, InstalledLevels = 0, UnlockedLevels = 1;
int8_t SelectedLevel = 0, SelectedLevelPack = 0, AskingQuestionID = -1;
bool AskingQuestion=false;
CWorldParts *WorldParts;
CLevelPackFile* LevelPackFile;
//the names of the packs live in the table tools/convert_levelpacks.py writes, see
//CLevelPackFile_BuiltInName, so that there is one list of them and not two
//C has no initialisation by a call, Game_Setup points it at the first pack before anything reads it
const char* LevelPackName = NULL;
uint32_t framecount = 0, frameUpStart = 0, frameDownStart = 0, frameLeftStart = 0, frameRightStart = 0;
uint8_t currButtons, prevButtons;
uint8_t Selection = 0;
bool debugMode = false;
const uint8_t *IMGBackground, *IMGBomb, *IMGBox, * IMGDiamond,* IMGExplosion,
			  *IMGFloor, *IMGInstructions, *IMGIntro1, *IMGIntro2,
			  *IMGPlayer,	*IMGPlayer2, *IMGTitleScreen, *IMGWall;
int8_t skin = 0;