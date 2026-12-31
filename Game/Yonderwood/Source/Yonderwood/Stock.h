#pragma once
#include "FarmWell.h"
#include "PailPlacement.h"
namespace Farm
{
inline Point BlanketShelf(){return {1100,-1440};}
inline Point TroughSpot(int I){return I==0?Point(835,-1430):Point(223,-637);}
inline Point PailSpot(PailPlacement::Rest Slot)
{
    if(Slot.Yard==PailPlacement::Well)return WellRestSpot();
    const Point Offset=Slot.Edge?Point(Slot.Second?-45.:0.,65.*Slot.Edge):
                                 Point(105.,Slot.Second?48.:0.);
    return TroughSpot(Slot.Yard)+Offset;
}
inline double PailHeight(PailPlacement::Rest Slot)
{
    return Slot.Yard==PailPlacement::Well?WellRestHeight:0.;
}
inline FName StockPart(const TCHAR* Type,int I){return FName(Type,I+1);}
}