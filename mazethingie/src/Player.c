#include "Player.h"
#include "Platform.h"
#include "Commonvars.h"

void DrawPlayer()
{

	Gfx_fillRect((xoffset + ((PlayerPosX + 1) * BoxWidth))+1, (yoffset + ((PlayerPosY + 1) * BoxHeight) + 1),
		BoxWidth - 1, BoxHeight - 1,ColorRed);
}

void ErasePlayer()
{
	Gfx_fillRect((xoffset + ((PlayerPosX + 1) * BoxWidth))+1, (yoffset + ((PlayerPosY + 1) * BoxHeight) + 1),
		BoxWidth - 1, BoxHeight - 1, ColorBlack);
}
