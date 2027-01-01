#pragma once

#include "PlaceFrame.h"
#include <string>
#include <string_view>
#include <vector>

namespace Farm::Places
{
// Components use [a-z0-9-]+. Reject spelling errors instead of creating aliases.
inline bool ValidId(std::string_view Id)
{
    bool InComponent = false;
    for (char C : Id)
    {
        if (C == '.')
        {
            if (!InComponent) return false;
            InComponent = false;
        }
        else if ((C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') || C == '-')
            InComponent = true;
        else
            return false;
    }
    return InComponent;
}

inline std::string Join(std::string_view Parent, std::string_view Local)
{
    if (!ValidId(Parent) || !ValidId(Local)) return {};
    std::string Full(Parent);
    Full += '.';
    Full.append(Local);
    return Full;
}

// Routes and instances have local IDs and coordinates. Persist Join(Place.Id, Id)
// across moves and reordering. The registry checks uniqueness of the full keys.
struct Route
{
    std::string Id;
    std::vector<Vec> Points;
};

enum class Kind { Bell, GardenWell, DecorativeWell, Pail };

struct Instance
{
    std::string Id;
    Kind Type = Kind::Bell;
    Vec At{};
    double Yaw = 0;
};

struct Place
{
    std::string Id;
    Frame Pose{};
    std::vector<Route> Routes;
    std::vector<Instance> Objects;
};

struct Endpoint
{
    std::string PlaceId;
    std::string RouteId;
    bool AtEnd = false; // false selects the first point, true the last
};

struct Crossing
{
    std::string Id;
    Endpoint A, B;
};

// Place and crossing IDs are already qualified with the region ID.
struct Region
{
    std::string Id;
    std::vector<Place> Places;
    std::vector<Crossing> Crossings;
};
}
