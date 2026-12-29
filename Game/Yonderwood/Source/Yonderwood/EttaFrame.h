#pragma once
#include "CoreMinimal.h"
#include "KitchenResponse.h"

namespace Farm
{
enum class Stitch;

// One frame of visual cues. All positions are in world space.
struct EttaFrame
{
    Stitch State;
    double Time,Phase,Stride,Greeting;
    int Segment;
    FVector2D Feet,MendingChair;
    FVector Observer,Gift;
    bool GlanceAtGift;
    SupperGesture Reply;
};
}
