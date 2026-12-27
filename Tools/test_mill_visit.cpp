#include "../Game/Yonderwood/Source/Yonderwood/MillVisit.h"
#include <cassert>

static void CheckAway(const Farm::MillVisit& visit,bool familiar)
{
    assert(!visit.Near() && !visit.Busy() && !visit.Ready() && !visit.Spoken());
    assert(visit.Tie()==0 && visit.Attention()==0 && visit.Familiar()==familiar);
}

int main()
{
    Farm::MillVisit visit;
    CheckAway(visit,false);
    visit.Update(5,350.01,false);
    visit.Update(5,250,true);
    CheckAway(visit,false);
    assert(!visit.Talk());

    // Enter at the inner edge, pause, then step away during the knot.
    visit.Update(1,350,false);
    assert(visit.Near() && visit.Busy() && !visit.Ready() && !visit.Talk());
    assert(visit.Tie()==.5 && visit.Attention()==0);
    visit.Update(0,250,false);
    assert(visit.Tie()==.5 && !visit.Spoken());
    visit.Update(.5,480,false);
    assert(visit.Tie()==.75 && !visit.Talk());
    visit.Update(1,480.01,false);
    visit.Update(3,400,false);
    CheckAway(visit,false);

    // Finish the knot, pause halfway through looking up, then go inside.
    visit.Update(2,250,false);
    assert(visit.Tie()==1 && visit.Attention()==0 && !visit.Talk());
    visit.Update(.2,250,false);
    const double glance=visit.Attention();
    assert(glance>.49 && glance<.51 && visit.Busy() && !visit.Talk());
    visit.Update(0,250,false);
    assert(visit.Attention()==glance);
    visit.Update(.5,250,true);
    CheckAway(visit,false);

    // An early press is never queued. Waiting silently earns no recognition.
    visit.Update(.1,250,false);
    assert(!visit.Talk());
    visit.Update(20,250,false);
    assert(visit.Ready() && !visit.Busy() && !visit.Spoken());
    visit.Update(.1,500,false);
    CheckAway(visit,false);

    for(int fps:{30,60,120})
    {
        Farm::MillVisit timed;
        const int frames=24*fps/10;
        for(int i=0;i<frames;++i)
        {
            assert(!timed.Talk());
            timed.Update(1./fps,250,false);
        }
        assert(timed.Ready() && timed.Tie()==1 && timed.Attention()==1);
    }

    visit.Update(2.4,250,false);
    assert(visit.Talk() && visit.Spoken() && !visit.Ready() && !visit.Familiar());
    visit.Update(30,480,false);
    assert(!visit.Talk() && visit.Spoken() && !visit.Busy() && visit.Attention()==1);
    visit.Update(.1,481,false);
    CheckAway(visit,true);
    for(int day=0;day<30;++day)visit.Update(86400,5000,false);
    CheckAway(visit,true);
    visit.Update(1,250,false);
    assert(visit.Familiar() && visit.Busy() && !visit.Talk());
    visit.Update(2,250,false);
    assert(visit.Familiar() && visit.Talk() && !visit.Talk());
    visit={};
    CheckAway(visit,false);
}
