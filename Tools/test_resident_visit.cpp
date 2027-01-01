#include "../Game/Yonderwood/Source/Yonderwood/ResidentVisit.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using Site=Farm::ResidentSight;
using Visit=Farm::ResidentVisit;
using Event=Visit::Arrival;
using Action=Visit::Activity;
using View=Site::View;

namespace
{
bool Close(double A,double B){return std::abs(A-B)<1.e-7;}

struct Trial
{
    Site Stall;
    double Step;
    Visit State{};
    int Starts=0,Returns=0,Ticks=0;
    double Time=0,LastStart=-1;

    // Reproduce the same visitor path in two independent frames of reference.
    View At(double Cm,bool Hidden=false) const
    {
        const auto& O=Stall.Origin;
        const Site::Box Screen{{100,-20,-200},{101,20,240}};
        const Site::Point Here{O.X+Stall.ForwardX*Cm,O.Y+Stall.ForwardY*Cm,-389};
        return Stall.Observe(Here,&Screen,Hidden?1:0);
    }
    void Hold(double Seconds,double Cm=200,Action Doing=Action::Working,bool Hidden=false)
    {
        const View Seen=At(Cm,Hidden);
        const double Pattern[]={.008,.056,.017,.033,.08};
        while(Seconds>1.e-11){
            double Dt=std::min(Seconds,Step>0?Step:Pattern[Ticks%5]);
            ++Ticks;
            Seconds-=Dt;
            Time+=Dt;
            const double Prior=State.Pose().Dip;
            const int Before=State.Starts(),BeforeReturn=State.Returns();
            const Event Start=State.Advance(Dt,Seen,Doing);
            assert(State.Starts()==Before+(Start!=Event::None));
            assert(State.Returns()==BeforeReturn+(Start==Event::Return));
            assert(State.Sight().State==Seen.State && State.Sight().Distance==Seen.Distance);
            assert(State.Sight().Blocker==Seen.Blocker);
            auto F=State.Pose();
            assert(F.Look>=0 && F.Look<=1 && F.Dip>=0 && F.Dip<=1);
            if(Hidden || Cm<0 || Cm>=525 || Doing==Action::Busy)assert(!F.Tracking);
            if(Doing==Action::Speaking)assert(F.Dip<=Prior);
            if(Start!=Event::None){
                assert(Seen.State==Site::Result::Clear && Doing==Action::Working && Cm<=320);
                ++Starts;
                Returns+=(Start==Event::Return);
                LastStart=Time-F.Age;
            }
        }
    }
};

void Interruptions(Site Stall)
{
    Trial A{Stall,.05};
    Visit& State=A.State;
    const Visit& Read=State;
    const View Near=A.At(200),Far=A.At(600);
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    const double Inf=std::numeric_limits<double>::infinity();

    // An unavailable observation interrupts both acquisition and tracking.
    View Missing=Far;
    Missing.State=Site::Result::Unknown;
    assert(State.Advance(.149,Near)==Event::None);
    assert(State.Advance(.001,Missing)==Event::None);
    assert(State.Advance(.149,Near)==Event::None);
    assert(State.Advance(.721,Near)==Event::First);
    for(double Dt:{0.,-1.,Inf,NaN}){
        assert(State.Advance(Dt,Far,Action::Speaking)==Event::None);
        assert(Close(Read.Pose().Age,.72) && Read.Pose().Tracking);
        assert(Close(Read.Sight().Distance,200) && Read.Starts()==1);
    }
    assert(State.Advance(.15,Missing)==Event::None);
    assert(!Read.Pose().Tracking && Close(Read.Pose().Look,.5));
    assert(Read.Pose().Target.X==Near.Target.X && Read.Pose().Target.Y==Near.Target.Y);
    assert(Read.Sight().State==Site::Result::Unknown && Read.Sight().Distance==-1);
    View Broken=Far;
    Broken.Target.Z=NaN;
    View BadRange=Far;
    BadRange.Distance=Inf;
    for(auto Invalid:{Missing,Broken,BadRange}){
        // Never combine two partial departures around an unavailable sample.
        State.Advance(.749,Far);
        State.Advance(4,Invalid);
        assert(Read.Sight().State==Site::Result::Unknown && Read.Pose().Look==0);
        State.Advance(.749,Far);
        assert(State.Advance(2,Near)==Event::None);
    }
    assert(Read.Starts()==1 && Read.Returns()==0);
    State.Advance(.75,Far);
    assert(State.Advance(.87,Near)==Event::Return);
    assert(Close(Read.Pose().Dip,1));
    State.Advance(.15,Near,Action::Busy);
    assert(!Read.Pose().Tracking && Close(Read.Pose().Dip,.5));
    State.Advance(.15,Near);
    assert(Read.Pose().Look==0 && Read.Pose().Dip==0);
    assert(State.Advance(8,Near)==Event::None && Read.Starts()==2 && Read.Returns()==1);
}

void Exercise(Site Stall,double Step)
{
    Trial A{Stall,Step};
    A.Hold(1,600);
    A.Hold(.10);
    A.Hold(3,200,Action::Working,true);
    A.Hold(.10,320);
    A.Hold(.05,321);
    A.Hold(.149,320);
    assert(A.Starts==0);
    A.Hold(.001,320);
    assert(A.Starts==1 && A.Returns==0 && Close(A.LastStart,A.Time));
    A.Hold(.72);
    auto Peak=A.State.Pose();
    assert(Close(Peak.Age,.72) && Close(Peak.Look,1) && Peak.Dip==0 && Peak.Tracking);
    // Repeated rendering, menu time and dawn have zero active time.
    for(int I=0;I<200;++I){
        assert(A.State.Advance(0,A.At(750),Action::Speaking)==Event::None);
        assert(A.State.Pose().Look==Peak.Look && A.State.Pose().Age==Peak.Age);
    }
    A.Hold(.88);
    assert(Close(A.State.Pose().Look,.5)); // No truncation at age 1.60.
    A.Hold(.38);
    assert(A.State.Pose().Look==0 && !A.State.Pose().Tracking);
    A.Hold(12);
    for(int I=0;I<5;++I){
        for(double D:{319.,321.,524.,526.,524.})A.Hold(.2,D);
        A.Hold(.749,525);
        A.Hold(.04,-254);
        A.Hold(.5);
    }
    assert(A.Starts==1);
    A.Hold(.75,525);
    const double Entry=A.Time;
    A.Hold(.87);
    assert(A.Starts==2 && A.Returns==1 && Close(A.LastStart,Entry+.15));
    assert(Close(A.State.Pose().Dip,1));
    const auto Last=A.State.Pose().Target;
    A.Hold(.15,260,Action::Working,true);
    auto Cut=A.State.Pose();
    assert(!Cut.Tracking && Close(Cut.Look,.5) && Close(Cut.Dip,.5));
    assert(Cut.Target.X==Last.X && Cut.Target.Y==Last.Y);
    A.Hold(.15);
    assert(A.State.Pose().Look==0 && A.State.Pose().Dip==0);
    A.Hold(8);
    assert(A.Starts==2);

    Trial B{Stall,Step};
    B.Hold(.3);
    B.Hold(.9,600);
    B.Hold(8);
    assert(B.Starts==1); // Fast arrival stays silent even after cooldown expires.
    B.Hold(.75,600);
    B.Hold(.5);
    assert(B.Starts==2 && B.Returns==1);
    B.Hold(1,180,Action::Busy);
    B.Hold(5);
    assert(B.Starts==2 && B.State.Pose().Look==0);
    B.Hold(.5,590);
    B.State.Advance(0,B.At(590));
    B.Hold(.9);
    assert(B.Starts==2);

    // The cooldown is tested at entry, even if it expires within this tick.
    for(double Gap:{2.999,3.}){
        Trial C{Stall,Step};
        C.Hold(.15);
        C.Hold(Gap,600);
        C.Hold(4);
        assert(C.Starts==(Gap<3?1:2));
    }

    Trial Talk{Stall,Step};
    Talk.Hold(.09);
    Talk.Hold(5,180,Action::Speaking);
    assert(Talk.Starts==0 && Talk.State.Pose().Look==1);
    assert(Talk.State.Starts()==0 && Talk.State.Returns()==0);
    Talk.Hold(5);
    assert(Talk.Starts==0 && Talk.State.Pose().Look==0);
    Talk.Hold(1,590);
    Talk.Hold(.87);
    assert(Talk.Returns==1 && Close(Talk.State.Pose().Dip,1));
    Talk.Hold(.000001,180,Action::Speaking);
    assert(Talk.State.Pose().Dip>.99999);
    Talk.Hold(.149999,180,Action::Speaking);
    assert(Talk.State.Pose().Look==1 && Close(Talk.State.Pose().Dip,.5));
    Talk.Hold(.15,180,Action::Speaking,true);
    assert(!Talk.State.Pose().Tracking && Close(Talk.State.Pose().Dip,.25));
    Talk.Hold(.16,180,Action::Speaking,true);
    assert(Talk.State.Pose().Look==0);
    Talk.Hold(6);
    assert(Talk.Starts==1);
    assert(Talk.State.Starts()==1 && Talk.State.Returns()==1);
    Talk.State={};
    assert(Talk.State.Starts()==0 && Talk.State.Returns()==0);
    assert(Talk.State.Sight().State==Site::Result::Unknown);
    Talk.Hold(1,200,Action::Busy);
    Talk.Hold(.149);
    assert(Talk.Starts==1);
    Talk.Hold(.32);
    assert(Talk.Starts==2 && Talk.Returns==1 && Close(Talk.State.Pose().Age,.319));
    Talk.Hold(.31,5900);
    assert(Talk.State.Pose().Look==0);
    Talk.State={};
    Talk.Hold(1,170,Action::Speaking,true);
    assert(Talk.State.Pose().Look==0 && Talk.Starts==2);
    Talk.Hold(.8);
    assert(Talk.Starts==3 && Talk.Returns==1);

    // One complete uninterrupted return has one dip, independent of sampling.
    A.Hold(2,600);
    int Rises=0;
    double Previous=0;
    bool Fell=false;
    for(double T=0;T<2.6;){
        const double Dt=Step>0?Step:.043;
        A.Hold(Dt);
        T+=Dt;
        const double Dip=A.State.Pose().Dip;
        if(Dip>Previous){assert(!Fell);if(Previous==0)++Rises;}
        if(Dip<Previous)Fell=true;
        Previous=Dip;
    }
    assert(Rises==1 && Fell && A.Returns==2 && A.State.Pose().Look==0);
    assert(A.State.Advance(std::numeric_limits<double>::quiet_NaN(),A.At(700))==Event::None);
    A.Hold(3);
    assert(A.Starts==3);
}
}

int main()
{
    const Site Martin{{-14350,-2380,-560},0,1,{-13,0,120}};
    const Site Mabel{{-13128,300,-408},-1,0,{0,0,0}};
    Interruptions(Martin);
    Interruptions(Mabel);
    for(double Step:{.05,1./30,1./60,1./120,.08,0.}){
        Exercise(Martin,Step);
        Exercise(Mabel,Step);
    }
    std::puts("visits passed: 2 residents x 6 cadences, exact onset, edges, real return, cooldown, speech, occlusion, reset");
}
