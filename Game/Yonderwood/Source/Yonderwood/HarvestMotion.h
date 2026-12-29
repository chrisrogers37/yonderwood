#pragma once
#include "CoreMinimal.h"

namespace Farm::Harvest
{
inline FName RowPart(int Row,const TCHAR* Part)
{
    return FName(*FString::Printf(TEXT("Row%d%s"),Row,Part));
}

inline constexpr double Neck=7.;
inline double Radius(int Row){return Row%3==0?6.:7.;}
inline double Yaw(int Index){return Index*137.51;}
FVector Center(int Row,int Index);
}
