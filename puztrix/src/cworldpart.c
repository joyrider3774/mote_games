#include "cworldpart.h"
#include "cworldparts.h"

#include "helperfuncs.h"

const CWorldPartVtbl CWorldPart_BaseVtbl = {
    .Event_ArrivedOnNewSpot = CWorldPart_Base_Event_ArrivedOnNewSpot,
    .Event_BeforeDraw = CWorldPart_Base_Event_BeforeDraw,
    .Event_LeaveCurrentSpot = CWorldPart_Base_Event_LeaveCurrentSpot,
    .Event_Moving = CWorldPart_Base_Event_Moving,
    .MoveTo = CWorldPart_Base_MoveTo,
    .CanMoveTo = CWorldPart_Base_CanMoveTo,
    .Move = CWorldPart_Base_Move,
    .Animate = CWorldPart_Base_Animate,
    .Draw = CWorldPart_Base_Draw,
    .Destroy = CWorldPart_Base_Destroy,
};

void CWorldPart_MoveDown(CWorldPart* self)
{
    if(CWorldPart_CanMoveTo(self, self->PlayFieldX,self->PlayFieldY+1))
        CWorldPart_MoveTo(self, self->PlayFieldX,self->PlayFieldY+1,false);
}

void CWorldPart_MoveUp(CWorldPart* self)
{
    if(CWorldPart_CanMoveTo(self, self->PlayFieldX,self->PlayFieldY-1))
        CWorldPart_MoveTo(self, self->PlayFieldX,self->PlayFieldY-1,false);
}


void CWorldPart_MoveLeft(CWorldPart* self)
{
    if(CWorldPart_CanMoveTo(self, self->PlayFieldX-1,self->PlayFieldY))
        CWorldPart_MoveTo(self, self->PlayFieldX-1,self->PlayFieldY,false);
}


void CWorldPart_MoveRight(CWorldPart* self)
{
    if(CWorldPart_CanMoveTo(self, self->PlayFieldX+1,self->PlayFieldY))
        CWorldPart_MoveTo(self, self->PlayFieldX+1,self->PlayFieldY,false);
}

void CWorldPart_AssignImage(CWorldPart* self, const uint8_t *Surface)
{
    self->Image = Surface;
}

int CWorldPart_GetMoveSpeedX(CWorldPart* self)
{
    return self->MoveSpeedX;
}

int CWorldPart_GetMoveSpeedY(CWorldPart* self)
{
    return self->MoveSpeedY;
}

int CWorldPart_GetGroup(CWorldPart* self)
{
    return self->Group;
}

int CWorldPart_GetType(CWorldPart* self)
{
    return self->Type;
}

int CWorldPart_GetX(CWorldPart* self)
{
    return self->X;
}

int CWorldPart_GetY(CWorldPart* self)
{
    return self->Y;
}

int CWorldPart_GetPlayFieldX(CWorldPart* self)
{
    return self->PlayFieldX;
}

int CWorldPart_GetPlayFieldY(CWorldPart* self)
{
    return self->PlayFieldY;
}

int CWorldPart_GetZ(CWorldPart* self)
{
    return self->Z;
}

int CWorldPart_GetAnimPhase(CWorldPart* self)
{
    return self->AnimPhase;
}

void CWorldPart_SetAnimPhase(CWorldPart* self, int AnimPhaseIn)
{
    self->AnimPhase = AnimPhaseIn;
}

void CWorldPart_Base_Event_ArrivedOnNewSpot(CWorldPart* self)
{
    (void)self;
}

void CWorldPart_Base_Event_BeforeDraw(CWorldPart* self)
{
    (void)self;
}

void CWorldPart_Base_Event_LeaveCurrentSpot(CWorldPart* self)
{
    (void)self;
}

void CWorldPart_Base_Event_Moving(CWorldPart* self, int ScreenPosX,int ScreenPosY,int ScreenXi, int ScreenYi)
{
    (void)self; (void)ScreenPosX; (void)ScreenPosY; (void)ScreenXi; (void)ScreenYi;
}

void CWorldPart_SetPosition(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin)
{
    if ((PlayFieldXin >= 0) && (PlayFieldXin < NrOfCols) && (PlayFieldYin >= 0) && (PlayFieldYin < NrOfRows))
    {
        self->PlayFieldX=PlayFieldXin;
        self->PlayFieldY=PlayFieldYin;
        self->PreviousPlayFieldX = PlayFieldXin;
        self->PreviousPlayFieldY = PlayFieldYin;
        //the list looks blocks up by where they stand, see GetItemFromPosPlayField
        if (self->ParentList)
            CWorldParts_PositionsChanged(self->ParentList);
        self->X=Xoffset+(PlayFieldXin*TileWidth);
        self->Y=Yoffset+(PlayFieldYin*TileHeight);
        //Event_ArrivedOnNewSpot();
    }
}

void CWorldPart_Base_MoveTo(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin,bool BackWards)
{

        if((PlayFieldXin != self->PlayFieldX) || (PlayFieldYin != self->PlayFieldY))
            if(CWorldPart_CanMoveTo(self, PlayFieldXin,PlayFieldYin) || BackWards)
            {
                self->PreviousPlayFieldX = self->PlayFieldX;
                self->PreviousPlayFieldY = self->PlayFieldY;
                self->PlayFieldX = PlayFieldXin;
                self->PlayFieldY = PlayFieldYin;
                //the list looks blocks up by where they stand, see GetItemFromPosPlayField
                if (self->ParentList)
                    CWorldParts_PositionsChanged(self->ParentList);
                if(self->X < Xoffset+(self->PlayFieldX*TileWidth))
                    self->Xi = self->MoveSpeedX;
                if(self->X > Xoffset+(self->PlayFieldX*TileWidth))
                    self->Xi = -self->MoveSpeedX;
                if(self->Y > Yoffset+(self->PlayFieldY*TileHeight))
                    self->Yi = -self->MoveSpeedY;
                if(self->Y < Yoffset+(self->PlayFieldY*TileHeight))
                    self->Yi = self->MoveSpeedY;
                self->IsMoving = true;
                CWorldPart_Event_LeaveCurrentSpot(self);
            }

}

bool CWorldPart_Base_CanMoveTo(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin)
{
    (void)self; (void)PlayFieldXin; (void)PlayFieldYin;
    return false;
}

void CWorldPart_Base_Move(CWorldPart* self)
{
    if (self->IsMoving)
    {
        if (self->MoveDelayCounter == self->MoveDelay)
        {
            self->X += self->Xi;
            self->Y += self->Yi;
            CWorldPart_Event_Moving(self, self->X,self->Y,self->Xi,self->Yi);
            if ((self->X == Xoffset+(self->PlayFieldX * TileWidth)) && (self->Y == Yoffset+(self->PlayFieldY * TileHeight)))
            {
                self->IsMoving = false;
                self->Xi = 0;
                self->Yi = 0;
                CWorldPart_Event_ArrivedOnNewSpot(self);
            }
            self->MoveDelayCounter = -1;
        }
        self->MoveDelayCounter++;
    }
}

void CWorldPart_Base_Animate(CWorldPart* self)
{
    (void)self;
}

void CWorldPart_Base_Draw(CWorldPart* self)
{
    if((self->Type != 0))
    if (self->Image )
    {
        CWorldPart_Event_BeforeDraw(self);
        //the tile out of the sheet by its row, see CBox_Draw
        drawImagePart(self->X, self->Y, 0, (self->Type-1) * TileHeight, TileWidth, TileHeight, self->Image, TileWidth);
    }
}

void CWorldPart_Base_Destroy(CWorldPart* self)
{
    (void)self;
}

void CWorldPart_Delete(CWorldPart* self)
{
    if (!self)
        return;
    self->Vtbl->Destroy(self);
    free(self);
}

void CWorldPart_SetMovesSpeed(CWorldPart* self, int aMoveSpeedX ,int aMoveSpeedY)
{
    self->MoveSpeedX = aMoveSpeedX;
    self->MoveSpeedY = aMoveSpeedY;
}

void CWorldPart_Init(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin)
{
    self->Vtbl = &CWorldPart_BaseVtbl;
    self->PlayFieldX=PlayFieldXin;
    self->PlayFieldY=PlayFieldYin;
    self->Xi=0;
    self->Yi=0;
    self->X=Xoffset+(PlayFieldXin*TileWidth);
    self->Y=Yoffset+(PlayFieldYin*TileHeight);
    self->Type=0;
    self->MoveDelay=0;
    self->MoveDelayCounter=0;
    self->IsMoving = false;
    self->MoveSpeedX=0;
    self->MoveSpeedY=0;
    self->Image = NULL;
    self->ParentList = 0;
    self->AnimPhase=0;
    self->Selected = false;
    self->FirstArriveEventFired = false;
    self->Z=0;
    self->Group=0;
    //not set by the C++ constructor either, set here so a part starts the same every time
    self->PreviousPlayFieldX = PlayFieldXin;
    self->PreviousPlayFieldY = PlayFieldYin;
    self->BHistory = false;
}
