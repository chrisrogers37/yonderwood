#include "../Game/Yonderwood/Source/Yonderwood/BakerBehavior.h"
#include <cassert>
#include <cmath>

int main()
{
    Farm::BakerBehavior Baker;
    auto Close=[](double A,double B){return std::abs(A-B)<1.e-12;};

    // Neither a paused frame, the back of the stall nor a distant visitor
    // can start a glance. Work continues even outside the drawing radius.
    Baker.Advance(0,100,true);
    Baker.Advance(.25,100,false);
    Baker.Advance(.25,321,true);
    Baker.Advance(.25,4400,true);
    assert(Baker.Look==0 && Baker.Work==.75);

    // Count the entry frame as work, then slow the hands with the new gaze.
    Baker.Advance(.25,320,true);
    assert(Baker.Look==0 && Baker.Work==1);
    Baker.Advance(.135,200,true);
    assert(Close(Baker.Look,.15625) && Close(Baker.Work,1+.135*.84375));
    Baker.Advance(.405,200,true);
    const double Held=Baker.Work;
    assert(Baker.Look==1 && Close(Held,1+.135*.84375));
    Baker.Advance(0,600,true);
    Baker.Advance(1.16,200,true);
    assert(Baker.Look==1 && Baker.Work==Held);
    Baker.Advance(.63,200,true);
    assert(Close(Baker.Look,.5) && Close(Baker.Work,Held+.315));
    Baker.Advance(.63,200,true);
    assert(Close(Baker.Look,0) && Close(Baker.Work,Held+.945));

    // Lingering and a short step back do not trigger a repeat.
    Baker.Advance(.05,200,true);
    Baker.Advance(.6,524,true);
    Baker.Advance(.6,200,true);
    Baker.Advance(.6,200,true);
    assert(Baker.Look==0 && Close(Baker.Work,Held+.945+1.85));
    Baker.Advance(.1,525,true);
    Baker.Advance(.1,200,true);
    Baker.Advance(.6,200,true);
    assert(Baker.Look==1);

    // Walking behind the stall re-arms the next visit without cutting this one short.
    Baker.Advance(.1,100,false);
    assert(Baker.Look==1);
    Baker.Advance(2.4,100,false);
    Baker.Advance(.1,200,true);
    Baker.Advance(.6,200,true);
    assert(Baker.Look==1);
    Baker={};
    Baker.Advance(0,200,true);
    assert(Baker.Look==0 && Baker.Work==0);
    Baker.Advance(.1,200,true);
    Baker.Advance(.6,200,true);
    assert(Baker.Look==1 && Baker.Work==.1);
}
