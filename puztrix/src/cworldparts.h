#ifndef CWORLDPARTS_H
#define CWORLDPARTS_H

#include "commonvars.h"
#include "cworldpart.h"

//The C++ class CWorldParts as a struct and functions: CWorldParts_Method(self, ...) is what was
//self->Method(...)
struct CWorldParts
{
 	//private
 	//The first block (in Items order) on every cell, which is what GetItemFromPosPlayField answers,
 	//laid out again only when GridDirty says a position or the order changed since
 	CWorldPart *Grid[NrOfRows][NrOfCols];
 	bool GridDirty;
 	bool DisableSorting;
 	const uint8_t *TilesImage;
 	int LevelNumber;
 	//public
 	CWorldPart *Items[NrOfRows*NrOfCols];
 	int ItemCount;
 	int LevelCount;
 	int LevelMoves;
};

//new CWorldParts(): NULL when there is no memory for it
CWorldParts* CWorldParts_New(void);
//the constructor, on memory the caller has
void CWorldParts_Init(CWorldParts* self);
//delete: the destructor, then the memory goes back
void CWorldParts_Delete(CWorldParts* self);

void CWorldParts_AssignImage(CWorldParts* self, const uint8_t *Image);
const uint8_t* CWorldParts_GetAssignedImage(CWorldParts* self);
int CWorldParts_GetLevel(CWorldParts* self);
void CWorldParts_SetLevel(CWorldParts* self, int aLevelNumber);
void CWorldParts_IncLevel(CWorldParts* self);
void CWorldParts_DecLevel(CWorldParts* self);
void CWorldParts_Add(CWorldParts* self, CWorldPart *WorldPart);
void CWorldParts_Move(CWorldParts* self);
void CWorldParts_Animate(CWorldParts* self);
void CWorldParts_Draw(CWorldParts* self);
//every block at a place
void CWorldParts_Remove(CWorldParts* self, int PlayFieldXin,int PlayFieldYin);
//the blocks of one type at a place
void CWorldParts_RemoveType(CWorldParts* self, int PlayFieldXin,int PlayFieldYin,int Type);
void CWorldParts_RemoveAll(CWorldParts* self);
bool CWorldParts_LoadLevel(CWorldParts* self);
bool CWorldParts_IsMoving(CWorldParts* self);
void CWorldParts_MoveDown(CWorldParts* self);
void CWorldParts_MoveUp(CWorldParts* self);
void CWorldParts_MoveLeft(CWorldParts* self);
void CWorldParts_MoveRight(CWorldParts* self);
void CWorldParts_SortY(CWorldParts* self);
bool CWorldParts_CanMoveToLeft(CWorldParts* self);
bool CWorldParts_CanMoveToRight(CWorldParts* self);
bool CWorldParts_CanMoveToUp(CWorldParts* self);
bool CWorldParts_CanMoveToDown(CWorldParts* self);
CWorldPart* CWorldParts_GetItemFromPosPlayField(CWorldParts* self, int PlayFieldXin,int PlayFieldYin);
//a block moved or the list changed order, see GetItemFromPosPlayField
static inline void CWorldParts_PositionsChanged(CWorldParts* self) { self->GridDirty = true; }

#endif
