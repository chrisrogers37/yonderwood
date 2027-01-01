// Compare continuous play, an absent area, and the original garden rule.
#include "../Game/Yonderwood/Source/Yonderwood/DawnSchedule.h"
#include "../Game/Yonderwood/Source/Yonderwood/GardenDawn.h"
#include "../Game/Yonderwood/Source/Yonderwood/OutingClock.h"
#include "../Game/Yonderwood/Source/Yonderwood/PlaceDefinition.h"
#include "../Game/Yonderwood/Source/Yonderwood/ResidentWork.h"
#include "../Game/Yonderwood/Source/Yonderwood/SheepFollow.h"
#include <cassert>
#include <iostream>
#include <vector>

using namespace Farm;
using namespace Farm::Distant;

static void SamePlot(const Garden& a,const Garden& b)
{
    for(int i=0;i<Garden::Rows;++i)
        assert(a.Beds[i]==b.Beds[i] && a.WetCount(i)==b.WetCount(i));
    for(int i=0;i<3;++i)assert(a.Produce[i]==b.Produce[i]);
    assert(a.WaterLeft()==b.WaterLeft() && a.Pours==b.Pours);
    assert(a.LastHarvest==b.LastHarvest && a.FirstIngredient==b.FirstIngredient);
    assert(a.Recipe==b.Recipe && a.Bunches==b.Bunches && a.Shared==b.Shared);
    assert(a.Watered==b.Watered && a.Sown==b.Sown);
}

static void Compare(int mornings)
{
    constexpr double start=16.7;
    const int end=24*mornings+Garden::Morning;
    const Places::Place home{"fixture.home",{},{},{}};
    const Places::Place neighbor{"fixture.neighbor",{{1000,2000,40},90},{},{}};
    const auto target=neighbor.Pose.World({120,20,5});
    assert(target.X==980 && target.Y==2120 && target.Z==45);
    const auto garden=Places::Join(home.Id,"garden");
    const auto other=Places::Join(neighbor.Id,"garden");
    const auto bell=Places::Join(home.Id,"yard.bell");
    const auto secondBell=Places::Join(neighbor.Id,"yard.bell");

    Garden reference;
    assert(reference.Fill() && reference.Use(0)==Tending::Watered && reference.WetNext(1));
    Garden local=reference,away=reference,dry;
    DawnSchedule nearby(start),absent(start);
    for(const auto& id:{garden,bell,other,secondBell})assert(nearby.Add(id));
    for(const auto& id:{secondBell,other,bell,garden})assert(absent.Add(id));

    std::vector<std::string> keys;
    double before=start,work=0;
    for(int hour=17;hour<=end;++hour){
        reference.Advance(before,hour);
        work+=WorkSeconds(before,hour);
        assert(nearby.AdvanceTo(hour,[&](DawnEvent e){
            keys.push_back(EventKey(e));
            if(e.Instance==garden)ApplyGardenDawn(local,e.DueSecond);
        }));
        SamePlot(reference,local);
        before=hour;
    }
    size_t received=0;
    auto deliver=[&](DawnEvent e){
        assert(received<keys.size() && keys[received]==EventKey(e));
        ++received;
        if(e.Instance==garden)ApplyGardenDawn(away,e.DueSecond);
        if(e.Instance==other)ApplyGardenDawn(dry,e.DueSecond);
    };
    assert(absent.AdvanceTo(end,deliver));
    assert(received==keys.size() && received==4u*mornings);
    assert(absent.Delivered()==nearby.Delivered() && absent.Delivered()==received);
    assert(absent.NextSecond()==(end+24LL)*3600);
    assert(std::abs(work-WorkSeconds(start,end))<1.e-7);
    SamePlot(reference,away);
    SamePlot(Garden{},dry);
    assert(away.Beds[0]==Crop::Ripe && away.Beds[1]==Crop::Dry && away.WetCount(1)==1);
    assert(away.Use(0)==Tending::Picked && away.Bunches==1);
    const auto picked=away;
    for(int i=0;i<1000;++i)assert(absent.AdvanceTo(end,deliver));
    SamePlot(picked,away);
    assert(received==keys.size() && absent.Delivered()==received);
    assert(away.Use(0)==Tending::Sown && away.Bunches==1);
    std::cout<<mornings<<' '<<received<<' '<<absent.NextSecond()<<' '<<std::llround(work)<<'\n';
}

// Pause at precisely the same game hour after two different frame histories.
static void Cadence(int hz)
{
    const auto tick=Step(1./hz,12.,false,false);
    WorldSum sum;
    double hour=30.;
    DawnSchedule jobs(hour),jump(hour);
    const auto id=Places::Join("fixture.home","garden");
    assert(jobs.Add(id) && jump.Add(id));
    std::vector<std::string> played,waited;
    auto receive=[&](DawnEvent e){played.push_back(EventKey(e));};
    for(int i=0;i<300*hz;++i){
        assert(played.empty());
        hour=sum.Add(hour,tick.WorldHours);
        assert(jobs.AdvanceTo(hour,receive));
    }
    hour=sum.Add(hour,Step(300.,12.,false,true).WorldHours);
    assert(jobs.AdvanceTo(hour,receive));
    assert(jump.AdvanceTo(31.,[&](DawnEvent e){waited.push_back(EventKey(e));}));
    assert(hour==31. && played==waited && jobs.Delivered()==1);
    assert(jobs.NextSecond()==jump.NextSecond() && jobs.NextSecond()==55*3600);
    assert(Garden::NextHour(hour,Garden::Morning)==55.);
}

static void Boundary()
{
    struct Point { double X,Y; } here{};
    double heading=0,stride=0;
    PastureRoam pasture;
    Sheep sheep=Sheep::Staying;
    auto advance=[&](ClockStep tick){
        pasture.Advance(sheep,tick.ActiveSeconds,here,heading,stride,false,
                        [](Point,Point){return true;});
    };
    const auto pause=Step(86400,12,true,true);
    assert(!pause.ActiveSeconds && !pause.WorldHours && !pause.PresentationSeconds);
    for(int i=0;i<899;++i)advance(Step(.05,0,false,false));
    advance(pause);
    assert(sheep==Sheep::Staying);
    advance(Step(.05,0,false,false));
    assert(sheep==Sheep::Roaming);

    pasture={};
    sheep=Sheep::Staying;
    const auto tick=Step(.05,12,false,false);
    const double before=31.-tick.WorldHours;
    DawnSchedule jobs(before);
    assert(jobs.Add(Places::Join("fixture.home","pasture")));
    auto dawn=[&](DawnEvent){pasture.Dawn();};
    assert(jobs.AdvanceTo(before+pause.WorldHours,dawn) && jobs.Delivered()==0);
    advance(pause);
    assert(sheep==Sheep::Staying);
    assert(jobs.AdvanceTo(before+tick.WorldHours,dawn) && jobs.Delivered()==1);
    advance(tick);
    assert(sheep==Sheep::Roaming);
    pasture={};
    sheep=Sheep::Staying;
    assert(jobs.AdvanceTo(31.+pause.WorldHours,dawn));
    advance(tick);
    assert(sheep==Sheep::Staying && jobs.Delivered()==1);
}

static void Visit()
{
    ResidentVisit baker;
    ResidentAbsence away;
    using Arrival=ResidentVisit::Arrival;
    const ResidentSight::View near{{200,0,171},200,ResidentSight::Result::Clear};
    assert(baker.Advance(.2,near)==Arrival::First);
    away.Leave(.2);
    // A world-only wait or a paused outing cannot start a second greeting.
    away.Resume(baker,.2+Step(86400,12,false,true).ActiveSeconds);
    assert(baker.Advance(.2,near)==Arrival::None);
    away.Leave(.4);
    away.Resume(baker,5.);
    assert(baker.Advance(0,near)==Arrival::None);
    assert(baker.Advance(.2,near)==Arrival::Return);
    for(int i=0;i<100;++i){
        away.Resume(baker,5.2+i*.05);
        assert(baker.Advance(.05,near)==Arrival::None);
    }
}

int main()
{
    Cadence(16);
    Cadence(128);
    Boundary();
    Visit();
    for(int count:{1,3,3650})Compare(count);
}
