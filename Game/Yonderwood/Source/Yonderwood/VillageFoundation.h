#pragma once

#include "VillagePlans.h"

namespace Farm::Village
{
// Sample the rendered soil at half-cell intervals or closer, including every
// corner. Extend only the buried core. Courses, thresholds and the wall head
// retain their authored levels and the stonework consumes the same seed.
template<class Ground>
Wall SeatedWall(Wall wall, const Places::Frame& frame, Ground ground)
{
    constexpr double Spacing=20, Burial=4;
    const double left=wall.Center.X-wall.Size.X*.5, right=left+wall.Size.X;
    const double front=wall.Center.Y-wall.Size.Y*.5, back=front+wall.Size.Y;
    const double base=wall.Center.Z-wall.Size.Z*.5;
    double bottom=base;
    auto probe=[&](double x,double y){
        const Places::Vec p=frame.World({x,y,0});
        const double z=ground(p.X,p.Y)-p.Z-Burial;
        if(z<bottom)bottom=z;
    };
    for(double d=0;d<wall.Size.X;d+=Spacing){
        probe(left+d,front);
        probe(right-d,back);
    }
    for(double d=0;d<wall.Size.Y;d+=Spacing){
        probe(right,front+d);
        probe(left,back-d);
    }
    wall.Size.Z+=base-bottom;
    wall.Center.Z-=(base-bottom)*.5;
    return wall;
}
}
