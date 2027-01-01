#pragma once
#include <cmath>

namespace Farm::ShutterContact
{
inline constexpr double LatchDelay=.13;
inline constexpr double TravelRate=152.; // degrees per active second
inline constexpr double RepeatDelay=.74;

// InwardDot uses the unnormalized eye-to-window ray and the window's inward axis.
inline bool Aligned(double Distance,double Cosine,double InwardDot)
{
    return std::isfinite(Distance) && std::isfinite(Cosine) && std::isfinite(InwardDot)
        && Distance>0. && Distance<=195. && Cosine>=.94 && InwardDot<0.;
}

struct Decision
{
    bool Activate;
    const char* Verb;
};

// Called for a selected target only. Consume this frame even when silent.
// Age is active time since the player's last shutter use, across all windows.
inline Decision Decide(double Age,bool Closed,bool Press,bool Click)
{
    if(!std::isfinite(Age) || Age<RepeatDelay)return {false,""};
    if(Press || Click)return {true,""};
    return {false,Closed?"Open shutters":"Close shutters"};
}
}
