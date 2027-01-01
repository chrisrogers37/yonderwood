#include "../Game/Yonderwood/Source/Yonderwood/ResidentWork.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using Farm::ResidentSight;
using Farm::ResidentVisit;
using Farm::Distant::ResidentAbsence;
using Farm::Distant::WorkSeconds;
using Arrival=ResidentVisit::Arrival;

static void CheckWork(double End)
{
    constexpr double Start=16.7;
    // A continuously visible baker works at the default 12x world rate.
    const int Steps=static_cast<int>(std::round((End-Start)*300*4));
    double Continuous=0;
    for(int I=1;I<=Steps;++I){
        Continuous+=.25;
        assert(std::abs(WorkSeconds(Start,Start+Continuous/300)-Continuous)<1.e-8);
    }
    const double Skipped=WorkSeconds(Start,End);
    assert(std::abs(Continuous-Skipped)<1.e-8);
    assert(std::abs(std::fmod(Continuous,10.4)-std::fmod(Skipped,10.4))<1.e-8);
}

int main()
{
    CheckWork(31.);
    CheckWork(79.);
    assert(WorkSeconds(0.,3650.*24)==3650.*24*300);
    assert(WorkSeconds(16.7,16.7)==0.);
    assert(WorkSeconds(16.7,0.)==0.);
    assert(WorkSeconds(16.7,std::numeric_limits<double>::infinity())==0.);

    const ResidentSight Home{{0,0,0},1,0,{0,0,140}};
    const ResidentSight Neighbor{{5000,1000,0},0,1,{0,0,140}};
    const auto Near=Home.Observe({200,0,165});
    const auto Other=Neighbor.Observe({5000,1200,165});
    const auto Far=Home.Observe({5000,1200,165});
    ResidentVisit Baker,Visible,Second;
    ResidentAbsence Away,OtherAway;

    // Waiting three mornings or pausing midway through acquisition gives no dwell.
    assert(Baker.Advance(.1,Near)==Arrival::None);
    Away.Leave(.1);
    Away.Resume(Baker,.1);
    assert(Baker.Advance(0.,Near)==Arrival::None);
    assert(Baker.Advance(.05,Near)==Arrival::First);
    assert(Visible.Advance(.15,Near)==Arrival::First);
    Away.Leave(.15);
    OtherAway.Leave(0.);
    for(int I=0;I<200;++I)assert(Visible.Advance(.05,Far)==Arrival::None);
    Away.Leave(10.); // A duplicate unload must not shorten the absence.
    Away.Resume(Baker,10.15);
    assert(!Baker.Pose().Tracking && Baker.Pose().Look==0.);
    OtherAway.Resume(Second,10.15);
    assert(Second.Advance(.15,Other)==Arrival::First);
    assert(Baker.Advance(.1,Near)==Arrival::None);
    Away.Resume(Baker,11.);
    assert(Baker.Advance(.05,Near)==Arrival::Return);
    assert(Visible.Advance(.15,Near)==Arrival::Return);
    assert(Baker.Advance(.72,Near)==Arrival::None);
    assert(Visible.Advance(.72,Near)==Arrival::None);
    assert(Baker.Pose().Dip>.99 && Baker.Pose().Dip==Visible.Pose().Dip);
    assert(Second.Pose().Dip==0. && Second.Pose().Target.Y==200.);

    // Short absence after cooldown does not rearm. Even a true departure
    // inside cooldown is silent, including while lingering after the return.
    assert(Baker.Advance(4.,Near)==Arrival::None);
    Away.Leave(15.02);
    Away.Resume(Baker,15.72);
    assert(Baker.Advance(.15,Near)==Arrival::None);
    OtherAway.Leave(10.30);
    OtherAway.Resume(Second,11.30);
    assert(Second.Advance(.15,Other)==Arrival::None);
    assert(Second.Advance(5.,Other)==Arrival::None);
    Away.Leave(15.87);
    Away.Resume(Baker,1000000.);
    assert(Baker.Advance(.15,Near)==Arrival::Return);
    assert(Baker.Advance(5.,Near)==Arrival::None);
    std::puts("Resident work passed: one and three dawns, two stalls, active departures and returns");
}
