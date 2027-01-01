#pragma once

#include "PlaceDefinition.h"

namespace Farm::Settlement
{
inline Places::Place Home(Places::Frame pose)
{
    constexpr Places::Vec rest{420,145,0};
    return {"fixture.home", pose,
            {{"road", {{520,0,0}, {0,0,0}}}},
            {{"yard.bell", Places::Kind::Bell, {320,-90,118}, 90},
             {"yard.well", Places::Kind::GardenWell, rest, 0},
             {"pail.0", Places::Kind::Pail, rest, 0}}};
}

template<class Painter>
void PaintHome(Painter& p)
{
    // A weathered oak fingerpost. The painted face looks onto the road.
    constexpr unsigned oak=0x76472b, edge=0x492e22, pine=0x255850, gold=0xf4c468;
    p.Block({180,163,80},{68,44,164});
    p.Box({180,163,7},{56,42,22},0x77736a);
    p.Box({180,163,24},{44,36,14},0x989283);
    p.Box({180,163,90},{16,16,120},oak);
    p.Box({180,163,44},{17,17,8},pine);
    p.Box({180,163,147},{23,23,6},edge);
    p.Box({180,163,152},{19,19,5},oak);
    p.Rod({180,163,154},{180,163,162},9,2,0xb77744);

    // Two gilded chevrons point down local -X toward the crossing.
    p.Box({180,152,118},{68,7,34},edge);
    p.Box({180,148,118},{62,2,28},pine);
    for (double x : {162.,182.})
        for (double dz : {-9.,9.})
            p.Rod({x,146,118},{x+12,146,118+dz},2,2,gold);
    for (double x : {153.,207.})
        p.Egg({x,147,118},{1.7,1.4,1.7},0xc69253);

    // Buttercups at the foot of the stone.
    for (double side : {-1.,1.})
    {
        const double x=180+35*side, z=24+5*side;
        p.Egg({x,162,4},{13,11,8},0x52652f);
        p.Rod({x,162,3},{x+4*side,161,z},1,0.6,0x73833d);
        p.Egg({x+4*side,161,z},{3.4,3.4,2.5},0xf7bd39);
    }
}
}
