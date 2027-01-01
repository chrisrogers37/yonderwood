#include "../Game/Yonderwood/Source/Yonderwood/BendDetail.h"
#include "../Game/Yonderwood/Source/Yonderwood/SettlementTrial.h"
#include <cassert>
#include <iostream>
#include <vector>

namespace
{
using namespace Farm;
using Places::Vec;

struct Paint
{
    int Solids=0,Boxes=0,Rods=0;
    std::vector<Vec> Fruit;
    void Block(Vec,Vec){++Solids;}
    void Box(Vec,Vec,unsigned,double=0,double=0,double=0){++Boxes;}
    void Egg(Vec at,Vec,unsigned){Fruit.push_back(at);}
    void Rod(Vec,Vec,double,double,unsigned){++Rods;}
};

void Geometry()
{
    Paint full,shell;
    Settlement::PaintNeighbor(full);
    Settlement::PaintNeighbor(shell,false);
    assert(full.Solids==2 && full.Solids==shell.Solids);
    assert(full.Boxes==shell.Boxes && full.Rods==shell.Rods);
    assert(full.Fruit.size()==shell.Fruit.size()+25);
    for(int part=0;part<4;++part)
    {
        Settlement::PaintMarketDetail(shell,part);
        Paint host;
        Bend::Flowers(host,part);
        assert(host.Solids==0 && host.Rods==12 && host.Fruit.size()==12);
    }
    assert(shell.Fruit.size()==full.Fruit.size());
    for(std::size_t i=0;i<full.Fruit.size();++i)
    {
        const auto& a=full.Fruit[i];
        const auto& b=shell.Fruit[i];
        assert(a.X==b.X && a.Y==b.Y && a.Z==b.Z);
    }
}

void Road(Places::Frame pose,bool reverse)
{
    Settlement::Trial trial;
    assert(trial.Start(pose,1,reverse,61226,[](Vec){return true;}));
    const auto& street=trial.Street;
    const auto& home=*street.Registry.FindPlace(Portable::HomeId);
    const auto& remote=*street.Registry.FindPlace(Portable::NeighborId);
    Bend::Detail detail;
    assert(!detail.Bind(home,home) && detail.Bind(home,remote));
    assert(!detail.Bind(remote,home));
    int counts[2]{};
    double now=0;
    auto clock=[&](){return now;};
    auto render=[&](int owner,int part,bool add) {
        now+=.0002;
        if(add)assert(counts[owner]++==part);
        else assert(--counts[owner]==part);
        return true;
    };
    auto point=[&](double x){return pose.World({x,0,0});};
    double x=500;
    auto step=[&](bool paused=false) {
        assert(detail.Tick(point(x),paused,clock,render));
        for(int i=0;i<2;++i)assert(counts[i]==detail.Parts.Count(i));
    };
    const auto fail=[](int,int,bool){return false;};
    assert(!detail.Tick(point(x),false,clock,fail) && detail.Parts.Count(0)==0);
    step();
    assert(counts[0]==2 && counts[1]==0);
    step(true);
    assert(counts[0]==2);
    step();
    const auto token=detail.Parts.Ticket(0,0);
    assert(detail.Parts.Live(token));
    // Sample real accepted road segments. Retiring detail never removes the
    // sign screen or the support patch under the visiting player.
    auto walk=[&](double end) {
        while(x!=end)
        {
            const double next=std::abs(end-x)>6?x+std::copysign(6.,end-x):end;
            const auto a=point(x),b=point(next);
            assert(trial.Allows(a,b) && street.Queries.Clear({a.X,a.Y},{b.X,b.Y},26.));
            assert(street.Queries.Ground(b.X,b.Y) && trial.Move(a,b));
            x=next;
            step();
            if(counts[0]==3 && !detail.Plan.Wanted(0))
            {
                step(true);
                assert(counts[0]==3);
            }
        }
    };
    assert(!trial.UsePail(true));
    assert(trial.UsePail(false) && trial.State().Bucket.Rest.empty());
    walk(-60);
    walk(60);
    walk(-500);
    assert(!detail.Parts.Live(token) && counts[0]==0 && counts[1]==4);
    assert(trial.UsePail(false) && trial.State().Bucket.Rest=="fixture.neighbor.yard.well");
    assert(trial.AdvanceTo(111600) && trial.Save(false));
    assert(trial.UsePail(false) && trial.AdvanceTo(198000));
    assert(trial.Restore(false) && trial.AdvanceTo(111600));
    const auto sign=pose.World({195,163,0});
    for(int i=0;i<20;++i)
    {
        walk(500);
        assert(counts[0]==4 && counts[1]==0 && !detail.Parts.Live(token));
        assert(!trial.UsePail(false)); // Cannot lift it from a different place.
        walk(-500);
        assert(counts[0]==0 && counts[1]==4 && street.Queries.Blocked(sign.X,sign.Y,26));
        const auto& world=trial.State();
        assert(world.Bucket.Full && world.Bucket.Id=="fixture.home.pail.0");
        assert(world.Bucket.Rest=="fixture.neighbor.yard.well");
        for(const auto& entry:world.Areas)assert(entry.second.Dawns==1);
    }
    assert(trial.Crossings()==43 && detail.Plan.Operations==332);
    assert(!detail.Gaps && !detail.Stale && !detail.Duplicates);
}
}

int main()
{
    Geometry();
    for(bool reverse:{false,true})
    {
        Road({{-14900,-650,-560},0},reverse);
        Road({{210,360,72},-127},reverse);
    }
    std::cout<<"Four projected roads. 80 round trips, one transported pail, one dawn per area.\n";
}
