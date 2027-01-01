#pragma once

#include "PlaceDefinition.h"
#include <algorithm>
#include <utility>

namespace Farm::Places
{
// A small owned snapshot. Keep IDs across successful loads, never pointers.
class Registry
{
public:
    bool Load(const Region& source)
    {
        Registry candidate;
        candidate.Data = source;
        Diagnostic = candidate.Validate();
        if (!Diagnostic.empty()) return false;
        Data = std::move(candidate.Data);
        return true;
    }

    const std::string& Error() const { return Diagnostic; }

    const Place* FindPlace(const std::string& id) const
    {
        for (const Place& place : Data.Places)
            if (place.Id == id) return &place;
        return nullptr;
    }

    const Route* FindRoute(const std::string& id) const
    {
        for (const Place& place : Data.Places)
            for (const Route& route : place.Routes)
                if (Join(place.Id, route.Id) == id) return &route;
        return nullptr;
    }

    const Instance* FindObject(const std::string& id) const
    {
        for (const Place& place : Data.Places)
            for (const Instance& object : place.Objects)
                if (Join(place.Id, object.Id) == id) return &object;
        return nullptr;
    }

    const Crossing* FindCrossing(const std::string& id) const
    {
        for (const Crossing& crossing : Data.Crossings)
            if (crossing.Id == id) return &crossing;
        return nullptr;
    }

    const Endpoint* Across(const Endpoint& from) const
    {
        for (const Crossing& crossing : Data.Crossings)
        {
            if (Same(from, crossing.A)) return &crossing.B;
            if (Same(from, crossing.B)) return &crossing.A;
        }
        return nullptr;
    }

private:
    Region Data;
    std::string Diagnostic;

    static bool Same(const Endpoint& a, const Endpoint& b)
    {
        return a.PlaceId == b.PlaceId && a.RouteId == b.RouteId && a.AtEnd == b.AtEnd;
    }

    // Match both components. A dotted route on another place could produce
    // the same concatenated spelling as a nonexistent endpoint.
    bool Resolves(const Endpoint& end) const
    {
        if (const Place* place = FindPlace(end.PlaceId))
            for (const Route& route : place->Routes)
                if (route.Id == end.RouteId) return true;
        return false;
    }

    static bool ValidRoad(const Route& route, const Frame& pose)
    {
        if (route.Points.size() < 2) return false;
        Vec previous{};
        for (std::size_t i = 0; i < route.Points.size(); ++i)
        {
            const Vec& point = route.Points[i];
            if (!point.Valid()) return false;
            const Vec world = pose.World(point);
            if (!world.Valid()) return false;
            // Roads need a horizontal direction at each segment.
            if (i > 0 && previous.X == world.X && previous.Y == world.Y)
                return false;
            previous = world;
        }
        return true;
    }

    std::string Validate() const
    {
        if (!ValidId(Data.Id)) return "Invalid region ID";
        const std::string prefix = Data.Id + ".";
        std::vector<std::string> ids;
        auto claim = [&](const std::string& id)
        {
            if (!ValidId(id) || id.compare(0, prefix.size(), prefix) != 0 ||
                std::find(ids.begin(), ids.end(), id) != ids.end()) return false;
            ids.push_back(id);
            return true;
        };

        for (const Place& place : Data.Places)
        {
            if (!claim(place.Id)) return "Invalid or duplicate place ID " + place.Id;
            if (!place.Pose.Valid()) return "Invalid place transform " + place.Id;
            for (const Route& route : place.Routes)
            {
                const auto id = Join(place.Id, route.Id);
                if (!claim(id)) return "Invalid or duplicate route ID " + place.Id + "." + route.Id;
                if (!ValidRoad(route, place.Pose)) return "Invalid route geometry " + id;
            }
            for (const Instance& object : place.Objects)
            {
                const auto id = Join(place.Id, object.Id);
                if (!claim(id)) return "Invalid or duplicate object ID " + place.Id + "." + object.Id;
                if (!Frame{object.At, object.Yaw}.Valid() || !place.Pose.World(object.At).Valid())
                    return "Invalid object transform " + id;
                switch (object.Type)
                {
                    case Kind::Bell:
                    case Kind::GardenWell:
                    case Kind::DecorativeWell:
                    case Kind::Pail: break;
                    default: return "Unknown object kind " + id;
                }
            }
        }

        std::vector<const Endpoint*> bound;
        for (const Crossing& crossing : Data.Crossings)
        {
            if (!claim(crossing.Id)) return "Invalid or duplicate crossing ID " + crossing.Id;
            for (const Endpoint* end : {&crossing.A, &crossing.B})
            {
                if (!Resolves(*end)) return "Missing endpoint on " + crossing.Id;
                for (const Endpoint* prior : bound)
                    if (Same(*end, *prior)) return "Repeated endpoint on " + crossing.Id;
                bound.push_back(end);
            }
        }
        return {};
    }
};
}
