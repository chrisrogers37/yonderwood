#pragma once
#include <cmath>

namespace Farm::Distant
{
struct ClockStep
{
    double ActiveSeconds, WorldHours, PresentationSeconds;
};

// Keep only the Kahan rounding correction. Reset with {} on waits and restores.
class WorldSum
{
    double Error=0.;
public:
    double Add(double absoluteHour, double deltaHours)
    {
        if(deltaHours==0.)return absoluteHour;
        const double adjusted=deltaHours-Error;
        // Force rounding before measuring the loss, even under reassociation.
        const volatile double next=absoluteHour+adjusted;
        const volatile double applied=next-absoluteHour;
        Error=applied-adjusted;
        return next;
    }
};

inline double WorldRate(double normalRate, bool dialogue)
{
    if(!std::isfinite(normalRate) || normalRate<=0.)return 0.;
    return dialogue ? 1. : normalRate;
}

// Deltas for one capped game tick. Waiting changes only the world endpoint.
inline ClockStep Step(double seconds, double normalRate, bool dialogue, bool paused)
{
    if(paused || !std::isfinite(seconds) || seconds<=0.)return {};
    return {seconds,seconds*WorldRate(normalRate,dialogue)/3600.,seconds};
}
}
