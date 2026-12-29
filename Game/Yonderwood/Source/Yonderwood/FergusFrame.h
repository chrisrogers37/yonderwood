#pragma once
#include "CoreMinimal.h"

namespace Farm
{
struct FergusFrame
{
    double Time;
    double Tie;
    double Attention;
    FVector Visitor; // Visitor's eyes relative to the bench base, in world axes.
};
}
