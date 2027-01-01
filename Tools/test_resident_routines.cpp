// One visitor, two production stall views and work clocks, and an
// independent copy of the existing errand. Positions here are test inputs.
#include "../Game/Yonderwood/Source/Yonderwood/BakerBehavior.h"
#include "../Game/Yonderwood/Source/Yonderwood/BakerSight.h"
#include "../Game/Yonderwood/Source/Yonderwood/PotterSight.h"
#include "../Game/Yonderwood/Source/Yonderwood/Errand.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace
{
using Visit=Farm::ResidentVisit;
using Site=Farm::ResidentSight;
using Point=Site::Point;

struct Town
{
    struct Stall {Point Origin; double X,Y;};
    Stall Wheel,Counter;
    Visit Martin{};
    Farm::BakerBehavior Mabel{};
    Farm::Errand Trip{};
    double Clock=0;
    int MartinCount=0,MabelCount=0;

    // A visible direct exchange may own attention. The rule has no jar input.
    void Tick(double Dt,Point Player,bool Talking=false)
    {
        if(Dt<=0)return;
        Clock+=Dt;
        const auto AtWheel=Farm::PotterView(Wheel.Origin,Player,Wheel.X,Wheel.Y);
        const auto AtBread=Farm::BakerView(Counter.Origin,Player,Counter.X,Counter.Y);
        // Preserve the story's existing proximity semantics on their own.
        if(AtWheel.Distance<295)Trip.Visit();
        if(AtWheel.Distance>445)Trip.Leave();
        auto Activity=Talking?Visit::Activity::Speaking:Visit::Activity::Working;
        auto Pot=Martin.Advance(Dt,AtWheel,Activity);
        auto Loaf=Mabel.Advance(Dt,AtBread);
        auto Count=[](Visit::Arrival Start,int& Total){
            if(Start==Visit::Arrival::None)return;
            assert(Start==(Total==0?Visit::Arrival::First:Visit::Arrival::Return));
            ++Total;
        };
        Count(Pot,MartinCount);
        Count(Loaf,MabelCount);
    }
};

Point Front(const Town::Stall& Stall,double X,double Height=171)
{
    return {Stall.Origin.X+Stall.X*X,Stall.Origin.Y+Stall.Y*X,Stall.Origin.Z+Height};
}

void Walk(int Inventory,double Dt,double Yaw)
{
    const double C=std::cos(Yaw),S=std::sin(Yaw);
    Town Village{{{-14350,-2380,-560},-S,C},
                 {{-13128,300,-408},-C,-S}};
    auto& Jar=Village.Trip;
    auto Martin=[&](){return Village.Martin.Pose();};
    auto Mabel=[&](){return Village.Mabel.Pose();};
    const Point Outside{-13750,-1250,-389};
    double Expected=0;
    auto Stay=[&](double Seconds,Point Eye){
        Expected+=Seconds;
        while(Seconds>1.e-11){
            const double Slice=std::min(Dt,Seconds);
            Village.Tick(Slice,Eye);
            Seconds-=Slice;
        }
        assert(std::abs(Village.Clock-Expected)<1.e-8);
        assert(std::abs(Village.Mabel.Work-Expected)<1.e-8);
    };
    if(Inventory>0)assert(Jar.Take());
    Stay(1.,Outside);
    assert(Village.MartinCount==0 && Village.MabelCount==0);
    const auto Wheel=Front(Village.Wheel,200),Bread=Front(Village.Counter,160,19);
    Stay(.87,Wheel);
    assert(Martin().Look==1 && Martin().Dip==0 && Mabel().Look==0);
    if(Inventory>=2)assert(Jar.Give());
    Stay(.2,Wheel);
    assert(!Jar.Remembered() && !Jar.Familiar());
    // A short excursion beyond the errand's leave threshold does not
    // constitute a second social visit, even if story recognition changes.
    Stay(.06,Front(Village.Wheel,450));
    Stay(3.,Wheel);
    assert(Jar.Remembered()==(Inventory>=2) && Village.MartinCount==1);
    assert(Martin().Look==0);
    Stay(.87,Bread);
    assert(Mabel().Look==1 && Mabel().Dip==0 && Martin().Look==0);
    const double Work=Village.Mabel.Work;
    Village.Tick(0,Outside);
    Jar.Dawn();
    assert(Mabel().Look==1 && Village.Mabel.Work==Work);
    Stay(.4,Bread);
    assert(Mabel().Look==1 && std::abs(Village.Mabel.Work-Work-.4)<1.e-8);
    if(Inventory==3)assert(Jar.Arrange());
    Stay(3.,Outside);
    Stay(.87,Wheel);
    assert(Martin().Dip>.99999 && Mabel().Dip==0);
    Stay(3.,Wheel);
    assert(Martin().Look==0);
    Stay(.87,Bread);
    assert(Mabel().Dip>.99999 && Martin().Dip==0);
    Stay(2.,Bread);
    assert(Mabel().Look==0 && Village.MartinCount==2 && Village.MabelCount==2);
    assert(Village.Martin.Starts()==2 && Village.Martin.Returns()==1);
    assert(Village.Mabel.Attention.Starts()==2 && Village.Mabel.Attention.Returns()==1);
    // Unrelated speech, or a new exchange at the wheel, must never own both faces.
    Village.Tick(.4,Bread,true);
    assert(!Martin().Tracking && !Mabel().Tracking);
    assert(Jar.Available()==(Inventory==0) && Jar.HasJar()==(Inventory==1));
    assert(Jar.Flowers()==(Inventory==2) && Jar.Home()==(Inventory==3) && !Jar.Familiar());
}
}

int main()
{
    for(int Inventory=0;Inventory<4;++Inventory)
        for(double Step:{.08,1./30,1./120})
            for(double Yaw:{0.,.645771823237902,-2.146754979953025})
                Walk(Inventory,Step,Yaw);
    std::puts("routines passed: 36 two-resident traces, 4 jar paths, 3 stall orientations, 3 cadences, uninterrupted work clocks");
}
