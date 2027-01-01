#include "../Game/Yonderwood/Source/Yonderwood/OutingClock.h"
#include "../Game/Yonderwood/Source/Yonderwood/Garden.h"
#include <cassert>
#include <initializer_list>
#include <limits>

using Farm::Distant::Step;

static void frozen(double seconds, bool paused)
{
    const auto tick=Step(seconds,12.,true,paused);
    assert(tick.ActiveSeconds==0. && tick.WorldHours==0. && tick.PresentationSeconds==0.);
}

static void rates()
{
    constexpr double dt=.0625;
    const auto normal=Step(dt,12.,false,false);
    const auto slow=Step(dt,3.,false,false);
    const auto speaking=Step(dt,12.,true,false);
    const auto stopped=Step(dt,0.,false,false);
    const auto reading=Step(dt,0.,true,false);
    assert(std::abs(normal.WorldHours*3600.-dt*12.)<1.e-15);
    assert(std::abs(slow.WorldHours*3600.-dt*3.)<1.e-15);
    assert(std::abs(speaking.WorldHours*3600.-dt)<1.e-15);
    assert(stopped.WorldHours==0. && reading.WorldHours==0.);
    assert(Step(dt,-1.,false,false).WorldHours==0.);
#ifndef __FAST_MATH__
    assert(Step(dt,std::numeric_limits<double>::infinity(),true,false).WorldHours==0.);
#endif
    for(const auto& tick : {normal,slow,speaking,stopped,reading})
        assert(tick.ActiveSeconds==dt && tick.PresentationSeconds==dt);
}

static void dawn(int ticks)
{
    using Farm::Garden;
    Farm::Distant::WorldSum sum;
    const double dt=300./ticks;
    const double delta=Step(dt,12.,false,false).WorldHours;
    double hour=30.;
    for(double target : {31.,55.,103.}){
        if(target==103.){
            hour=102.; // Explicit wait to a later day.
            sum={};
        }
        const int hours=int(target-hour);
        for(int i=1;i<hours*ticks;++i)hour=sum.Add(hour,delta);
        assert(hour<target && Garden::NextHour(hour,Garden::Morning)==target);
        assert(sum.Add(hour,Step(dt,12.,true,true).WorldHours)==hour);
        hour=sum.Add(hour,delta);
        assert(hour==target);
        assert(sum.Add(hour,0.)==target && Garden::NextHour(hour,Garden::Morning)==target+24.);
    }
}

static void recovery()
{
    Farm::Distant::WorldSum sum;
    // Two half-ULPs straddling a pause must still make one representable tick.
    const double start=31., next=std::nextafter(start,32.);
    const double half=(next-start)/2.;
    assert(sum.Add(start,half)==start);
    assert(sum.Add(start,0.)==start);
    assert(sum.Add(start,half)==next);
    sum={};
    assert(sum.Add(start,half)==start);
    sum={}; // Restored endpoints inherit no previous rounding.
    assert(sum.Add(start,half)==start);
}

int main()
{
    rates();
    dawn(4800);
    dawn(38400);
    recovery();
    frozen(.08,true);
    frozen(0.,false);
    frozen(-.08,false);
#ifndef __FAST_MATH__
    frozen(std::numeric_limits<double>::quiet_NaN(),false);
    frozen(std::numeric_limits<double>::infinity(),false);
#endif
}
