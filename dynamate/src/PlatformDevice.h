#ifndef PLATFORM_DEVICE_H
#define PLATFORM_DEVICE_H

//This port builds for one device only, Mote on the Thumby Color. defines.h includes this first,
//so the device's settings (SCREENBUFFER, IMAGESET, ...) are known wherever the game's defines use
//them.
#define PLATFORM_MOTE 1
#include "PlatformMote.h"

#endif
