#pragma once
#include "SettlementScale.h"
#include "NearbyQueries.h"
#include "PlaceRegistry.h"

namespace Farm::Settlement
{
// Collect the exact same solid footprints for the walking and sight queries.
// Art calls carry full dimensions. Only the index accepts half extents.
struct Footprints
{
    Nearby::Queries& Index;
    Places::Frame Pose;
    bool Ok=true;
    void Box(Places::Vec,Places::Vec,unsigned,double=0,double=0,double=0) {}
    void Rod(Places::Vec,Places::Vec,double,double,unsigned) {}
    void Egg(Places::Vec,Places::Vec,unsigned) {}
    void Block(Places::Vec center, Places::Vec size)
    {
        Ok &= Index.AddScreen({Pose.World(center),Pose.Yaw},{size.X/2,size.Y/2,size.Z/2})!=0;
    }
};

struct Bell
{
    std::string Id, Area;
    Nearby::Target Target;
    Places::Frame Post() const
    {
        const auto& pose=Target.Pose;
        return {pose.World({54,30,-4}),pose.Yaw};
    }
    static constexpr Places::Vec PostSize{16,16,228};
};

struct Scene
{
    Places::Region Visible;
    Places::Registry Registry;
    Nearby::Queries Queries;
    std::vector<Bell> Bells;
    int Definitions=0, Objects=0, Instances=0;

    // Paint only the independently authored foreground. Remote entries are
    // real registered roads and query targets, with no meshes or hand state.
    bool Build(Places::Frame origin, int count, bool reverse, unsigned seed)
    {
        if (Definitions || !origin.Valid() || (count==0 && reverse)) return false;
        Visible={"fixture",{Home(origin)},{}};
        if (count)
        {
            Visible.Places.push_back(Neighbor({origin.Origin,std::remainder(origin.Heading(90),360.)}));
            Visible.Crossings.push_back({"fixture.crossing.road",{"fixture.home","road",true},
                                         {"fixture.neighbor","road",false}});
            if (reverse) std::swap(Visible.Places[0],Visible.Places[1]);
        }
        auto region=Visible;
        if (count && !Populate(region,count,seed)) return false;
        if (!Registry.Load(region)) return false;
        Definitions=static_cast<int>(region.Places.size());
        for (const auto& data : region.Places)
        {
            const auto& place=*Registry.FindPlace(data.Id);
            const auto& pose=place.Pose;
            const bool home=place.Id=="fixture.home";
            const bool active=home || place.Id=="fixture.neighbor";
            const auto area=home ? Nearby::Box{0,-110,520,110} : Nearby::Box{-110,0,110,520};
            if (!Queries.AddPatch({pose,area,0,0,0,home?1:2,0,0})) return false;
            Footprints solids{Queries,pose};
            if (active)
            {
                if (home) PaintHome(solids);
                else PaintNeighbor(solids);
            }
            for (const auto& item : place.Objects)
            {
                ++Objects;
                if (active) ++Instances;
                if (item.Type==Places::Kind::Bell)
                {
                    const Bell bell{Places::Join(place.Id,item.Id), place.Id, Nearby::BellTarget(pose,item)};
                    if (!Queries.AddBell(bell.Id,bell.Target)) return false;
                    if (active)
                    {
                        Bells.push_back(bell);
                        Footprints post{Queries,bell.Post()};
                        post.Block({},Bell::PostSize);
                        if (!post.Ok) return false;
                    }
                }
                else if (item.Type==Places::Kind::GardenWell || item.Type==Places::Kind::DecorativeWell)
                {
                    auto center=item.At;
                    center.Z+=35;
                    solids.Block(center,{90,90,70});
                }
            }
            if (!solids.Ok) return false;
        }
        return Definitions==count+1 && Objects==(count?count+4:3) && Instances==(count?5:3);
    }
};
}
