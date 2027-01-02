#pragma once

#include "ClimateBoundary.h"
#include "PlaceRegistry.h"
#include "ValleyWeather.h"
#include "WeatherEndpoint.h"
#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace Farm::Climate
{
// A validated reciprocal road. Its orientation never follows the current owner.
// Keep the loaded catalog alive and immutable for the duration of the outing.
class CrossingWeather
{
    Places::Vec Seam, TowardB;
    std::string PlaceA, PlaceB, Revision;
    const Catalog* Source = nullptr;
    const Region* RegionA = nullptr;
    const Region* RegionB = nullptr;
    std::uint64_t Seed = 0;
    Weather::Endpoint First, Second;

    CrossingWeather() = default;

public:
    static std::optional<CrossingWeather> Open(const Places::Registry& places,
        const std::string& crossingId, const Catalog& catalog, std::uint64_t seed, double hours)
    {
        const auto* link = places.FindCrossing(crossingId);
        if (!link) return std::nullopt;
        const auto& end = link->B;
        const auto* place = places.FindPlace(end.PlaceId);
        const auto* route = places.FindRoute(Places::Join(end.PlaceId, end.RouteId));
        const auto* a = catalog.ForPlace(link->A.PlaceId);
        const auto* b = catalog.ForPlace(end.PlaceId);
        if (!place || !route || !a || !b) return std::nullopt;

        // Registry validation guarantees a nonzero horizontal segment at either end.
        const auto& points = route->Points;
        const auto seam = place->Pose.World(end.AtEnd ? points.back() : points.front());
        const auto next = place->Pose.World(end.AtEnd ? points[points.size()-2] : points[1]);
        const double dx = next.X - seam.X, dy = next.Y - seam.Y;
        const double span = std::hypot(dx, dy);

        CrossingWeather result;
        result.Seam = seam;
        result.TowardB = {dx / span, dy / span, 0};
        result.PlaceA = link->A.PlaceId;
        result.PlaceB = end.PlaceId;
        result.RegionA = a;
        result.RegionB = b;
        result.Seed = seed;
        result.Source = &catalog;
        result.Revision = catalog.Revision;
        if (!result.Update(catalog, seed, hours)) return std::nullopt;
        return result;
    }

    // Only a committed clock change or successful restore updates the pair.
    // Stage both endpoints so a rejected input cannot leave a half-updated sky.
    bool Matches(const Catalog& catalog, std::uint64_t seed) const
    {
        return &catalog == Source && seed == Seed && catalog.Revision == Revision;
    }

    bool Update(const Catalog& catalog, std::uint64_t seed, double hours)
    {
        if (!Matches(catalog, seed)) return false;
        auto a = First, b = Second;
        if (!a.Update(catalog, seed, PlaceA, hours) ||
            (RegionA != RegionB && !b.Update(catalog, seed, PlaceB, hours))) return false;
        First = std::move(a);
        Second = std::move(b);
        return true;
    }

    int SampleCount() const { return RegionA == RegionB ? 1 : 2; }
    const Weather::Sample& A() const { return First.Read(); }
    const Weather::Sample& B() const { return RegionA == RegionB ? A() : Second.Read(); }
    const Region* RegionFor(std::string_view id) const
    {
        if (id == PlaceA) return RegionA;
        if (id == PlaceB) return RegionB;
        return nullptr;
    }
    const Weather::Sample* ForPlace(std::string_view id) const
    {
        if (id == PlaceA) return &A();
        if (id == PlaceB) return &B();
        return nullptr;
    }

    double Weight(Places::Vec position) const
    {
        return AcrossWeight((position.X-Seam.X)*TowardB.X + (position.Y-Seam.Y)*TowardB.Y);
    }

    Environment At(Places::Vec position) const
    {
        return AcrossBlend(ValleyWeather::Channels(A()), ValleyWeather::Channels(B()), Weight(position));
    }
};

// Rehearsal only. Move the selected binding and its corresponding region and
// profile to either extreme. Never change the live catalog or saved geography.
inline std::optional<Catalog> ScaleTrial(const Catalog& base, std::string_view active,
                                         int extra, bool last)
{
    const auto* region = base.ForPlace(active);
    if (!region || (extra != 1 && extra != 10 && extra != 100)) return std::nullopt;
    const auto* profile = base.ForRegion(region->Id);
    if (!profile) return std::nullopt;

    auto data = base;
    for (int i = 0; i < extra; ++i)
    {
        const auto suffix = "scale-trial." + std::to_string(i);
        auto item = *profile;
        item.Id = "climate." + suffix;
        data.Places.push_back({suffix, "weather." + suffix});
        data.Regions.push_back({data.Places.back().RegionId, item.Id});
        data.Profiles.push_back(std::move(item));
    }
    const auto position = [last](auto& entries, auto match) {
        const auto it = std::find_if(entries.begin(), entries.end(), match);
        std::iter_swap(it, last ? entries.end()-1 : entries.begin());
    };
    position(data.Places, [&](const auto& p){ return p.PlaceId == active; });
    position(data.Regions, [&](const auto& r){ return r.Id == region->Id; });
    position(data.Profiles, [&](const auto& p){ return p.Id == profile->Id; });
    return data;
}
}
