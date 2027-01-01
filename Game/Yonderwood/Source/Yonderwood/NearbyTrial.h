#pragma once

#include "NearbyQueries.h"
#include "PlaceExamples.h"
#include <array>

namespace Farm::Nearby
{
// Only created by an explicit rehearsal. Rendering and support registration
// consume the same patches. The two places share a shoulder at road height.
struct Trial
{
    Queries World;
    std::array<Patch,5> Floors{};
    std::array<Target,2> Sockets{};
    std::array<std::string,2> Ids{};
    std::array<Handle,2> Posts{};
    static constexpr Places::Vec PostHalf{8,8,114};

    Places::Frame Post(int i) const
    {
        const auto& pose=Sockets[i].Pose;
        return {pose.World({54,30,PostHalf.Z-118}),pose.Yaw};
    }

    bool Start(Places::Frame origin)
    {
        if(!origin.Valid() || !Ids[0].empty())return false;
        auto region=Places::Example();
        Places::Frame neighbor;
        for(auto& area:region.Places)
        {
            const int i=area.Id=="fixture.home"?0:1;
            area.Pose={origin.World(area.Pose.Origin),std::remainder(origin.Heading(area.Pose.Yaw),360.)};
            if(i==1)neighbor=area.Pose;
            for(const auto& item:area.Objects)
            {
                if(item.Type!=Places::Kind::Bell)continue;
                Ids[i]=Places::Join(area.Id,item.Id);
                Sockets[i]=BellTarget(area.Pose,item);
                if(!World.AddBell(Ids[i],Sockets[i]))return false;
                Posts[i]=World.AddScreen(Post(i),PostHalf);
                if(!Posts[i])return false;
            }
        }
        if(Ids[0].empty() || Ids[1].empty())return false;
        Floors={{
            {origin,{0,-330,690,180},0,0,0,1,0,0},
            {neighbor,{-330,0,180,690},0,0,0,2,0,0},
            {neighbor,{180,0,660,690},36,-.2,0,3,0,1,-46.},
            {neighbor,{180,430,240,530},10,0,0,4,2,2},
            {neighbor,{240,430,660,530},16,0,0,5,1,3}
        }};
        for(const auto& floor:Floors)if(!World.AddPatch(floor))return false;
        return true;
    }

    bool Remove(int i)
    {
        if(i<0 || i>=2 || !Posts[i])return false;
        World.RemoveScreen(Posts[i]);
        Posts[i]=0;
        return World.RemoveBell(Ids[i]);
    }
};
}
