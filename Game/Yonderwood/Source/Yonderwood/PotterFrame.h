#pragma once
#include "CoreMinimal.h"

namespace Farm
{
struct PotterFrame
{
    double Time;
    FVector Visitor; // Visitor's eyes relative to the kiln yard, in world axes.
    double Look,Dip;
};
}
