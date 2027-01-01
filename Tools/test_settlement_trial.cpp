#include "../Game/Yonderwood/Source/Yonderwood/SettlementTrial.h"
#include "../Game/Yonderwood/Source/Yonderwood/SettlementTiming.h"
#include "../Game/Yonderwood/Source/Yonderwood/Footing.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace Farm;
using Places::Frame;
using Places::Vec;
using Settlement::Trial;

Nearby::Hit AimAt(const Trial& trial,const Places::Place& place,bool wrong=false)
{
    const auto& bell=place.Objects.front();
    const auto spot=place.Pose.World(bell.At);
    const auto eye=place.Pose.ObjectPoint(bell.At,bell.Yaw,{wrong?-60.:60.,0,53});
    const double length=std::hypot(60.,53.);
    const Vec dir{(spot.X-eye.X)/length,(spot.Y-eye.Y)/length,-53./length};
    std::size_t candidates=0;
    const auto hit=trial.Street.Queries.Pick({eye,dir,{},false},.65,&candidates);
    assert(candidates==1);
    if (wrong) assert(!hit);
    else assert(hit.Id==Places::Join(place.Id,"yard.bell"));
    return hit;
}

void HandAndSight(Frame origin,bool reverse)
{
    Trial trial;
    assert(trial.Start(origin,100,reverse,61226,[](Vec){return true;}));
    auto& q=trial.Street.Queries;
    const auto& registry=trial.Street.Registry;
    const auto* home=registry.FindPlace(Portable::HomeId);
    const auto* neighbor=registry.FindPlace(Portable::NeighborId);
    const auto a=AimAt(trial,*home), b=AimAt(trial,*neighbor);
    AimAt(trial,*home,true);
    AimAt(trial,*neighbor,true);
    assert(!registry.FindObject("fixture.neighbor.pail.0"));
    assert(registry.FindObject("fixture.home.yard.well")->Type==Places::Kind::GardenWell);
    assert(registry.FindObject("fixture.neighbor.yard.well")->Type==Places::Kind::DecorativeWell);
    // Geometric edge of the 68 cm sign footprint plus the walking radius.
    auto blocked=[&](double x){
        auto point=origin.World({x,163,0});
        return q.Blocked(point.X,point.Y,26);
    };
    assert(blocked(239) && !blocked(241));
    FarmObjects hand;
    auto step=[&](double dt){hand.Advance(dt);return q.Advance(dt);};
    assert(q.Ring(a,hand) && !q.Ring(b,hand));
    assert(step(.39)==a.Id && !q.Ready(b,hand));
    assert(step(.51).empty() && q.Ring(b,hand));
    assert(step(.9)==b.Id && !q.Ready(a,hand));
    assert(step(.99).empty() && !q.Ready(a,hand));
    assert(step(.02).empty() && q.Ready(a,hand) && !q.Ready(b,hand));
}

// A 50 ms sprint covers 31.5 cm. The movement loop delivers the accepted
// 7 cm (or shorter) footing segments, then advances the hand once per frame.
void Sprint(Frame road,bool reverse,double dt)
{
    Trial trial;
    assert(trial.Start(road,1,reverse,61226,[](Vec){return true;}));
    const auto at=[&](double x){return road.World({x,0,0});};
    const auto ground=[&](Footing::XY){return Footing::Support{at(0).Z,0,0};};
    const double stride=630*dt;
    double x=15;
    auto feet=Footing::Spawn({at(x).X,at(x).Y},ground({}));
    FarmObjects hand;
    const auto frame=[&](double target) {
        const double start=x;
        const int steps=static_cast<int>(std::ceil(std::abs(target-start)/7.));
        const double elapsed=std::abs(target-start)/630.;
        const double before=feet.Time;
        for (int i=1;i<=steps;++i)
        {
            const double next=start+(target-start)*i/steps;
            const auto from=at(x),to=at(next);
            const auto result=Footing::TryMove(feet,{to.X,to.Y},elapsed/steps,630,false,false,ground);
            assert(result.Accepted && trial.Move(from,to));
            x=next;
        }
        assert(std::abs(feet.Time-before-elapsed)<1e-8);
        hand.Advance(elapsed);
        assert(trial.Tick(elapsed));
    };
    const auto go=[&](double dest){
        while(std::abs(x-dest)>stride)frame(x+std::copysign(stride,dest-x));
        frame(dest);
    };
    for(int sign:{1,-1})
    {
        const auto source=sign>0?Portable::HomeId:Portable::NeighborId;
        const auto dest=sign>0?Portable::NeighborId:Portable::HomeId;
        const int before=sign>0?0:1;
        frame(0);
        frame(15*sign);
        assert(trial.Crossings()==before && trial.State().Visitor.Place==source);
        const double end=sign*(15-stride);
        // Dropped, aggregated or rejected attempts must not masquerade as a valid traversal.
        assert(!Footing::TryMove(feet,{at(end).X,at(end).Y},dt,630,false,false,ground).Accepted);
        assert(!trial.Move(at(x),at(end)) && trial.Crossings()==before);
        frame(end);
        assert(trial.Crossings()==before+1 && trial.State().Visitor.Place==dest);
        go(-320*sign);
        const auto& registry=trial.Street.Registry;
        assert(!trial.Use(AimAt(trial,*registry.FindPlace(source)),hand));
        const auto hit=AimAt(trial,*registry.FindPlace(dest));
        assert(trial.Use(hit,hand) && !trial.Save(false));
        std::string struck;
        hand.Advance(.4);
        assert(trial.Tick(.4,&struck) && struck==hit.Id);
        hand.Advance(.5);
        assert(trial.Tick(.5) && trial.State().Areas.at(dest).Rings==1);
        assert(!trial.Save(false));
        hand.Advance(2.);
        assert(trial.Tick(2.) && trial.Save(false) && trial.Restore(false));
        assert(trial.State().Visitor.Place==dest && trial.State().Areas.at(dest).Rings==1);
        go(-15*sign);
    }
    assert(trial.Crossings()==2 && trial.State().Areas.at(Portable::NeighborId).Rings==1);
}


// Leave immediately after pressing. The strike owns its original bell at
// .39 s. The player's hand is still occupied as the seam passes at ~.51 s.
void SprintAfterPress(Frame origin,bool reverse,double dt)
{
    Trial trial;
    assert(trial.Start(origin,1,reverse,61226,[](Vec){return true;}));
    FarmObjects hand;
    const auto point=[&](double x){return origin.World({x,-30,0});};
    const auto ground=[&](Footing::XY){return Footing::Support{point(0).Z,0,0};};
    double x=320;
    auto feet=Footing::Spawn({point(x).X,point(x).Y},ground({}));
    for(int sign:{1,-1})
    {
        const auto source=sign>0?Portable::HomeId:Portable::NeighborId;
        const auto dest=sign>0?Portable::NeighborId:Portable::HomeId;
        const auto hit=AimAt(trial,*trial.Street.Registry.FindPlace(source));
        assert(trial.Use(hit,hand));
        // Simulate a too-early crossing attempt. It must be rejected
        // before footing changes even at an exact seam point.
        assert(!trial.Allows(point(0),point(-3*sign)));
        assert(trial.Allows(point(0),point(3*sign)));
        const double start=feet.Time;
        int strikes=0;
        while(std::abs(x+sign*320)>.001)
        {
            const double distance=std::min(630*dt,std::abs(x+sign*320));
            const int steps=static_cast<int>(std::ceil(distance/7.));
            for(int i=0;i<steps;++i)
            {
                const auto from=point(x);
                x-=sign*distance/steps;
                const auto to=point(x);
                assert(trial.Allows(from,to));
                assert(trial.Street.Queries.Clear({from.X,from.Y},{to.X,to.Y},26));
                assert(Footing::TryMove(feet,{to.X,to.Y},distance/(630*steps),630,false,false,ground).Accepted);
                assert(trial.Move(from,to));
                if(sign*x<0 && hand.Gesture<.85)
                {
                    assert(trial.State().Visitor.Place==dest && strikes==1);
                    assert(hand.Gesture<.9 && !trial.Save(false));
                }
            }
            std::string struck;
            hand.Advance(distance/630.);
            assert(trial.Tick(distance/630.,&struck));
            if(!struck.empty()){assert(struck==hit.Id);++strikes;}
        }
        assert(std::abs(feet.Time-start-640./630.)<1e-8 && strikes==1);
        assert(trial.State().Areas.at(source).Rings==1);
        assert(trial.State().Visitor.Place==dest && !trial.Save(false));
    }
    hand.Advance(2.);
    assert(trial.Tick(2.) && trial.Save(false) && trial.Restore(false));
    assert(trial.Crossings()==2 && trial.State().Areas.at(Portable::HomeId).Rings==1);
    const auto hit=AimAt(trial,*trial.Street.Registry.FindPlace(Portable::HomeId));
    assert(trial.Use(hit,hand));
    hand.Advance(.9);
    assert(trial.Tick(.9) && !trial.Restore(false) && !trial.Save(false));
    assert(trial.State().Areas.at(Portable::HomeId).Rings==2);
    hand.Advance(2.);
    assert(trial.Tick(2.) && trial.Restore(false) && trial.Street.Queries.Ready(hit,hand));
    assert(trial.State().Areas.at(Portable::HomeId).Rings==1);
}


// A route cannot be bypassed by walking just beyond its lateral edge, then
// stepping back onto the road with the wrong visitor and checkpoint owner.
void RoadEdges(Frame road,bool reverse,int side)
{
    Trial trial;
    assert(trial.Start(road,10,reverse,61226,[](Vec){return true;}));
    FarmObjects hand;
    auto p=[&](double x,double y){return road.World({x,y,0});};
    Vec foot=p(3,side*111);
    const auto walk=[&](Vec stop) {
        const auto delta=Settlement::Road::delta(foot,stop);
        const int steps=static_cast<int>(std::ceil(Settlement::Road::length(delta)/6));
        const auto start=foot;
        for(int i=1;i<=steps;++i)
        {
            const auto next=Settlement::Road::along(start,delta,double(i)/steps);
            assert(trial.Street.Queries.Clear({foot.X,foot.Y},{next.X,next.Y},26));
            assert(trial.Allows(foot,next) && trial.Move(foot,next));
            foot=next;
        }
    };
    for(int sign:{1,-1})
    {
        const int visits=sign>0?0:1;
        const auto dest=sign>0?Portable::NeighborId:Portable::HomeId;
        const auto outside=p(-3*sign,side*111);
        assert(!trial.Allows(foot,outside) && !trial.Move(foot,outside));
        walk(p(0,side*111));
        assert(!trial.Allows(foot,outside));
        walk(p(0,side*110));
        assert(trial.Crossings()==visits);
        walk(p(-3*sign,side*110));
        assert(trial.Crossings()==visits+1 && trial.State().Visitor.Place==dest);
        walk(p(-3*sign,-30));
        walk(p(-320*sign,-30));
        const auto hit=AimAt(trial,*trial.Street.Registry.FindPlace(dest));
        assert(trial.Use(hit,hand));
        hand.Advance(3.);
        assert(trial.Tick(3.) && trial.Save(false) && trial.Restore(false));
        assert(trial.State().Visitor.Place==dest && trial.State().Areas.at(dest).Rings==1);
        walk(p(-3*sign,-30));
        walk(outside);
    }
    assert(trial.Crossings()==2);
}


std::string Exercise(Frame origin,bool reverse,int count)
{
    Trial t;
    assert(t.Start(origin,count,reverse,61226,[](Vec){return true;}));
    assert(t.Street.Definitions==1+count && t.Street.Objects==4+count);
    assert(t.Street.Bells.size()==2 && t.Street.Instances==5);
    assert(t.State().Areas.size()==2 && !t.HasSave());
    assert(t.State().Bucket.Full && t.State().Bucket.Rest=="fixture.home.yard.well");
    FarmObjects hand;
    int x=500;
    const auto go=[&](int target){
        while (x!=target)
        {
            int next=x+std::clamp(target-x,-7,7);
            assert(t.Move(origin.World({double(x),0,0}),origin.World({double(next),0,0})));
            x=next;
        }
    };
    const auto ring=[&]{
        const auto id=t.State().Visitor.Place;
        const auto hit=AimAt(t,*t.Street.Registry.FindPlace(id));
        assert(t.Use(hit,hand) && !t.Use(hit,hand) && !t.Save(false));
        assert(t.Tick(.38) && t.Tick(0));
        hand.Advance(.38);
        const int before=t.State().Areas.at(id).Rings;
        assert(t.Tick(.02) && t.Tick(2.6));
        hand.Advance(2.62);
        assert(t.State().Areas.at(id).Rings==before+1);
    };
    go(320);
    ring();
    go(0); go(15);
    assert(t.Crossings()==0);
    go(-320);
    ring();
    go(60); go(-60); go(320);
    assert(t.Crossings()==4 && t.State().Visitor.Place=="fixture.home");
    assert(t.AdvanceTo(111599));
    for (const auto& area:t.State().Areas)
        assert(area.second.Dawns==0 && area.second.Last.empty());
    assert(t.AdvanceTo(111600) && !t.Save(true) && t.Save(false));
    const auto saved=Portable::Encode(t.State());
    ring();
    assert(t.AdvanceTo(198000) && !t.Restore(true) && t.Restore(false));
    assert(t.AdvanceTo(111600) && Portable::Encode(t.State())==saved);
    go(-320);
    assert(!t.Restore(false));
    go(500);
    assert(t.Crossings()==6 && t.AdvanceTo(198000));
    for (const auto& area:t.State().Areas)
    {
        assert(area.second.Rings==1 && area.second.Dawns==2);
        assert(area.second.Last==area.first+".yard.bell/dawn/198000");
        assert(area.second.Next==area.first+".yard.bell/dawn/284400");
    }
    assert(t.State().Bucket.Id=="fixture.home.pail.0" && t.State().Bucket.Full);
    return Portable::Encode(t.State());
}
}

void TimingCheck()
{
    Settlement::Timing t;
    t.Frame(1.);
    t.Boundary("out",2.,0,0,0,0,0,10);
    t.Press(2.001,7);
    t.Moved(2.002,7);
    t.Frame(2.060);
    t.Moved(2.061,9);
    t.Moved(2.062,12);
    t.Release({2,3,4},12,-180,-10,false);
    t.Frame(2.069);
    t.Boundary("return",2.069,555,13,10,5,2,12);
    t.Press(2.071,12);
    t.Release({},12,0,-10,false);
    t.Frame(2.08);
    t.Boundary("end",2.08,555,13,10,5,2,13);
    assert(t.Phases.size()==2 && !t.Running && !t.Ok);
    const auto& p=t.Phases.front();
    assert(p.Frames==2 && std::abs(p.ElapsedMs-69.)<1e-6);
    assert(p.Reached && p.Intervals.size()==2 && p.Stops[0].Distance==5);
    assert(p.Stops[0].Heading==-180 && p.Stops[0].Pitch==-10 && !p.Stops[0].Hud);
    assert(std::abs(p.Intervals[0]-60)<1e-6 && std::abs(p.Intervals[1]-9)<1e-6);
    assert(p.Latencies.size()==1 && std::abs(p.Latencies[0]-60)<1e-6);
    assert(p.Bytes==555 && p.Fixture==10 && !t.Phases.back().Reached);
    Settlement::Timing dropped;
    dropped.Boundary("out",2.,0,0,0,0,0,10);
    dropped.Press(2.,0);
    dropped.Moved(2.001,2);
    dropped.Release({},2,0,-10,false);
    dropped.Frame(2.08);
    dropped.Boundary("end",2.08,555,13,10,5,2,12);
    assert(!dropped.Ok && !dropped.Phases.back().Reached);
}

int main()
{
    TimingCheck();
    const Frame road{{-14900,-650,-560},0};
    const auto expected=Exercise(road,false,1);
    for (Frame origin:{road,Frame{{650,101,90},90},Frame{{200,500,40},-43}})
    for (bool reverse:{false,true})
    {
        HandAndSight(origin,reverse);
        for(int side:{-1,1})RoadEdges(origin,reverse,side);
        for(double dt:{.05,.08})
        {
            Sprint(origin,reverse,dt);
            SprintAfterPress(origin,reverse,dt);
        }
        for (int n:{1,10,100}) assert(Exercise(origin,reverse,n)==expected);
    }
    Trial host;
    assert(host.Start(road,0,false,61226,[](Vec){return true;}));
    assert(host.Street.Objects==3 && host.State().Areas.size()==1 && !host.Save(false));
    assert(!host.Street.Registry.FindCrossing(Portable::RoadId));
    Trial blocked;
    assert(!blocked.Start(road,1,false,61226,[&](Vec p){return road.Local(p).X> -170;}));
    std::cout<<"Both orders, three poses, three populations and host control passed\n";
}
