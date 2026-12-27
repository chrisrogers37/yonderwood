#pragma once
#include "CoreMinimal.h"

namespace Farm
{
// Eye-local palm centres. Pose names are also used by the packaged walks.
enum class Grip { Empty, Reach, Pick, Bowl, Cloth, Handle, Basket, Hay, Bite, Dip, Count };
inline const TCHAR* GripName(Grip Style)
{
    static const TCHAR* Names[]={TEXT("empty"),TEXT("reach"),TEXT("pick"),TEXT("bowl"),
        TEXT("cloth"),TEXT("handle"),TEXT("basket"),TEXT("hay"),TEXT("bite"),TEXT("dip")};
    static_assert(UE_ARRAY_COUNT(Names)==int(Grip::Count));
    return Names[int(Style)];
}

struct HandPose
{
    Grip Style=Grip::Empty;
    FVector At=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
};
}
