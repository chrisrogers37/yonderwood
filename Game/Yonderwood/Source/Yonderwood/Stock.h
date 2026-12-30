#pragma once
#include "Valley.h"
namespace Farm
{
inline Point BlanketShelf(){return {1100,-1440};}
inline Point TroughSpot(int I){return I==0?Point(835,-1430):Point(223,-637);}
inline Point PailSpot(int I){return TroughSpot(I)+Point(105,0);}
inline FName StockPart(const TCHAR* Type,int I){return FName(Type,I+1);}
}