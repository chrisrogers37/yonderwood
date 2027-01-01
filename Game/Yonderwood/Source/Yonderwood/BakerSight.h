#pragma once
#include "ResidentSight.h"

namespace Farm
{
// Origin is BakerSpot at eye height, 152 cm above the stall floor.
// Keep boxes in stall axes so a second counter can face another direction.
inline ResidentSight::View BakerView(ResidentSight::Point Origin,ResidentSight::Point PlayerEye,
                                     double ForwardX=-1.,double ForwardY=0.)
{
    // Village.cpp Bread / Counter. Wall 63 cm behind, front 174 cm
    // from wall, posts at +/-179. Allow for the rough hewn post edges.
    constexpr ResidentSight::Box Boxes[]={
        {{-63,-186,-152},{123,186,-60}}, // low counter and bread board
        {{102,-188,-152},{120,-170,86}},
        {{102,170,-152},{120,188,86}}
    };
    const ResidentSight Site{Origin,ForwardX,ForwardY,{0,0,0}};
    return Site.Observe(PlayerEye,Boxes,3);
}
}
