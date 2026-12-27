#pragma once
#include "Valley.h"

// One provisional reach of Glenoran's river. Both shore geometry and the
// rendered surface use these banks, so landmarks follow the same bends.
namespace Farm::Glenoran
{
inline const TArray<Point>& Lane()
{
    static const TArray<Point> Route{
        {-13880,-435},{-13540,-320},{-13540,230},{-13560,820},
        {-13760,1320},{-14060,1820},{-14060,2340},{-13810,2920},{-13850,3520}
    };
    return Route;
}

inline constexpr double WaterZ=-652.;
inline double Bank(double X)
{
    const double D=X+13850.;
    return 3750.+118.*FMath::Sin(.0023*D)-65.*FMath::Sin(.0043*D);
}
inline double FarBank(double X)
{
    return Bank(X)+910.+102.*FMath::Sin((X+13850.)*.0027);
}
}
