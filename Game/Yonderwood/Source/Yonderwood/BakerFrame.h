#pragma once
#include "Math/Vector.h"

namespace Farm
{
struct BakerFrame
{
    const double Time,Work,Look;
    const FVector Observer; // Eye position relative to the stall, in world axes.
    const double Dip;
};
}
