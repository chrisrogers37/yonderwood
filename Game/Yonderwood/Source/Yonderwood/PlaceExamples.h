#pragma once

#include "PlaceDefinition.h"
#include <algorithm>

namespace Farm::Places
{
// Place the whole authored region without flattening relative offsets.
inline void Anchor(Region& Data,Vec Origin)
{
    for(auto& Area:Data.Places) Area.Pose.Origin=Frame{Origin}.World(Area.Pose.Origin);
}

// Test data only. The seam is local (0,0,0) in both places. Bell positions
// are cord contacts. A point 90 cm along object +X is on the road.
inline Region Example(bool Home=true, bool Neighbor=true, bool Reverse=false)
{
    Region Data{"fixture",{},{}};
    const Instance Bell{"yard.bell",Kind::Bell,{320,-90,118},90};
    if (Home)
        Data.Places.push_back({"fixture.home",{},
            {{"road",{{520,0,0},{0,0,0}}}},
            {Bell,{"yard.well",Kind::GardenWell,{210,150,0},-90},
             {"pail.0",Kind::Pail,{286,150,0},-90}}});
    if (Neighbor)
        Data.Places.push_back({"fixture.neighbor",{{},90},
            {{"road",{{0,0,0},{0,520,0}}}},
            {{Bell.Id,Bell.Type,{-90,320,118},0},
             {"yard.well",Kind::DecorativeWell,{150,210,0},180}}});
    if (Home && Neighbor)
        Data.Crossings.push_back({"fixture.crossing.road",
            {"fixture.home","road",true},{"fixture.neighbor","road",false}});
    if (Reverse) std::reverse(Data.Places.begin(),Data.Places.end());
    return Data;
}
}
