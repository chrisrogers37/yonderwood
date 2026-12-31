#pragma once
#include "Valley.h"

namespace Farm
{
inline Point CropWell(){return {-1180,-3190};}
inline constexpr double CropWellReach=210.;
inline Point WellRestSpot(){return CropWell()+Point(116,65);}
inline constexpr double WellRestHeight=42.;
}