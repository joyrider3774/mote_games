//The Mote module: what Mote loads and calls. It hands the game to Game_Setup and Game_Loop
//(main.c) and puts the frame the game drew on the display. Everything else the game needs from
//the device is in PlatformMote.c.

#include "mote_api.h"
#include "mote_build.h"
#include "Platform.h"

MOTE_GAME_MODULE();

#ifdef MOTE_MODULE_BUILD
#include "mote_module.h"
MOTE_MODULE_HEADER();
#endif

MOTE_GAME_META("Mazethingie", "joyrider3774");
MOTE_GAME_VERSION("1.0.0");

//tells this game's save apart from anything else in the save slot
#define SAVE_MAGIC 0x485A414Du // 'MAZH'

static void g_init(void)
{
	PlatformMote_Start(mote, SAVE_MAGIC);
	Game_Setup();
}

static void g_update(float dt)
{
	(void)dt;
	static bool paced = false;
	if (!paced)
	{
		//the game counts frames for its movement, animation and music, so it wants its own rate
		paced = true;
		mote->set_fps_limit(FRAMERATE);
	}
	PlatformMote_BeginFrame();
	Game_Loop();
	PlatformMote_EndFrame();
}

//Called from both cores, each with its own band of rows, once update has returned: the game owns
//the whole frame, so Mote's own rasteriser and its pools are left out
static void g_render_band(uint16_t* fb, int y0, int y1)
{
	PlatformMote_Blit(fb, y0, y1);
}

static const MoteGameVtbl k_vtbl = {
	.init = g_init,
	.update = g_update,
	.render_band = g_render_band,
	//no 3D, no 2D scene, no physics: the game draws every pixel itself, so the arena is all free
	.config = { 0 },
};

static const MoteGameVtbl* mote_game_vtbl(void)
{
	return &k_vtbl;
}
