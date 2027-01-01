#pragma once
#include "BendApproach.h"
#include "BendOwnership.h"

namespace Farm::Bend
{
// A presentation window over an existing pair of places. Only the two
// anchors are copied. Neither a checkpoint nor a pooled mesh owns the visit.
struct Detail
{
    Ownership Parts;
    Approach Plan;
    Places::Vec Anchor[2]{};
    int Gaps=0, Stale=0, Duplicates=0;

    bool Bind(const Places::Place& first,const Places::Place& second)
    {
        auto contact=[](const Places::Place& place,Places::Vec& at) {
            if(!place.Pose.Valid()) return false;
            for(const auto& item:place.Objects)
                if(item.Type==Places::Kind::Bell && item.Id=="yard.bell")
                {
                    at=place.Pose.World(item.At);
                    return at.Valid();
                }
            return false;
        };
        Places::Vec a,b;
        if(!contact(first,a) || !contact(second,b) || !Parts.Bind(first.Id,second.Id))
            return false;
        Anchor[0]=a;
        Anchor[1]=b;
        return true;
    }

    // Run once per presentation frame. A failed mount is never advertised as
    // live. A failed removal keeps the old binding and fails the rehearsal.
    template<class Clock,class Render>
    bool Tick(Places::Vec foot,bool paused,Clock now,Render render)
    {
        if(!foot.Valid() || Parts.Id(0).empty()) return false;
        auto distance=[&](Places::Vec p){return std::hypot(p.X-foot.X,p.Y-foot.Y);};
        const double radius[]{distance(Anchor[0]),distance(Anchor[1])};
        auto apply=[&](int owner,int part,bool acquire) {
            if(acquire)
            {
                if(!Parts.Acquire(owner,part)){++Duplicates;return false;}
                if(render(owner,part,true)) return true;
                Parts.Retire(owner,part);
                return false;
            }
            const auto old=Parts.Ticket(owner,part);
            if(!Parts.Live(old) || !render(owner,part,false) ||
               !Parts.Retire(owner,part) || Parts.Live(old))
            {
                ++Stale;
                return false;
            }
            return true;
        };
        if(!Plan.Tick(radius[0],radius[1],paused,now,apply)) return false;
        if(!paused)
            for(int i=0;i<2;++i)
                if(radius[i]<=Approach::NearCm && Parts.Count(i)!=Approach::Parts) ++Gaps;
        return true;
    }
};

// Keep exactly the same authored clumps in the resident and streamed cases.
// Coordinates are relative to the host's local frame.
template<class Painter>
void Flowers(Painter& p,int part)
{
    for(int j=0;j<12;++j)
    {
        const double x=50.+part*85.+(j%4)*8, y=92.+(j/4)*9, z=18.+(j*7)%16;
        p.Rod({x,y,-2},{x+4,y,z},1,.5,0x59763f);
        p.Egg({x+4,y,z},{4,4,3},j%2?0xffbd52:0xe9d5ae);
    }
}
}
