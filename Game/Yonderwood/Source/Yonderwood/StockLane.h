#pragma once
#include "Valley.h"

namespace Farm::StockLane
{
// Keep this branch separate from the trail list used to seed the old forest.
inline const TArray<Point>& Route()
{
    static const TArray<Point> Lane{
        {-9480,-240},{-9690,-990},{-9530,-1670},{-9140,-2320},{-9060,-3010},
        {-9400,-3720},{-9500,-4350},{-9500,-4850},{-9210,-5490}
    };
    return Lane;
}

inline double Distance(Point P)
{
    if(P.X< -10500 || P.X> -8250 || P.Y>500 || P.Y< -6200)return 1.e9;
    return Valley::TrailDistance(P,Route());
}

inline double YardEdge(Point P)
{
    return FMath::Max(FMath::Abs(P.X+9600)-1500.,FMath::Abs(P.Y+4850)-1300.);
}

inline bool Clearing(Point P)
{
    return YardEdge(P)<220 || Distance(P)<365;
}
}
