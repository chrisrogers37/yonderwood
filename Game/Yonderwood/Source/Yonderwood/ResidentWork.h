#pragma once
#include "ResidentVisit.h"
#include <cmath>

namespace Farm::Distant
{
// The baker's existing loop runs at its original pace at 12x world speed.
// Sample absolute outing hours so a jump needs no intervening animation ticks.
inline double WorkSeconds(double StartHour,double WorldHour)
{
    constexpr double SecondsPerHour=3600./12.;
    const double Work=(WorldHour-StartHour)*SecondsPerHour;
    return std::isfinite(Work) && Work>0 ? Work : 0.;
}

// One per resident. Only suspend when the visitor is known to be far away.
// Both edges use cumulative active seconds, excluding the next local tick.
class ResidentAbsence
{
public:
    void Leave(double ActiveSeconds)
    {
        if(Since<0 && std::isfinite(ActiveSeconds) && ActiveSeconds>=0)Since=ActiveSeconds;
    }

    void Resume(ResidentVisit& Visit,double ActiveSeconds)
    {
        if(Since<0 || !std::isfinite(ActiveSeconds) || ActiveSeconds<Since)return;
        const double Elapsed=ActiveSeconds-Since;
        Since=-1;
        if(Elapsed>0){
            // A single out-of-view interval lets ResidentVisit apply its own
            // departure and cooldown rules before the next genuine sighting.
            const ResidentSight::View Far{{},ResidentVisit::Leave,ResidentSight::Result::OutsideCone};
            Visit.Advance(Elapsed,Far);
        }
    }

private:
    double Since=-1;
};
}
