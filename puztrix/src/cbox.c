#include "cbox.h"
#include "cworldparts.h"
#include "helperfuncs.h"

//what CBox overrides of CWorldPart
static bool CBox_CanMoveTo(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin);
static void CBox_Event_Moving(CWorldPart* self, int ScreenPosX,int ScreenPosY,int ScreenXi, int ScreenYi);
static void CBox_Event_ArrivedOnNewSpot(CWorldPart* self);
static void CBox_Event_BeforeDraw(CWorldPart* self);
static void CBox_Animate(CWorldPart* self);
static void CBox_Draw(CWorldPart* self);

static const CWorldPartVtbl CBox_Vtbl = {
    .Event_ArrivedOnNewSpot = CBox_Event_ArrivedOnNewSpot,
    .Event_BeforeDraw = CBox_Event_BeforeDraw,
    .Event_LeaveCurrentSpot = CWorldPart_Base_Event_LeaveCurrentSpot,
    .Event_Moving = CBox_Event_Moving,
    .MoveTo = CWorldPart_Base_MoveTo,
    .CanMoveTo = CBox_CanMoveTo,
    .Move = CWorldPart_Base_Move,
    .Animate = CBox_Animate,
    .Draw = CBox_Draw,
    .Destroy = CWorldPart_Base_Destroy,
};

void CBox_Init(CBox* self, const int PlayFieldXin,const int PlayFieldYin,const uint8_t *IMG,int ID)
{
    CWorldPart_Init(&self->Base, PlayFieldXin, PlayFieldYin);
    self->Base.Vtbl = &CBox_Vtbl;
    self->Base.Image = IMG;
    self->Base.Type = ID;
    self->Base.MoveSpeedY = 2;
    self->Base.MoveSpeedX = 2;
    self->Base.MoveDelay = 0;
    self->AnimDelay = 0;
    self->Base.AnimPhase = 0;
    self->loops = 0;
    self->Death = false;
    self->Remove = false;
}

CBox* CBox_New(const int PlayFieldXin,const int PlayFieldYin,const uint8_t *IMG,int ID)
{
    CBox* self = (CBox*)malloc(sizeof(CBox));
    if (self)
        CBox_Init(self, PlayFieldXin, PlayFieldYin, IMG, ID);
    return self;
}


static bool CBox_CanMoveTo(CWorldPart* self, const int PlayFieldXin,const int PlayFieldYin)
{
    CWorldPart *Box;
    int DiffX,DiffY;



    if ((PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols) || (PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows))
        return false;

    if (self->Type == 5)
        return false;

    DiffX = self->PlayFieldX - PlayFieldXin;
    DiffY = self->PlayFieldY - PlayFieldYin;



    Box = CWorldParts_GetItemFromPosPlayField(self->ParentList, PlayFieldXin,PlayFieldYin);
    if(Box == NULL)
        return true;
    else
        return CWorldPart_CanMoveTo(Box, CWorldPart_GetPlayFieldX(Box)-DiffX,CWorldPart_GetPlayFieldY(Box)-DiffY);
}


//the death animation: a block that was matched blinks five times and is then marked for removal.
//Once a frame, see CWorldPart's Animate
static void CBox_Animate(CWorldPart* part)
{
    CBox* self = (CBox*)part;
    if(self->Death)
    {
        self->AnimDelay++;
        if(self->AnimDelay == 4)
        {
            self->AnimDelay = 0;
            part->AnimPhase++;
            if (part->AnimPhase == 2)
            {
                part->AnimPhase =0;
                self->loops++;
                if(self->loops == 5)
                {
                    part->AnimPhase = 1;
                    self->Remove = true;
                }
            }
        }
    }
}

static void CBox_Draw(CWorldPart* self)
{
    if (self->Image )
    {
        if (self->AnimPhase == 0)
            //the block's tile out of the sheet by its row, not by moving the pointer along: a card
            //build's picture is a handle and a one bit picture is packed, and neither can be added
            //to as if it were RGB565 pixels in memory
            drawImagePartKeyed(self->X, self->Y, 0, (self->Type-1) * TileHeight, TileWidth, TileHeight, self->Image, TileWidth, true);
    }
}


static void CBox_Event_Moving(CWorldPart* self, int ScreenPosX,int ScreenPosY,int ScreenXi, int ScreenYi)
{
    (void)self; (void)ScreenPosX; (void)ScreenPosY; (void)ScreenXi; (void)ScreenYi;
}

static void CBox_Event_BeforeDraw(CWorldPart* self)
{
    (void)self;
}

static void CBox_Event_ArrivedOnNewSpot(CWorldPart* self)
{
    CWorldPart_MoveTo(self, self->PlayFieldX +(self->PlayFieldX-self->PreviousPlayFieldX),self->PlayFieldY+ (self->PlayFieldY-self->PreviousPlayFieldY),false);
}
