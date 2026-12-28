#include "Texts.h"

const char* const gameNames[GAMES] = {
	"Invaders",
	"Brick Breaker",
	"Toady",
	"Snakey",
	"Bubble Buster",
	"Block Stacker",
	"Color Invasion",
	"Faster Dave"
};

const char* const gameHelp[GAMES] = {
	"Shoot the enemies (A) before they reach your asteroids. Getting shot or enemies at "
	"the asteroids costs a life.",

	"Bounce the ball off the paddle into the blocks, hold A to move faster. Missing the "
	"ball costs a life.",

	"Keep moving up, ride the plants over the water, collect fruit. Traffic, water and the "
	"edges cost a life.",

	"Eat to grow, a longer snake scores more. Your body or the edge costs a life.",

	"Shoot the bubbles (A), they split in smaller ones. Getting hit costs a life.",

	"Make full rows to remove them. A rotates, Up drops. No room at the top costs a life.",

	"Move and turn the cannon, shoot the bars back (A). A bar at the rail costs a life.",

	"Collect the balls, jump (A) over enemies, ladders are safe. 9 balls free the key on "
	"top. Enemies cost a life."
};

const char* const modeNames[MODES] = {
	"Retro Carousel",
	"Lives Mode",
	"Time Attack"
};

const char* const modeHelp[MODES] = {
	"All games for 2 minutes each. Dying takes points off. Get the best total.",
	"One game with a few lives, over when none are left. Get the best score.",
	"One game for 5 minutes. Dying takes points off. Get the best score."
};

const char* const helpText =
	"8 retro games, each playable in 3 game modes.\n\n"
	"Play with the dpad and A. B pauses, the pause menu has each game's help.";

const char* const creditsText =
	"By Willems Davy (joyrider3774). Block Stacker after javidx9, Snakey after edureka, "
	"Brick Breaker's ball after Wireframe 11. Pictures from asset packs, see the github "
	"page.";
