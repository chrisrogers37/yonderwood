#include "../Game/Yonderwood/Source/Yonderwood/NearbyTrial.h"
#include "../Game/Yonderwood/Source/Yonderwood/PlaceRegistry.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

using namespace Farm::Nearby;
using namespace Farm::Places;

static Sight Looking(Frame pose, bool click=false)
{
    const Vec eye=pose.World({-100,0,30});
    const double length=std::hypot(100.,30.);
    const Vec ray{(pose.Origin.X-eye.X)/length,(pose.Origin.Y-eye.Y)/length,-30/length};
    return {eye,ray,click?ray:Vec{},click};
}

static void Targets()
{
    Queries world;
    Farm::FarmObjects hand;
    const std::string a="fixture.home.yard.bell", b="fixture.neighbor.yard.bell";
    Target near{{{-256,0,90},0}},far{{{-206,0,75},0}};
    const Sight view=Looking(near.Pose);
    assert(world.AddBell(b,far) && world.AddBell(a,near));
    assert(!world.AddBell(a,far));
    const auto hit=world.Pick(view);
    assert(hit.Id==a && !world.Pick(view,hit.Score));
    assert(world.Ring(hit,hand) && world.Pick(view).Id==a);
    assert(!world.Ready(hit,hand));
    hand.Advance(.95);
    assert(world.Advance(.95)==a);
    // A nearer unavailable action must still shield the action behind it.
    assert(!world.Ready(hit,hand) && world.Pick(view).Id==a);
    assert(world.RemoveBell(a) && world.Pick(view).Id==b);
    assert(!world.RemoveBell(a) && world.AddBell(a,near));
    assert(!world.Ring(hit,hand)); // Same qualified ID, different registration.
    auto screen=world.AddScreen({{-310,0,100},30},{2,18,40});
    assert(screen && !world.Pick(view) && world.RemoveScreen(screen));
    auto low=world.AddScreen({{-310,0,20},30},{2,18,20});
    assert(low && world.Pick(view).Id==a);
    auto pointer=Looking(near.Pose,true);
    pointer.Pointer={0,0,1};
    assert(!world.Pick(pointer));
    assert(world.Ring(world.Pick(view),hand));
    assert(world.Advance(.32).empty() && world.RemoveBell(a));
    assert(world.Advance(.25).empty());
}

static void Walk(Frame origin)
{
    Trial trial;
    assert(trial.Start(origin));
    auto& world=trial.World;
    const auto at=[&](double x, double y){
        auto p=origin.World({x,y,0});
        return world.Ground(p.X,p.Y);
    };
    auto close=[](double a,double b){assert(std::abs(a-b)<1.e-7);};
    // Independent profile through the crossing, with a short stone step and a dry deck.
    for(int x=-600;x<=600;++x)
    {
        auto s=at(x,0);
        assert(s);
        close(s->Floor.Z,origin.Origin.Z);
        close(s->Depth,0.);
    }
    for(int y=0;y<=660;++y)
    {
        auto bank=at(-320,y);
        assert(bank);
        const double z=-.2*std::max(0,y-180);
        close(bank->Floor.Z,origin.Origin.Z+z);
        close(bank->Depth,std::max(0.,-46.-z));
        auto path=at(-480,y);
        assert(path);
        if(y>=180 && y<240){close(path->Floor.Z,origin.Origin.Z+10); assert(path->Floor.Material==2);}
        if(y>=240){close(path->Floor.Z,origin.Origin.Z+16); assert(path->Floor.Material==1);close(path->Depth,0.);}
    }
    std::size_t count=0, initial=0;
    const auto home=Looking(trial.Sockets[0].Pose);
    const auto away=Looking(trial.Sockets[1].Pose,true);
    auto hit=world.Pick(home,.65,&initial);
    assert(hit.Id=="fixture.home.yard.bell" && initial>0);
    Farm::FarmObjects hand;
    assert(world.Ring(hit,hand)); hand.Advance(1.45);
    assert(world.Advance(1.45)==hit.Id);
    const auto next=world.Pick(away);
    assert(next.Id=="fixture.neighbor.yard.bell" && world.Ring(next,hand));
    hand.Advance(.45);
    assert(world.Advance(.45)==next.Id && !world.Ready(hit,hand));
    for(int i=1;i<=1000;++i)
        assert(world.AddBell("fixture.distant"+std::to_string(i)+".yard.bell",{{{5000.+450*i,24500,0},90}}));
    assert(world.Pick(home,.65,&count).Id==hit.Id && count==initial);
    assert(world.RemoveBell(next.Id) && !world.Pick(away));
    assert(world.Pick(home).Id==hit.Id);
}

int main()
{
    Targets();
    Index tooLong;
    assert(tooLong.Insert({34990,34990,35010,35010}));
    assert(!ClearPath(tooLong,{0,0},{70000,70000},26));
    Queries rotated;
    assert(rotated.AddScreen({{35000,35000,0},45},{10,10,10}));
    assert(!rotated.Clear({0,0},{70000,70000},26));
    Index index;
    std::mt19937 rng(697);
    std::uniform_real_distribution<double> random(-1500,1500);
    std::vector<Box> walls;
    for(int i=0;i<160;++i)
    {
        const double x=random(rng), y=random(rng);
        walls.push_back({x,y,x+24,y+90});
        assert(index.Insert(walls.back()));
    }
    for(double r:{18.,26.})
    {
        for(int i=0;i<5000;++i)
        {
            Farm::Footing::XY a{random(rng),random(rng)}, b{a.X+random(rng)/320.,a.Y+random(rng)/320.};
            bool clear=true;
            for(auto box:walls)
                if(!Farm::FootingPath::ClearsBox(a,b,{box.MinX,box.MinY},{box.MaxX,box.MaxY},r))
                    clear=false;
            assert(ClearPath(index,a,b,r)==clear);
        }
    }
    for(bool reverse:{false,true})
    {
        const auto region=Example(true,true,reverse);
        Registry registry;
        assert(registry.Load(region));
        Queries world;
        for(const auto& source:region.Places)
        {
            const auto* place=registry.FindPlace(source.Id);
            const auto key=Join(source.Id,"yard.bell");
            const auto* bell=registry.FindObject(key);
            assert(place && bell && bell->Type==Kind::Bell);
            assert(world.AddBell(key,BellTarget(place->Pose,*bell)));
        }
        // Derive sight lines from the authored road, independently of BellTarget.
        const auto road=[&](double x,bool front,bool click){
            const double y=front?0.:-180.;
            const double d=std::hypot(90.,40.);
            const Vec ray{0.,(front?-90.:90.)/d,-40./d};
            return world.Pick({{x,y,158},ray,ray,click});
        };
        const auto a=road(320,true,false), b=road(-320,true,true);
        assert(a.Id=="fixture.home.yard.bell" && b.Id=="fixture.neighbor.yard.bell");
        assert(!road(320,false,true) && !road(-320,false,false));
        Farm::FarmObjects hand;
        auto tick=[&](double dt){hand.Advance(dt);return world.Advance(dt);};
        assert(world.Ring(a,hand) && !world.Ring(b,hand));
        assert(tick(.9)==a.Id && world.Ring(b,hand));
        assert(tick(1.899)==b.Id && !world.Ring(a,hand));
        assert(tick(.0011).empty() && world.Ready(a,hand) && !world.Ready(b,hand));
        assert(world.Ring(a,hand) && hand.BellAge==10.);
    }
    Walk({{-256,-1024,32},0});
    Walk({{3200,4100,-560},90});
    Walk({{-3200,4100,525},-37});
    std::puts("Nearby queries passed at three origins and headings.");
}
