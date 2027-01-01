#pragma once

#include "WeatherForecast.h"
#include <string>

namespace Farm::Weather
{
// Borrow only from the immutable catalog, which must outlive this endpoint.
// Place IDs can come from short-lived views and are copied on a successful move.
class Endpoint
{
public:
    // The tests count calls to the same two lookups on a decorated Climate::Catalog.
    template<class Catalog>
    bool Update(const Catalog& catalog, std::uint64_t seed,
                std::string_view placeId, double absoluteHours)
    {
        const double seconds = WorldSeconds(absoluteHours);
        if (seconds < 0 || placeId.empty() || catalog.Revision.empty()) return false;
        const bool samePlace = Source == &catalog && Place == placeId;
        const auto* region = samePlace ? Region : catalog.ForPlace(placeId);
        if (!region) return false;
        const bool sameRegion = Source == &catalog && region == Region;
        const auto* profile = sameRegion ? Profile : catalog.ForRegion(region->Id);
        if (!profile) return false;
        const auto window = Locate(seconds, profile->PeriodSeconds);
        if (!window) return false;

        // During ordinary play the next period is already known. Draw only
        // the new lookahead. A jump or restore resolves a bounded window.
        const auto period = window->Period;
        const bool reuse = sameRegion && seed == Seed;
        if (reuse && period == Value.Period)
            Value = Transition(*profile, period, window->Elapsed, Value.Previous, Value.Current, Value.Next);
        else if (reuse && period == Value.Period + 1)
        {
            const auto next = Select(profile->Bins, Draw(seed, region->Id, period + 1));
            if (!next) return false;
            Value = Transition(*profile, period, window->Elapsed, Value.Current, Value.Next, *next);
        }
        else
        {
            const auto sample = Detail::Resolve(*profile, seed, region->Id, *window);
            if (!sample) return false;
            Value = *sample;
        }

        if (!samePlace) Place.assign(placeId);
        Source = &catalog;
        Region = region;
        Profile = profile;
        Seed = seed;
        return true;
    }

    // A rejected change leaves both the last good binding and its sample intact.
    const Sample& Read() const { return Value; }
    const Climate::Region& Area() const { return *Region; }

private:
    const Climate::Catalog* Source = nullptr;
    std::string Place;
    const Climate::Region* Region = nullptr;
    const Climate::Profile* Profile = nullptr;
    std::uint64_t Seed = 0;
    Sample Value{};
};
}
