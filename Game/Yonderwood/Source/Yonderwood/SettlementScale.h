#pragma once

#include "SettlementHome.h"
#include "SettlementNeighbor.h"
#include <cmath>
#include <utility>

namespace Farm::Settlement
{
namespace Scale
{
inline bool SamePoint(Places::Vec a, Places::Vec b)
{
    return a.X==b.X && a.Y==b.Y && a.Z==b.Z;
}

inline bool InBounds(Places::Vec v)
{
    constexpr double limit=1'000'000;
    return std::abs(v.X)<=limit && std::abs(v.Y)<=limit && std::abs(v.Z)<=limit;
}

// Keep the same authored road, contacts and item population in each comparison.
inline bool Matches(const Places::Place& place, const Places::Place& source)
{
    if (place.Id!=source.Id || !place.Pose.Valid() || std::abs(place.Pose.Yaw)>360 ||
        !InBounds(place.Pose.Origin) || place.Routes.size()!=1 || place.Routes.front().Id!="road" ||
        place.Objects.size()!=source.Objects.size()) return false;
    const auto& points=place.Routes.front().Points;
    const auto& expected=source.Routes.front().Points;
    if (points.size()!=expected.size()) return false;
    for (std::size_t i=0; i<points.size(); ++i)
        if (!SamePoint(points[i],expected[i]) || !InBounds(place.Pose.World(points[i]))) return false;
    for (std::size_t i=0; i<place.Objects.size(); ++i)
    {
        const auto& a=place.Objects[i];
        const auto& b=source.Objects[i];
        if (a.Id!=b.Id || a.Type!=b.Type || a.Yaw!=b.Yaw || !SamePoint(a.At,b.At) ||
            !InBounds(place.Pose.World(a.At))) return false;
    }
    return true;
}

inline bool Connected(const Places::Endpoint& home, const Places::Endpoint& neighbor)
{
    return home.PlaceId=="fixture.home" && home.RouteId=="road" && home.AtEnd &&
           neighbor.PlaceId=="fixture.neighbor" && neighbor.RouteId=="road" && !neighbor.AtEnd;
}
}

// Count includes the visible neighbor, excludes the fixed host. Only the two
// authored definitions participate in drawing, crossings and portable state.
inline bool Populate(Places::Region& region, int count, unsigned seed)
{
    if ((count!=1 && count!=10 && count!=100) || region.Id!="fixture" ||
        region.Places.size()!=2 || region.Crossings.size()>1) return false;
    if (!region.Crossings.empty())
    {
        const auto& link=region.Crossings.front();
        if (link.Id!="fixture.crossing.road" ||
            !(Scale::Connected(link.A,link.B) || Scale::Connected(link.B,link.A))) return false;
    }

    const int first=region.Places.front().Id=="fixture.home" ? 0 : 1;
    const auto& home=region.Places[first];
    const auto& neighbor=region.Places[1-first];
    if (!Scale::Matches(home,Home(home.Pose)) || !Scale::Matches(neighbor,Neighbor(neighbor.Pose)) ||
        !Scale::SamePoint(home.Pose.Origin,neighbor.Pose.Origin) ||
        std::abs(std::remainder(neighbor.Pose.Yaw-home.Pose.Yaw-90,360.))>1e-8) return false;
    if (count==1) return true;

    auto places=region.Places;
    places.reserve(count+1);
    for (int i=0; i<count-1; ++i)
    {
        // Fixed 500 m grid starting 2 km away. No random stream, no dependence
        // on the total population. Seeds translate the grid by at most 10 m per axis.
        const auto origin=home.Pose.World({200000.+50000.*(i%10)+seed%1001,
                                         50000.*(i/10)+(seed/1001)%1001,0});
        const double yaw=std::remainder(neighbor.Pose.Yaw+90.*((seed+i)%4),360.);
        // The visible well belongs to the authored street, not to the dormant population.
        Places::Place distant{neighbor.Id,neighbor.Pose,neighbor.Routes,{neighbor.Objects.front()}};
        distant.Id=Places::Join(region.Id,"synthetic-"+std::to_string(i+1));
        distant.Pose={origin,yaw};
        if (!Scale::InBounds(origin) || !Scale::InBounds(distant.Pose.World(distant.Objects.front().At)))
            return false;
        for (auto point : distant.Routes.front().Points)
            if (!Scale::InBounds(distant.Pose.World(point))) return false;
        places.push_back(std::move(distant));
    }
    region.Places.swap(places);
    return true;
}
}
