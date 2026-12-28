#ifndef LEVELS_H
#define LEVELS_H

#include "dynamate_base.h"

//A level of the original: its name, the moves that solve it (packed, see dm_depack_move) and its
//field of 16 by 16 pieces
typedef struct{
	const char *name;
	const char *hs;
	dm_u8 field[256];
}dml_lev;

//The levels, in dynamate_levels.h, which only Levels.cpp includes: a const table in a header would
//be a copy in every file that includes it
extern const dml_lev dml_levels[];

#endif
