#pragma once

#include "PlaceDefinition.h"
#include <cmath>

namespace Farm::Settlement
{
namespace Road
{
using Places::Vec;
constexpr double epsilon=1e-6; // centimeters, for floating point quarter turns
constexpr double halfWidth=110;

inline bool bounded(Vec p)
{
    return std::abs(p.X)<=1'000'000 && std::abs(p.Y)<=1'000'000 && std::abs(p.Z)<=1'000'000;
}

inline Vec delta(Vec a, Vec b) { return {b.X-a.X,b.Y-a.Y,b.Z-a.Z}; }
inline double length(Vec d) { return std::hypot(d.X,d.Y,d.Z); }
inline double dot(Vec a, Vec b) { return a.X*b.X+a.Y*b.Y; }
inline Vec along(Vec a, Vec d, double t) { return {a.X+d.X*t,a.Y+d.Y*t,a.Z+d.Z*t}; }

inline bool connects(const Places::Endpoint* actual, const Places::Endpoint& expected)
{
    return actual && actual->PlaceId==expected.PlaceId && actual->RouteId==expected.RouteId
           && actual->AtEnd==expected.AtEnd;
}

template<class Stand>
bool supported(Vec a, Vec b, Stand& canStand)
{
    const Vec d=delta(a,b);
    const int steps=static_cast<int>(std::ceil(length(d)/7.));
    if (!canStand(a)) return false;
    for (int i=1;i<=steps;++i)
        if (!canStand(along(a,d,double(i)/steps))) return false;
    return true;
}

struct End { Vec seam, inward; };

template<class Registry, class Stand>
bool inspect(const Registry& index, const Places::Endpoint& end, Stand& canStand, End& out)
{
    const auto* place=index.FindPlace(end.PlaceId);
    const auto* bell=index.FindObject(Places::Join(end.PlaceId,"yard.bell"));
    if (!place || !place->Pose.Valid() || !bell || bell->Type!=Places::Kind::Bell) return false;
    const Places::Frame socket{bell->At,bell->Yaw};
    if (!socket.Valid()) return false;
    const Vec base=place->Pose.World(socket.World({0,0,-118}));
    const Vec stance=place->Pose.World(socket.World({60,0,-118}));
    if (!bounded(base) || !bounded(stance)) return false;

    for (const auto& route : place->Routes)
    {
        if (route.Id!=end.RouteId) continue;
        if (route.Points.size()<2) return false;
        Vec a=place->Pose.World(route.Points.front());
        if (!bounded(a)) return false;
        bool reachable=false;
        for (std::size_t i=1;i<route.Points.size();++i)
        {
            const Vec b=place->Pose.World(route.Points[i]);
            const Vec d=delta(a,b);
            const double span=std::hypot(d.X,d.Y);
            if (!bounded(b) || span<=epsilon || !supported(a,b,canStand)) return false;
            if (end.AtEnd || i==1)
                out=end.AtEnd ? End{b,delta(b,a)} : End{a,d};

            // The level fixture faces the road. Walk the short spur from the
            // centerline to the stance, never through the bell's solid post.
            const double t=dot(delta(a,base),d)/(span*span);
            if (!reachable && t>=0 && t<=1)
            {
                const Vec foot=along(a,d,t);
                const Vec offset=delta(base,foot);
                const double distance=length(offset);
                reachable=distance>=60-epsilon && distance<=halfWidth+epsilon
                    && length(delta(stance,along(base,offset,60/distance)))<=epsilon
                    && supported(foot,stance,canStand);
            }
            a=b;
        }
        return reachable;
    }
    return false;
}
}

template<class Registry, class Stand>
bool Passable(const Registry& index, const Places::Crossing& link, Stand canStand)
{
    if (link.A.PlaceId==link.B.PlaceId || !Road::connects(index.Across(link.A),link.B)
        || !Road::connects(index.Across(link.B),link.A)) return false;
    Road::End a,b;
    if (!Road::inspect(index,link.A,canStand,a) || !Road::inspect(index,link.B,canStand,b)) return false;
    return Road::length(Road::delta(a.seam,b.seam))<=Road::epsilon
        && Road::dot(a.inward,b.inward)<0
        && std::abs(a.inward.X*b.inward.Y-a.inward.Y*b.inward.X)
            <=Road::epsilon*std::hypot(a.inward.X,a.inward.Y)*std::hypot(b.inward.X,b.inward.Y);
}

// The exact seam stays with the current place. Test only toward the opposite
// place, then switch that destination after success. A touch and retreat is
// not a visit. Measure lateral clearance at the intersection, even diagonally.
enum class Passage { Denied, Inside, Across };
inline Passage Classify(Places::Vec from, Places::Vec to, Places::Vec seam, Places::Vec towardNext)
{
    if (!Road::bounded(from) || !Road::bounded(to) || !Road::bounded(seam)
        || !Road::bounded(towardNext) || Road::length(Road::delta(from,to))>30+Road::epsilon) return Passage::Denied;
    const auto d=Road::delta(seam,towardNext);
    const double span=std::hypot(d.X,d.Y);
    if (span<=Road::epsilon) return Passage::Denied;
    const double start=Road::dot(Road::delta(seam,from),d)/span;
    const double finish=Road::dot(Road::delta(seam,to),d)/span;
    if (start>Road::epsilon) return Passage::Denied;
    if (finish<=Road::epsilon) return Passage::Inside;
    const double t=start<0 ? -start/(finish-start) : 0;
    const auto offset=Road::delta(seam,Road::along(from,Road::delta(from,to),t));
    return std::abs(d.X*offset.Y-d.Y*offset.X)/span<=Road::halfWidth+Road::epsilon
        ?Passage::Across:Passage::Denied;
}

inline bool Crosses(Places::Vec from, Places::Vec to, Places::Vec seam, Places::Vec towardNext)
{
    return Classify(from,to,seam,towardNext)==Passage::Across;
}
}
