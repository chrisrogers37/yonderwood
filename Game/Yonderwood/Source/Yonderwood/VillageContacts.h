#pragma once
#include "VillagePlans.h"
#include <array>
#include <cmath>
#include <utility>

namespace Farm::Village
{
// XY solids only. Closed doors retain the continuous wall footprint.
struct Footprint
{
    Places::Vec Center;
    double Width, Depth;
};

inline Footprint WorldBlock(const Places::Frame& frame, Footprint block)
{
    block.Center=frame.World(block.Center);
    // Quarter turns preserve the authored rectangles exactly.
    if(std::fmod(frame.Yaw,90.)==0){
        if(std::fmod(frame.Yaw,180.)!=0)std::swap(block.Width,block.Depth);
        return block;
    }
    const auto axis=Places::Frame{{},frame.Yaw}.World({1,0,0});
    const double c=std::abs(axis.X), s=std::abs(axis.Y);
    return {block.Center,c*block.Width+s*block.Depth,s*block.Width+c*block.Depth};
}

inline std::array<Footprint,13> PotteryBlocks()
{
    // The plinth extends 15 cm on the front and 13 behind.
    std::array<Footprint,13> blocks{{
        {{PotteryWall.Center.X,PotteryWall.Center.Y+1},PotteryWall.Size.X+30,PotteryWall.Size.Y+28},
        {{436,51},284,102},{{417,140},210,86},{{530,128},46,46}, // rack and ware
        {{Kiln.X-189,Kiln.Y+11},98,110}, // billets
        {{Kiln.X,Kiln.Y+131},136,88} // mouth
    }};
    // Seven chords leave room to round the shoulders of the kiln.
    for(int i=-3; i<=3; ++i){
        const double y=35.*i;
        blocks[9+i]={{Kiln.X,Kiln.Y+y},2*std::sqrt(124*124-y*y),35};
    }
    return blocks;
}

inline constexpr std::array<Footprint,6> MillBlocks()
{
    return {{
        {MillBase.Center,MillBase.Size.X+32,MillBase.Size.Y+36},
        {AnnexWall.Center,AnnexWall.Size.X+32,AnnexWall.Size.Y+32},
        {{-573,AnnexWall.Center.Y-AnnexWall.Size.Y/2-24},137,29},
        {{Spare.X,Spare.Y+11},116,24},{GrainTub,70,70},{Sheaves,70,70}
    }};
}

inline constexpr std::array<Footprint,3> WheelBlocks()
{
    return {{
        {Axle,124,466},{{Axle.X+104,Axle.Y},45,205},{{Axle.X-133,Axle.Y},148,120}
    }};
}
}
