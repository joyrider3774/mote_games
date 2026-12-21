#ifndef CWORLDPART_H
#define CWORLDPART_H

#include <stdint.h>
#include <stdbool.h>
#include "commonvars.h"

//The C++ class CWorldPart as a struct and functions: CWorldPart_Method(self, ...) is what was
//self->Method(...). The virtual functions go through Vtbl, which a subclass (CBox, the only one)
//points at a table of its own; the CWorldPart_Base_ functions are the base class's versions of
//them, for a subclass that keeps or calls one

typedef struct CWorldParts CWorldParts;
typedef struct CWorldPart CWorldPart;

typedef struct CWorldPartVtbl
{
 	void (*Event_ArrivedOnNewSpot)(CWorldPart* self);
 	void (*Event_BeforeDraw)(CWorldPart* self);
 	void (*Event_LeaveCurrentSpot)(CWorldPart* self);
 	void (*Event_Moving)(CWorldPart* self, int ScreenPosX, int ScreenPosY, int ScreenXi, int ScreenYi);
 	void (*MoveTo)(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin, bool BackWards);
 	bool (*CanMoveTo)(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin);
 	void (*Move)(CWorldPart* self);
 	//What changes from one frame to the next that drawing used to change itself (a block's death
 	//animation): once a frame, before the screen is painted. Draw may be called once for every strip
 	//of the screen (see PaintScreen in helperfuncs.c), so it only draws
 	void (*Animate)(CWorldPart* self);
 	void (*Draw)(CWorldPart* self);
 	//the destructor, before the memory is freed
 	void (*Destroy)(CWorldPart* self);
} CWorldPartVtbl;

struct CWorldPart
{
    const CWorldPartVtbl* Vtbl;
    //protected
    int MoveDelayCounter;
    bool FirstArriveEventFired;
 	int Type,MoveSpeedX,MoveSpeedY,MoveDelay,Xi,Yi,X,Y,PreviousPlayFieldX,PreviousPlayFieldY,AnimPhase,PlayFieldX,PlayFieldY,Z,Group;
 	bool BHistory;
 	const uint8_t *Image;
    //public
    CWorldParts *ParentList;
 	bool IsMoving;
 	bool Selected;
};

//the base class's virtual functions
extern const CWorldPartVtbl CWorldPart_BaseVtbl;

//the constructor, on memory the caller has
void CWorldPart_Init(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin);
//delete: the destructor, then the memory goes back
void CWorldPart_Delete(CWorldPart* self);

void CWorldPart_SetMovesSpeed(CWorldPart* self, int aMoveSpeedX, int aMoveSpeedY);
int CWorldPart_GetGroup(CWorldPart* self);
int CWorldPart_GetType(CWorldPart* self);
int CWorldPart_GetX(CWorldPart* self);
int CWorldPart_GetY(CWorldPart* self);
int CWorldPart_GetMoveSpeedX(CWorldPart* self);
int CWorldPart_GetMoveSpeedY(CWorldPart* self);
int CWorldPart_GetPlayFieldX(CWorldPart* self);
int CWorldPart_GetPlayFieldY(CWorldPart* self);
int CWorldPart_GetZ(CWorldPart* self);
int CWorldPart_GetAnimPhase(CWorldPart* self);
void CWorldPart_MoveDown(CWorldPart* self);
void CWorldPart_MoveUp(CWorldPart* self);
void CWorldPart_MoveLeft(CWorldPart* self);
void CWorldPart_MoveRight(CWorldPart* self);
void CWorldPart_AssignImage(CWorldPart* self, const uint8_t *Surface);
void CWorldPart_SetAnimPhase(CWorldPart* self, int AnimPhaseIn);
void CWorldPart_SetPosition(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin);

//the base class's versions of the virtual functions
void CWorldPart_Base_Event_ArrivedOnNewSpot(CWorldPart* self);
void CWorldPart_Base_Event_BeforeDraw(CWorldPart* self);
void CWorldPart_Base_Event_LeaveCurrentSpot(CWorldPart* self);
void CWorldPart_Base_Event_Moving(CWorldPart* self, int ScreenPosX, int ScreenPosY, int ScreenXi, int ScreenYi);
void CWorldPart_Base_MoveTo(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin, bool BackWards);
bool CWorldPart_Base_CanMoveTo(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin);
void CWorldPart_Base_Move(CWorldPart* self);
void CWorldPart_Base_Animate(CWorldPart* self);
void CWorldPart_Base_Draw(CWorldPart* self);
void CWorldPart_Base_Destroy(CWorldPart* self);

//the virtual calls, through the part's own table
static inline void CWorldPart_Event_ArrivedOnNewSpot(CWorldPart* self) { self->Vtbl->Event_ArrivedOnNewSpot(self); }
static inline void CWorldPart_Event_BeforeDraw(CWorldPart* self) { self->Vtbl->Event_BeforeDraw(self); }
static inline void CWorldPart_Event_LeaveCurrentSpot(CWorldPart* self) { self->Vtbl->Event_LeaveCurrentSpot(self); }
static inline void CWorldPart_Event_Moving(CWorldPart* self, int ScreenPosX, int ScreenPosY, int ScreenXi, int ScreenYi)
{
    self->Vtbl->Event_Moving(self, ScreenPosX, ScreenPosY, ScreenXi, ScreenYi);
}
static inline void CWorldPart_MoveTo(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin, bool BackWards)
{
    self->Vtbl->MoveTo(self, PlayFieldXin, PlayFieldYin, BackWards);
}
static inline bool CWorldPart_CanMoveTo(CWorldPart* self, const int PlayFieldXin, const int PlayFieldYin)
{
    return self->Vtbl->CanMoveTo(self, PlayFieldXin, PlayFieldYin);
}
static inline void CWorldPart_Move(CWorldPart* self) { self->Vtbl->Move(self); }
static inline void CWorldPart_Animate(CWorldPart* self) { self->Vtbl->Animate(self); }
static inline void CWorldPart_Draw(CWorldPart* self) { self->Vtbl->Draw(self); }

#endif
