#pragma once
#include <algorithm>
#include <cmath>

namespace Farm::Windlass
{
// The line lifts one and a quarter drum turns. A bead makes a sound
// when it reaches the pool, not when it leaves the rim.
constexpr double Radius=11.5, Travel=2.5*3.141592653589793*Radius;
constexpr double Rise=.2, Top=1.55, Release=2.45, Splash=3.65;
constexpr int Beads=4;
constexpr double DropStart(int I){return 1.15+.31*I;}
constexpr double Lift(double Age)
{
    auto Ease=[](double T){
        const double U=std::clamp(T,0.,1.);
        return U*U*(3.-2.*U);
    };
    return Ease((Age-Rise)/(Top-Rise))-Ease((Age-Release)/(Splash-Release));
}
constexpr double DropHeight(int I,double Age)
{
    const double Start=DropStart(I),T=Age-Start;
    return Travel*Lift(Start)+27.-490.*T*T;
}
inline double Impact(int I)
{
    return DropStart(I)+std::sqrt(DropHeight(I,DropStart(I))/490.);
}
}
