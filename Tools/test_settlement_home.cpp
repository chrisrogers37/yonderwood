#include "../Game/Yonderwood/Source/Yonderwood/SettlementHome.h"
#include <cassert>
#include <cmath>

namespace
{
using namespace Farm::Places;

void Check(Vec a, Vec b)
{
    assert(std::abs(a.X-b.X)<1e-8 && std::abs(a.Y-b.Y)<1e-8 && std::abs(a.Z-b.Z)<1e-8);
}

void CheckHome(Frame pose, Vec start, Vec bell, Vec rest, double heading)
{
    const auto home = Farm::Settlement::Home(pose);
    assert(home.Id=="fixture.home" && home.Routes.size()==1);
    const auto& road = home.Routes.front();
    assert(road.Id=="road" && road.Points.size()==2);
    Check(home.Pose.World(road.Points.front()), start);
    Check(home.Pose.World(road.Points.back()), pose.Origin);

    assert(home.Objects.size()==3);
    auto object = [&](const char* id, Kind kind, Vec at)
    {
        for (const auto& item : home.Objects)
            if (item.Id==id)
            {
                assert(item.Type==kind);
                Check(home.Pose.World(item.At), at);
                return item.Yaw;
            }
        assert(false);
        return 0.;
    };
    const double yaw = object("yard.bell", Kind::Bell, bell);
    assert(std::remainder(home.Pose.Heading(yaw)-heading,360.)==0);
    assert(object("pail.0", Kind::Pail, rest)==0);
    assert(object("yard.well", Kind::GardenWell, rest)==0);
}

struct Recorder
{
    int blocks=0;
    bool grounded=false, sign=false, flowers=false;

    // Conservative bounds for the village-side path, bell sightline and pail rest.
    static void Bounds(Vec c, Vec r)
    {
        assert(r.X>0 && r.Y>0 && r.Z>0);
        assert(c.X-r.X>=40 && c.X+r.X<=500);
        assert(c.Y-r.Y>=130 && c.Y+r.Y<=250);
        assert(c.X+r.X<=420-55);
    }
    void Box(Vec c, Vec size, unsigned)
    {
        Bounds(c,{size.X/2,size.Y/2,size.Z/2});
        grounded |= c.Z-size.Z/2<=0 && c.Z+size.Z/2>0;
        sign |= c.Z>100 && size.X>45;
    }
    void Rod(Vec a, Vec b, double ra, double rb, unsigned)
    {
        Bounds(a,{ra,ra,ra});
        Bounds(b,{rb,rb,rb});
    }
    void Egg(Vec c, Vec radii, unsigned)
    {
        Bounds(c,radii);
        flowers |= c.Z>10 && c.Z<40;
    }
    void Block(Vec c, Vec size)
    {
        Bounds(c,{size.X/2,size.Y/2,size.Z/2});
        assert(c.Z-size.Z/2<=0 && c.Z+size.Z/2>=120);
        ++blocks;
    }
};
}

int main()
{
    CheckHome({}, {520,0,0}, {320,-90,118}, {420,145,0}, 90);
    CheckHome({{310,900,75},90}, {310,1420,75}, {400,1220,193}, {165,1320,75}, 180);
    Recorder p;
    Farm::Settlement::PaintHome(p);
    assert(p.blocks==1 && p.grounded && p.sign && p.flowers);
}
