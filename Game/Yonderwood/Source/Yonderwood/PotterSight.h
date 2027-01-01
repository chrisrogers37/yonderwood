#pragma once
#include "ResidentSight.h"

namespace Farm
{
inline ResidentSight::View PotterView(ResidentSight::Point Origin,ResidentSight::Point PlayerEye,
                                      double ForwardX=0.,double ForwardY=1.)
{
    // Potter.cpp mounts the wheel facing +Y. Neck + EyeLine stays fixed
    // for visibility so the glance itself cannot move the sight boundary.
    const ResidentSight Site{Origin,ForwardX,ForwardY,{-13,0,120}};
    constexpr ResidentSight::Box Opaque[]={
        // KilnHouse.cpp Frame plaster, centered at Sill + (0,-341,155).
        // In wheel axes forward is yard Y and right is negative yard X.
        {{-957,-595,-18},{-305,575,328}},
        // Conservative bounds on the upper wheel disk and the thrown clay.
        // Both are below even a crouching visitor's eyes on the level path.
        {{-8,-32,53},{56,32,63}},
        {{12,-12,62},{36,12,90}}
    };
    return Site.Observe(PlayerEye,Opaque,sizeof(Opaque)/sizeof(Opaque[0]));
}
}
