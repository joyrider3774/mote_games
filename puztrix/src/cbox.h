#ifndef CBOX_H
#define CBOX_H

#include "cworldpart.h"

//The C++ class CBox, a CWorldPart: the part comes first in it, so a CBox* is a CWorldPart* and the
//other way round for a part that is a box. Every part of the board is one
typedef struct CBox
{
    CWorldPart Base;
    //private
    int loops;
    int AnimDelay;
    //public
    bool Death,Remove;
} CBox;

//new CBox(...): NULL when there is no memory for it
CBox* CBox_New(const int PlayFieldXin,const int PlayFieldYin,const uint8_t *IMG,int ID);
//the constructor, on memory the caller has
void CBox_Init(CBox* self, const int PlayFieldXin,const int PlayFieldYin,const uint8_t *IMG,int ID);

#endif
