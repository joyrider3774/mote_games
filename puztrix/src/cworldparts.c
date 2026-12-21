#include <string.h>
#include "cworldparts.h"
#include "cbox.h"
#include "levels.h"
//OffStrip, for drawing the board a strip at a time
#include "helperfuncs.h"

//never called, as in the C++ game
static void CWorldParts_Sort(CWorldParts* self) __attribute__((unused));

void CWorldParts_Init(CWorldParts* self)
{
	self->ItemCount = 0;
    self->LevelCount = LEVELS_COUNT;
    self->LevelNumber = 0;
    self->LevelMoves = 1;
	self->DisableSorting = false;
	self->TilesImage = NULL;
	self->GridDirty = true;
}

CWorldParts* CWorldParts_New(void)
{
	CWorldParts* self = (CWorldParts*)malloc(sizeof(CWorldParts));
	if (self)
		CWorldParts_Init(self);
	return self;
}

int CWorldParts_GetLevel(CWorldParts* self)
{
    return self->LevelNumber;
}

bool CWorldParts_CanMoveToRight(CWorldParts* self)
{
    int Teller;
    for(Teller=0;Teller<self->ItemCount;Teller++)
        if(CWorldPart_GetType(self->Items[Teller]) != 5)
        if(CWorldPart_CanMoveTo(self->Items[Teller], CWorldPart_GetPlayFieldX(self->Items[Teller])+1,CWorldPart_GetPlayFieldY(self->Items[Teller])))
            return true;

    return false;
}

bool CWorldParts_CanMoveToUp(CWorldParts* self)
{
    int Teller;
    for(Teller=0;Teller<self->ItemCount;Teller++)
        if(CWorldPart_CanMoveTo(self->Items[Teller], CWorldPart_GetPlayFieldX(self->Items[Teller]),CWorldPart_GetPlayFieldY(self->Items[Teller])-1))
            return true;
    return false;
}

bool CWorldParts_CanMoveToDown(CWorldParts* self)
{
    int Teller;
    for(Teller=0;Teller<self->ItemCount;Teller++)
        if(CWorldPart_CanMoveTo(self->Items[Teller], CWorldPart_GetPlayFieldX(self->Items[Teller]),CWorldPart_GetPlayFieldY(self->Items[Teller])+1))
            return true;
    return false;
}

bool CWorldParts_CanMoveToLeft(CWorldParts* self)
{
    int Teller;
    for(Teller=0;Teller<self->ItemCount;Teller++)
        if(CWorldPart_CanMoveTo(self->Items[Teller], CWorldPart_GetPlayFieldX(self->Items[Teller])-1,CWorldPart_GetPlayFieldY(self->Items[Teller])))
            return true;
    return false;
}

void CWorldParts_SetLevel(CWorldParts* self, int aLevelNumber)
{
    if ((aLevelNumber > 0) && (aLevelNumber <= self->LevelCount))
    {
        self->LevelNumber = aLevelNumber;
        CWorldParts_LoadLevel(self);
    }
    else
    {
        CWorldParts_RemoveAll(self);
        self->LevelNumber = 0;
        self->LevelMoves = 0;
    }
}

bool CWorldParts_IsMoving(CWorldParts* self)
{
    int Teller;
    for (Teller=0;Teller<self->ItemCount;Teller++)
        if(self->Items[Teller]->IsMoving)
            return true;
    return false;
}

void CWorldParts_IncLevel(CWorldParts* self)
{
    if(self->LevelNumber < self->LevelCount)
    {
        self->LevelNumber++;
        CWorldParts_LoadLevel(self);
    }
}

void CWorldParts_DecLevel(CWorldParts* self)
{
    if(self->LevelNumber > 1)
    {
        self->LevelNumber--;
        CWorldParts_LoadLevel(self);
    }
}

void CWorldParts_AssignImage(CWorldParts* self, const uint8_t *Image)
{
    int Teller;
    self->TilesImage = Image;
    for (Teller=0;Teller<self->ItemCount;Teller++)
        CWorldPart_AssignImage(self->Items[Teller], Image);
}

void CWorldParts_RemoveAll(CWorldParts* self)
{
	self->GridDirty = true;
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
	{
		CWorldPart_Delete(self->Items[Teller]);
		self->Items[Teller] = NULL;
	}
	self->ItemCount=0;
}
void CWorldParts_Remove(CWorldParts* self, int PlayFieldXin,int PlayFieldYin)
{
	self->GridDirty = true;
	int Teller1,Teller2;
	for (Teller1=0;Teller1<self->ItemCount;Teller1++)
	{
		if ((CWorldPart_GetPlayFieldX(self->Items[Teller1]) == PlayFieldXin) && (CWorldPart_GetPlayFieldY(self->Items[Teller1]) == PlayFieldYin))
		{
			CWorldPart_Delete(self->Items[Teller1]);
			for (Teller2=Teller1;Teller2<self->ItemCount-1;Teller2++)
				self->Items[Teller2] = self->Items[Teller2+1];
			self->ItemCount--;
			Teller1--;
		}
	}
}

void CWorldParts_RemoveType(CWorldParts* self, int PlayFieldXin,int PlayFieldYin,int Type)
{
	self->GridDirty = true;
	int Teller1,Teller2;
	for (Teller1=0;Teller1<self->ItemCount;Teller1++)
	{
		if ((CWorldPart_GetPlayFieldX(self->Items[Teller1]) == PlayFieldXin) && (CWorldPart_GetPlayFieldY(self->Items[Teller1]) == PlayFieldYin) && (CWorldPart_GetType(self->Items[Teller1]) == Type))
		{
			CWorldPart_Delete(self->Items[Teller1]);
			for (Teller2=Teller1;Teller2<self->ItemCount-1;Teller2++)
				self->Items[Teller2] = self->Items[Teller2+1];
			self->ItemCount--;
			Teller1--;
		}
	}
}


void CWorldParts_Add(CWorldParts* self, CWorldPart *WorldPart)
{
	self->GridDirty = true;
	if( self->ItemCount < NrOfRows*NrOfCols )
	{
		WorldPart->ParentList = self;
		self->Items[self->ItemCount] = WorldPart;
		self->ItemCount++;
		//SortY();
	}
}


static void CWorldParts_Sort(CWorldParts* self)
{
	self->GridDirty = true;
	int Teller1,Teller2,Index;
	CWorldPart *Part;
	if (!self->DisableSorting)
	{
		for (Teller1 = 1; Teller1 <self->ItemCount;Teller1++)
		{
			Index = CWorldPart_GetZ(self->Items[Teller1]);
			Part = self->Items[Teller1];
			Teller2 = Teller1;
			while ((Teller2 > 0) && (CWorldPart_GetZ(self->Items[Teller2-1]) > Index))
			{
				self->Items[Teller2] = self->Items[Teller2 - 1];
				Teller2--;
			}
			self->Items[Teller2] = Part;
		}
	}

}

void CWorldParts_SortY(CWorldParts* self)
{
	self->GridDirty = true;
	int Teller1,Teller2,Index;
	CWorldPart *Part;
	if (!self->DisableSorting)
	{
		for (Teller1 = 1; Teller1 <self->ItemCount;Teller1++)
		{
			Index = CWorldPart_GetPlayFieldY(self->Items[Teller1]);
			Part = self->Items[Teller1];
			Teller2 = Teller1;
			while ((Teller2 > 0) && (CWorldPart_GetPlayFieldY(self->Items[Teller2-1]) < Index))
			{
				self->Items[Teller2] = self->Items[Teller2 - 1];
				Teller2--;
			}
			self->Items[Teller2] = Part;
		}
	}

}

const uint8_t*  CWorldParts_GetAssignedImage(CWorldParts* self)
{
    return self->TilesImage;
}

bool CWorldParts_LoadLevel(CWorldParts* self)
{
    int x,y,type;
    if ((self->LevelNumber <= self->LevelCount) && (self->LevelNumber > 0))
    {
        CWorldParts_RemoveAll(self);
        self->DisableSorting = true;
        //read straight from the flash data in levels.h, one byte at a time, so only
        //the blocks of the current level end up in memory
        const uint8_t *Level = levels_data + (self->LevelNumber-1)*LEVELS_LEVEL_SIZE;
        self->LevelMoves = PLATFORM_READ_BYTE(Level);
        for(y=0;y<NrOfRows;y++)
            for(x=0;x<NrOfCols;x++)
            {
                type = PLATFORM_READ_BYTE(Level + 1 + (y*NrOfCols) + x);
                if(type !=0)
                {
                    CBox* Box = CBox_New(x,y,self->TilesImage,type);
                    //new could not fail in the C++ game, malloc can
                    if (Box)
                        CWorldParts_Add(self, &Box->Base);
                }
            }
        self->DisableSorting = false;
        return true;
    }
    return false;
}

void CWorldParts_Move(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_Move(self->Items[Teller]);
}

void CWorldParts_MoveDown(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_MoveDown(self->Items[Teller]);
}

void CWorldParts_MoveLeft(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_MoveLeft(self->Items[Teller]);
}

void CWorldParts_MoveRight(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_MoveRight(self->Items[Teller]);
}

void CWorldParts_MoveUp(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_MoveUp(self->Items[Teller]);
}

//once a frame, before the screen is painted, see CWorldPart's Animate
void CWorldParts_Animate(CWorldParts* self)
{
	for (int Teller=0;Teller<self->ItemCount;Teller++)
		CWorldPart_Animate(self->Items[Teller]);
}

void CWorldParts_Draw(CWorldParts* self)
{
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
	{
	    //called once for every strip of the screen where it is put together in strips: a block
	    //that is not in the strip being drawn is passed over without asking the drawing calls
	    if (OffPaint(CWorldPart_GetX(self->Items[Teller]), CWorldPart_GetY(self->Items[Teller]), TileWidth, TileHeight))
	        continue;
	    if((CWorldPart_GetPlayFieldX(self->Items[Teller]) >= 0) && (CWorldPart_GetPlayFieldX(self->Items[Teller]) <= NrOfCols) &&
           (CWorldPart_GetPlayFieldY(self->Items[Teller]) >= 0) && (CWorldPart_GetPlayFieldY(self->Items[Teller]) <= NrOfRows))
           {
                CWorldPart_Draw(self->Items[Teller]);
           }
	}
}

//The first block in Items on a cell. It searched every block on every call, and finding out whether a
//block can move asks it again for every block in the way, for every block, at the start of a move,
//on every step of one and on every still frame after it: on the GBA that held moves below the frame
//rate. The answer comes from Grid now, laid out again (the same first block a search would find)
//only after something moved or the order changed, which keeps it exactly what it was
CWorldPart* CWorldParts_GetItemFromPosPlayField(CWorldParts* self, int PlayFieldXin,int PlayFieldYin)
{
    if ((PlayFieldXin < 0) || (PlayFieldXin >= NrOfCols) || (PlayFieldYin < 0) || (PlayFieldYin >= NrOfRows))
    {
        //no block stands off the board, but the search never assumed so
        for (int Teller=0;Teller<self->ItemCount;Teller++)
            if((CWorldPart_GetPlayFieldX(self->Items[Teller]) == PlayFieldXin) && (CWorldPart_GetPlayFieldY(self->Items[Teller]) == PlayFieldYin))
                return self->Items[Teller];
        return NULL;
    }
    if (self->GridDirty)
    {
        memset(self->Grid, 0, sizeof(self->Grid));
        for (int Teller=0;Teller<self->ItemCount;Teller++)
        {
            const int x = CWorldPart_GetPlayFieldX(self->Items[Teller]), y = CWorldPart_GetPlayFieldY(self->Items[Teller]);
            if ((x >= 0) && (x < NrOfCols) && (y >= 0) && (y < NrOfRows) && !self->Grid[y][x])
                self->Grid[y][x] = self->Items[Teller];
        }
        self->GridDirty = false;
    }
    return self->Grid[PlayFieldYin][PlayFieldXin];
}


void CWorldParts_Delete(CWorldParts* self)
{
	if (!self)
		return;
	int Teller;
	for (Teller=0;Teller<self->ItemCount;Teller++)
	{
		CWorldPart_Delete(self->Items[Teller]);
		self->Items[Teller] = NULL;
	}
	free(self);
}
