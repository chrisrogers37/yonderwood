#pragma once

#include "ClimateCatalog.h"
#include <cstddef>
#include <cstdint>

namespace Farm::Weather
{
// A point-in-time value. No catalog references or accumulated animation state.
struct Sample
{
    std::int64_t Period = 0;
    Climate::Event Previous = Climate::Event::Clear;
    Climate::Event Current = Climate::Event::Clear;
    Climate::Event Next = Climate::Event::Clear;
    double Blend = 1, Cloud = 0, Precipitation = 0, Mist = 0, Wind = 1;
};

// Elapsed is in world seconds within the validated half-open period.
// Ease only after its boundary so Next cannot change the present controls.
inline Sample Transition(const Climate::Profile& profile, std::int64_t period, double elapsed,
                         Climate::Event previous, Climate::Event current, Climate::Event next)
{
    if (period == 0) previous = current;
    const auto& to = profile.Conditions[static_cast<std::size_t>(current)];
    if (previous == current || elapsed >= profile.TransitionSeconds)
        return {period, previous, current, next, 1, to.Cloud, to.Precipitation, to.Mist, to.Wind};

    const auto& from = profile.Conditions[static_cast<std::size_t>(previous)];
    const double t = elapsed / profile.TransitionSeconds;
    const double blend = t * t * (3 - 2 * t);
    const auto mix = [blend](double a, double b) { return a + blend * (b - a); };
    return {period, previous, current, next, blend,
            mix(from.Cloud, to.Cloud), mix(from.Precipitation, to.Precipitation),
            mix(from.Mist, to.Mist), mix(from.Wind, to.Wind)};
}
}
