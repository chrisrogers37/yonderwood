#pragma once
#include <algorithm>
#include <cmath>

namespace Farm::WindowWind
{
// Leave room for a stronger draft at the opening without adding a voice
// or pushing component multipliers above unity. The PCM peak stays below
// .98 even for full-scale noise. Compensate outdoors and behind closed glass.
inline constexpr double Draft=2.75;
static_assert((.34+.065)*.8*Draft<.98);
struct Mix { double Wind,DayBirds; };

// Use the registered opening's actual hinge fraction and listener-to-window
// distance in 3D. The last shutter touched may be in a different room.
inline Mix Levels(double Gust,double Open01,double DistanceCm,bool Inside,bool LocalLoft)
{
    const double Outside=.52+.48*(std::isfinite(Gust)?std::clamp(Gust,0.,1.):0.);
    if(!Inside)return {Outside/Draft,1.};
    constexpr double Shelter=.19, NearCm=195., FarCm=280.;
    if(!LocalLoft||!std::isfinite(Open01)||!std::isfinite(DistanceCm)||DistanceCm<0.)
        return {Shelter/Draft,Shelter};
    const double U=std::clamp((FarCm-DistanceCm)/(FarCm-NearCm),0.,1.);
    const double Exposure=std::clamp(Open01,0.,1.)*U*U*(3.-2.*U);
    return {Shelter/Draft+Exposure*(Outside-Shelter/Draft),
            Shelter+Exposure*(1.-Shelter)};
}
}
