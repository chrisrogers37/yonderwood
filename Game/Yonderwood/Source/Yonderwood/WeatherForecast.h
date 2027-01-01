#pragma once

#include "WeatherClock.h"
#include "WeatherDraw.h"
#include "WeatherTransition.h"

namespace Farm::Weather
{
namespace Detail
{
inline std::optional<Sample> Resolve(const Climate::Profile& profile, std::uint64_t seed,
                                     std::string_view regionId, Window window)
{
    if (regionId.empty() || profile.Id.empty() || profile.PeriodSeconds > 86400 ||
        !profile.TransitionSeconds || profile.TransitionSeconds >= profile.PeriodSeconds)
        return std::nullopt;
    for (const auto& e : profile.Conditions)
        if (!(e.Cloud >= 0 && e.Cloud <= 1 && e.Precipitation >= 0 && e.Precipitation <= 1 &&
              e.Mist >= 0 && e.Mist <= 1 && e.Wind >= 0 && e.Wind <= 2))
            return std::nullopt;

    const auto event = [&](std::int64_t period) {
        return Select(profile.Bins, Draw(seed, regionId, period));
    };
    const auto period = window.Period;
    const auto current = event(period);
    if (!current) return std::nullopt;
    // The same validated bin widths cover every draw. Day zero has no history.
    const auto previous = period ? *event(period - 1) : *current;
    return Transition(profile, period, window.Elapsed, previous, *current, *event(period + 1));
}
}

// A dormant region needs no ticking object. Resolve just the three slots at
// the requested endpoint, even after a long wait or a backwards test restore.
inline std::optional<Sample> At(const Climate::Catalog& catalog, std::uint64_t seed,
                                std::string_view regionId, double worldSeconds)
{
    const auto* profile = catalog.ForRegion(regionId);
    if (!profile || catalog.Revision.empty()) return std::nullopt;
    const auto window = Locate(worldSeconds, profile->PeriodSeconds);
    if (!window) return std::nullopt;
    return Detail::Resolve(*profile, seed, regionId, *window);
}

inline std::optional<Sample> ForPlace(const Climate::Catalog& catalog, std::uint64_t seed,
                                      std::string_view placeId, double worldSeconds)
{
    const auto* region = catalog.ForPlace(placeId);
    if (!region || placeId.empty()) return std::nullopt;
    return At(catalog, seed, region->Id, worldSeconds);
}
}
