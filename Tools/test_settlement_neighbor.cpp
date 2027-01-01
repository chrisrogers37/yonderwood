#include "../Game/Yonderwood/Source/Yonderwood/SettlementNeighbor.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
using Farm::Places::Vec;

void Same(Vec a, Vec b)
{
    assert(std::abs(a.X-b.X)<1e-6 && std::abs(a.Y-b.Y)<1e-6 && std::abs(a.Z-b.Z)<1e-6);
}

struct Bounds
{
    double left, right, start, end;
};

struct Recorder
{
    std::vector<Bounds> solids;
    int boundsChecked=0;
    double peak=0;

    Bounds Record(Vec c, Vec half)
    {
        assert(half.X>0 && half.Y>0 && half.Z>0);
        Bounds b{c.X-half.X,c.X+half.X,c.Y-half.Y,c.Y+half.Y};
        assert(b.left>=-650 && b.right<=-150 && b.start>=25 && b.end<=515);
        peak=std::max(peak,c.Z+half.Z);
        ++boundsChecked;
        return b;
    }
    void Block(Vec c, Vec size)
    {
        solids.push_back(Record(c,{size.X/2,size.Y/2,size.Z/2}));
    }
    void Egg(Vec c, Vec radii, unsigned) { Record(c,radii); }
    void Rod(Vec a, Vec b, double ra, double rb, unsigned)
    {
        Record(a,{ra,ra,ra});
        Record(b,{rb,rb,rb});
    }
    void Box(Vec c, Vec size, unsigned, double yaw=0, double pitch=0, double roll=0)
    {
        assert(yaw==0 && (pitch==0 || roll==0));
        double angle=std::abs(pitch+roll)*std::acos(-1.)/180;
        double cs=std::cos(angle), sn=std::sin(angle);
        Vec half{size.X/2,size.Y/2,size.Z/2};
        if(pitch!=0)
            half={(size.X*cs+size.Z*sn)/2,half.Y,(size.Z*cs+size.X*sn)/2};
        if(roll!=0)
            half={half.X,(size.Y*cs+size.Z*sn)/2,(size.Z*cs+size.Y*sn)/2};
        Record(c,half);
    }
};

void CheckPose(Farm::Places::Frame pose, Vec end, Vec contact)
{
    const auto place=Farm::Settlement::Neighbor(pose);
    assert(place.Id=="fixture.neighbor" && place.Routes.size()==1 && place.Objects.size()==2);
    const auto& road=place.Routes.front();
    assert(road.Id=="road" && road.Points.size()==2);
    Same(place.Pose.World(road.Points.front()),pose.Origin);
    Same(place.Pose.World(road.Points.back()),end);
    const auto& well=place.Objects.back();
    assert(well.Id=="yard.well" && well.Type==Farm::Places::Kind::DecorativeWell);
    Same(well.At,{150,210,0});
    const auto& bell=place.Objects.front();
    assert(Farm::Places::Join(place.Id,bell.Id)=="fixture.neighbor.yard.bell");
    assert(bell.Id=="yard.bell" && bell.Type==Farm::Places::Kind::Bell);
    Same(bell.At,{-90,320,118});
    Same(place.Pose.World(bell.At),contact);
    assert(place.Pose.Heading(bell.Yaw)==pose.Yaw);
}
}

int main()
{
    CheckPose({{-14900,-650,-560},90},{-15420,-650,-560},{-15220,-740,-442});
    CheckPose({{180,400,55},-90},{700,400,55},{500,490,173});
    Recorder recorder;
    Farm::Settlement::PaintNeighbor(recorder);
    assert(recorder.solids.size()==2 && recorder.peak>360);
    for(const auto& b : recorder.solids)
    {
        // A 26 cm radius walker must fit all the way to the hand contact.
        assert(b.right+26 < -90);
    }
    assert(recorder.solids[0].end<recorder.solids[1].start);
    std::cout<<"Neighbor route and poses passed, "<<recorder.boundsChecked<<" geometry bounds checked\n";
}
