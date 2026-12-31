#pragma once

#include <cmath>

namespace Farm
{
// Pick an edge once, when the pour starts. Leave both pails reachable
// even if a second one arrives at the same edge during this outing.
struct PailPlacement
{
    // Edge zero is the original end. At either end of a long trough,
    // use the near long side instead of reaching across all the water.
    struct Rest { int Yard; bool Second=false; int Edge=0; };
    Rest At[2]={{0},{1}};

    void Place(int Id,int Yard,double FromX,double FromY)
    {
        const bool EndOn=std::abs(FromX)>std::abs(FromY);
        const int Edge=EndOn?(FromY< -32.?-1:1):0;
        if(At[Id].Yard==Yard&&At[Id].Edge==Edge)return;
        const auto Other=At[1-Id];
        At[Id]={Yard,Other.Yard==Yard&&Other.Edge==Edge&&!Other.Second,Edge};
    }
};
}
