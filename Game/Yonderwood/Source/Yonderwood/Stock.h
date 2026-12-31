#pragma once
#include "Valley.h"
#include "PailPlacement.h"
namespace Farm
{
inline Point BlanketShelf(){return {1100,-1440};}
inline Point TroughSpot(int I){return I==0?Point(835,-1430):Point(223,-637);}
inline Point PailSpot(PailPlacement::Rest Slot)
{
    const Point Offset=Slot.Edge?Point(Slot.Second?-45.:0.,65.*Slot.Edge):
                                 Point(105.,Slot.Second?48.:0.);
    return TroughSpot(Slot.Yard)+Offset;
}
inline FName StockPart(const TCHAR* Type,int I){return FName(Type,I+1);}
}