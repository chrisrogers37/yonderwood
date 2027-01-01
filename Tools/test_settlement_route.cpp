#include "../Game/Yonderwood/Source/Yonderwood/SettlementRoute.h"
#include <cassert>
#include <limits>

using namespace Farm;
using namespace Farm::Places;
using namespace Farm::Settlement;

namespace
{
// Fixed answers for the two endpoints. Production registration belongs to Places.
struct Pair
{
    Place home{"fixture.home", {}, {{"road", {{520,0,0},{200,0,0},{0,0,0}}}},
               {{"yard.bell",Kind::Bell,{320,-90,118},90}}};
    Place next{"fixture.neighbor", {{},90}, {{"road", {{0,0,0},{0,520,0}}}},
               {{"yard.bell",Kind::Bell,{-90,320,118},0}}};
    Crossing link{"fixture.crossing.road",{home.Id,"road",true},{next.Id,"road",false}};
    Endpoint back=link.A;
    bool oneWay=false;

    const Endpoint* Across(const Endpoint& e) const
    {
        if (e.PlaceId==home.Id) return &link.B;
        return oneWay ? nullptr : &back;
    }
    const Place* FindPlace(const std::string& id) const
    {
        return id==home.Id ? &home : id==next.Id ? &next : nullptr;
    }
    const Instance* FindObject(const std::string& id) const
    {
        if (id==Join(home.Id,"yard.bell")) return &home.Objects.front();
        if (id==Join(next.Id,"yard.bell")) return &next.Objects.front();
        return nullptr;
    }
};

void walk(Frame pose)
{
    Pair pair;
    pair.home.Pose=pose;
    pair.next.Pose={pose.Origin,pose.Heading(90)};
    bool left=false, right=false;
    auto floor=[&](Vec w) {
        Vec p=pose.Local(w);
        if (std::abs(p.Y+30)<1e-6)
        {
            left |= std::abs(p.X+320)<1e-6;
            right |= std::abs(p.X-320)<1e-6;
        }
        return std::abs(p.Z)<1e-6 && std::abs(p.Y)<=30.000001;
    };
    assert(Passable(pair,pair.link,floor) && left && right);
    assert(Passable(pair,Crossing{pair.link.Id,pair.link.B,pair.link.A},floor));
    // Count actual place changes with the caller retaining the last side on
    // exact contact. Restoring on the seam also restores that ownership.
    bool home=true;
    int changes=0;
    Vec last=pose.World({10,0,0});
    auto advance=[&](double x) {
        Vec now=pose.World({x,0,0});
        if (Crosses(last,now,pose.Origin,pose.World({home ? -520. : 520.,0,0})))
        {
            home=!home;
            ++changes;
        }
        last=now;
    };
    for (double x : {0.,0.,10.,0.}) advance(x);
    assert(home && changes==0);
    const Vec saved=last;
    for (double x : {-10.,-20.,0.,-10.,0.,10.}) advance(x);
    assert(home && changes==2);
    last=saved;
    advance(-10);
    assert(!home && changes==3);
    for (double side : {-1.,1.})
    {
        for (Vec obstacle : {Vec{0,0,0},Vec{520*side,0,0},Vec{111*side,0,0},
                             Vec{320*side,-15,0},Vec{320*side,-30,0}})
            assert(!Passable(pair,pair.link,[&](Vec w) {
                Vec p=pose.Local(w);
                return std::hypot(p.X-obstacle.X,p.Y-obstacle.Y)>3.51;
            }));

        Vec seam=pose.Origin, target=pose.World({side*520,0,0});
        auto crosses=[&](Vec a,Vec b) {
            return Crosses(pose.World(a),pose.World(b),seam,target);
        };
        assert(crosses({-10*side,-30,0},{10*side,-30,0}));
        assert(!crosses({10*side,0,0},{-10*side,0,0}));
        assert(!crosses({-10*side,0,0},{}));
        assert(!crosses({},{0,5,0}));
        assert(crosses({},{5*side,0,0}));
        assert(!crosses({5*side,0,0},{10*side,0,0}));
        assert(crosses({-15*side,110,0},{15*side,110,0}));
        assert(!crosses({-15*side,110.01,0},{15*side,110.01,0}));
        assert(!crosses({-16*side,0,0},{16*side,0,0}));
        assert(!crosses({-10*side,0,0},{10*side,0,25}));
        assert(!crosses({-10*side,115,0},{10*side,109,0}));
        assert(crosses({-10*side,115,0},{10*side,103,0}));
        assert(!Crosses(seam,seam,seam,seam));
    }
}
}

int main()
{
    walk({{-14900,-650,-560},0});
    walk({{1340,237,12},90});
    walk({{-27,75,118},33});

    auto fails=[](auto damage) {
        Pair pair;
        damage(pair);
        assert(!Passable(pair,pair.link,[](Vec){return true;}));
    };
    fails([](Pair& p){ p.oneWay=true; });
    fails([](Pair& p){ p.back.AtEnd=false; });
    fails([](Pair& p){ p.back.RouteId="detour"; });
    fails([](Pair& p){ p.next.Pose.Origin.Z=2; });
    fails([](Pair& p){ p.next.Pose.Origin.X=5; });
    fails([](Pair& p){ p.next.Pose.Yaw=-90; });
    fails([](Pair& p){ p.home.Routes.clear(); });
    fails([](Pair& p){ p.next.Routes.front().Points.resize(1); });
    fails([](Pair& p){ p.home.Routes.front().Points[1]={520,0,0}; });
    fails([](Pair& p){ p.home.Objects.front().Yaw=-90; });
    fails([](Pair& p){ p.next.Objects.front().Type=Kind::Pail; });
    fails([](Pair& p){ p.next.Objects.front().At.Z=90; });
    fails([](Pair& p){ p.home.Objects.front().At.Y=-200; });
    fails([](Pair& p){ p.next.Objects.front().At.Y=900; });
    fails([](Pair& p){ p.home.Routes.front().Points[0].X=std::numeric_limits<double>::infinity(); });
    assert(!Crosses({},{1,0,0},{},{0,0,1}));
    assert(!Crosses({},{1,0,0},{},{std::numeric_limits<double>::quiet_NaN(),0,0}));
}
