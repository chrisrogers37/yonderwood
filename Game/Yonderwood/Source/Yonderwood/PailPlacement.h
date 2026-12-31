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
    static constexpr int Well=2;
    Rest At[2]={{0},{1}};
    bool Full[2]={};

    // A held pail remembers its return spot, but leaves that spot free.
    int Occupant(int Held) const
    {
        for(int Id=0;Id<2;++Id)
            if(Id!=Held&&At[Id].Yard==Well)return Id;
        return -1;
    }

    bool RestAtWell(int Id)
    {
        if(Id<0||Id>=2||Occupant(Id)!=-1)return false;
        At[Id]={Well};
        return true;
    }

    bool Fill(int Id)
    {
        if(Id<0||Id>=2||Full[Id])return false;
        Full[Id]=true;
        return true;
    }

    bool Empty(int Id)
    {
        if(Id<0||Id>=2||!Full[Id])return false;
        Full[Id]=false;
        return true;
    }

    void Place(int Id,int Yard,double FromX,double FromY)
    {
        if(Id<0||Id>=2||Yard<0||Yard>=2)return;
        const bool EndOn=std::abs(FromX)>std::abs(FromY);
        const int Edge=EndOn?(FromY< -32.?-1:1):0;
        if(At[Id].Yard==Yard&&At[Id].Edge==Edge)return;
        const auto Other=At[1-Id];
        At[Id]={Yard,Other.Yard==Yard&&Other.Edge==Edge&&!Other.Second,Edge};
    }
};
}
