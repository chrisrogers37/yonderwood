#include "../Game/Yonderwood/Source/Yonderwood/PortableTransfer.h"
#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include "../Game/Yonderwood/Source/Yonderwood/PailPlacement.h"

#include <cassert>
#include <cmath>

namespace
{
using namespace Farm::Portable;
const std::string Home="fixture.home", Away="fixture.neighbor";
const std::string Id=Home+".pail.0", Here=Home+".yard.well", There=Away+".yard.well";

World Start(bool Full)
{
    World W;
    W.Visitor={Home,3};
    W.Bucket={Id,"",Full};
    assert(AddArea(W,Home));
    W.Areas.at(Home).Rings=2;
    assert(Advance(W,60120));
    assert(AddArea(W,Away));
    return W;
}

void Same(const World& W,const World& Expected)
{
    assert(W.Second==Expected.Second && W.Visitor.Place==Expected.Visitor.Place);
    assert(W.Visitor.Berries==Expected.Visitor.Berries && W.Bucket.Id==Expected.Bucket.Id);
    assert(W.Bucket.Full==Expected.Bucket.Full && W.Bucket.Rest==Expected.Bucket.Rest);
    assert(W.Areas.size()==Expected.Areas.size());
    for(const auto& Pair:Expected.Areas)
    {
        const Area& A=W.Areas.at(Pair.first);
        const Area& B=Pair.second;
        assert(A.Rings==B.Rings && A.Dawns==B.Dawns && A.Last==B.Last && A.Next==B.Next);
    }
}

void Blocked(World W,Activity State)
{
    const World Before=W;
    assert(!Cross(W,State,Home,Away));
    assert(!Rest(W,State,Here));
    assert(!Lift(W,State,Id));
    Same(W,Before);
}

void MotionWindow(const Farm::BucketMotion& Motion,const World& W)
{
    const double End=Motion.Start+Motion.Duration();
    for(double Now:{Motion.Start,std::nextafter(End,Motion.Start)})
    {
        const Activity State{Motion.Active(Now)};
        assert(!Safe(State));
        Blocked(W,State);
    }
    assert(Safe({Motion.Active(End)}));
}

void Journey(bool Full)
{
    World W=Start(Full);
    World Expected=W;
    Farm::PailPlacement Slots;
    if(Full)assert(Slots.Fill(0));
    Farm::BucketMotion Motion;
    Motion.Return(0.,Full,0);
    MotionWindow(Motion,W);
    // Touching ground isn't sufficient. The fingers still have to release.
    assert(Motion.At(Motion.ReturnLanding,Full).Ground==1.);
    assert(!Rest(W,{Motion.Active(Motion.ReturnLanding)},Here));
    Motion={}; // Interrupted before committing any support change.
    Same(W,Expected);
    assert(Cross(W,{Motion.Active(0.)},W.Visitor.Place,Away));
    Expected.Visitor.Place=Away;
    assert(!Rest(W,{},Here) && !Rest(W,{},"yard.well"));
    Same(W,Expected);

    Motion.Return(1.,Full,0);
    assert(Rest(W,{Motion.Active(1.+Motion.ReturnDuration)},There));
    assert(Slots.RestAtWell(0) && Slots.Occupant(-1)==0);
    assert(W.Bucket.Full==Slots.Full[0] && !Slots.RestAtWell(1));
    Expected.Bucket.Rest=There;
    assert(!Rest(W,{},There) && !Lift(W,{},Away+".pail.0"));
    Same(W,Expected);

    assert(Cross(W,{},Away,Home));
    Expected.Visitor.Place=Home;
    assert(!Lift(W,{},Id) && !Rest(W,{},Here));
    Same(W,Expected);
    assert(Cross(W,{},Home,Away));
    Motion.Pickup(4.);
    assert(!Motion.Busy(4.));
    MotionWindow(Motion,W);
    assert(Motion.QueueWhileLifting(4.));
    const double End=Motion.Start+Motion.Duration();
    assert(!Lift(W,{Motion.Active(End),false,Motion.ReturnQueued},Id));
    Motion={};
    assert(Lift(W,{},W.Bucket.Id) && !Lift(W,{},Id));
    assert(Slots.Occupant(0)==-1);
    assert(Cross(W,{},Away,Home));
    Same(W,Start(Full));

    Motion.Draw(7.);
    MotionWindow(Motion,W);
    Motion.Pour(9.,0,0);
    MotionWindow(Motion,W);
    assert(Rest(W,{},Here));
    assert(Lift(W,{},Id));
    Same(W,Start(Full));
}
}

int main()
{
    Journey(true);
    Journey(false);
    World W=Start(true);
    for(int Mask=1;Mask<8;++Mask)
    {
        const Activity State{bool(Mask&1),bool(Mask&2),bool(Mask&4)};
        assert(!Safe(State));
        Blocked(W,State);
        World Resting=W;
        assert(Rest(Resting,{},Here));
        Blocked(Resting,State);
    }
    assert(!Cross(W,{},Home,Home) && !Cross(W,{},Home,"fixture.unknown"));
    assert(!Cross(W,{},Away,Home) && !Cross(W,{},"",Away));
    Same(W,Start(true));
    W.Areas.at(Away).Next.clear();
    Blocked(W,{});
    W.Bucket.Rest=Here;
    Blocked(W,{});
    W=Start(false);
    W.Areas.erase(Away);
    assert(!Cross(W,{},Home,Away));
    assert(Rest(W,{},Here) && Lift(W,{},Id));
}
