#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace Farm::Climate
{
enum class Event : std::uint8_t { Clear, Overcast, Rain, Mist };

struct Environment
{
    double Cloud, Precipitation, Mist; // Fractions in [0, 1].
    double Wind; // Multiplier in [0, 2].
};

struct Profile
{
    std::string Id;
    std::uint32_t PeriodSeconds, TransitionSeconds; // World time.
    // Both arrays follow Event order. Widths sum to 10,000.
    std::array<std::uint16_t, 4> Bins;
    std::array<Environment, 4> Conditions;
};

struct Region
{
    std::string Id, ProfileId;
};

struct Catalog
{
    std::string Revision;
    std::vector<Profile> Profiles;
    std::vector<Region> Regions;
    struct Binding { std::string PlaceId, RegionId; };
    std::vector<Binding> Places;

    // Returned pointers borrow records from the immutable loaded catalog.
    const Region* ForPlace(std::string_view PlaceId) const
    {
        for (const auto& Entry : Places)
        {
            if (Entry.PlaceId != PlaceId) continue;
            for (const auto& Area : Regions)
                if (Area.Id == Entry.RegionId) return &Area;
            return nullptr;
        }
        return nullptr;
    }

    const Profile* ForRegion(std::string_view RegionId) const
    {
        for (const auto& Area : Regions)
        {
            if (Area.Id != RegionId) continue;
            for (const auto& ClimateProfile : Profiles)
                if (ClimateProfile.Id == Area.ProfileId) return &ClimateProfile;
            return nullptr;
        }
        return nullptr;
    }
};
}
