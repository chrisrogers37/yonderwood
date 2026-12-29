#include "../Game/Yonderwood/Source/Yonderwood/SheepFollow.h"
#include <cassert>
#include <initializer_list>

void TestRoam();
int main()
{
    using namespace Farm;
    TestRoam();
    for(auto State:{Sheep::Grazing,Sheep::Lost})
    {
        assert(SheepOnWalk(State,375,false)==State);
        assert(SheepOnWalk(State,374,false)==Sheep::Following);
    }
    assert(SheepOnWalk(Sheep::Waiting,960,false)==Sheep::Waiting);
    assert(SheepOnWalk(Sheep::Waiting,959,false)==Sheep::Following);
    assert(SheepOnWalk(Sheep::Following,980,false)==Sheep::Following);
    assert(SheepOnWalk(Sheep::Following,981,false)==Sheep::Lost);
    assert(SheepOnWalk(Sheep::Following,981,true)==Sheep::Following);

    auto State=SheepOnRequest(Sheep::Following);
    assert(State==Sheep::Staying);
    for(double Gap:{0.,180.,380.,1200.,955.,120.})
    {
        State=SheepOnWalk(State,Gap,false);
        assert(State==Sheep::Staying);
        assert(SheepOnWalk(Sheep::Settled,Gap,true)==Sheep::Settled);
    }
    assert(SheepOnRequest(State)==Sheep::Following);
    for(auto Other:{Sheep::Settled,Sheep::Waiting,Sheep::Grazing,Sheep::Lost})
        assert(SheepOnRequest(Other)==Other);
}

struct Spot {double X,Y;};

void TestRoam()
{
    using namespace Farm;
    PastureRoam R;
    Spot P{100,200};
    double Heading=175,Stride=0;
    Sheep State=Sheep::Staying;
    bool Blocked=false;
    auto Tick=[&](double Dt,bool Busy=false){
        R.Advance(State,Dt,P,Heading,Stride,Busy,[&](Spot,Spot B){
            return !Blocked&&B.Y>=150;
        });
    };
    Tick(44.99);
    assert(State==Sheep::Staying&&Stride==0);
    Tick(0);
    assert(State==Sheep::Staying);
    Tick(.02);
    assert(State==Sheep::Roaming&&Stride==0);
    Tick(2.5);
    assert(Heading<175&&Heading>100&&Stride==0);
    Tick(1.5);
    assert(Stride>0&&R.Speed>0&&R.Speed<60);
    const double During=Stride;
    Tick(3,true);
    assert(Stride==During&&R.Speed==0);
    // A new obstruction after choosing a clear route also stops the walk.
    PastureRoam Interrupted=R;
    Spot Stopped=P;
    double Facing=Heading,Distance=Stride;
    Interrupted.Advance(State,1.,Stopped,Facing,Distance,false,[](Spot,Spot){return false;});
    assert(Distance==During&&Stopped.X==P.X&&Stopped.Y==P.Y&&Interrupted.Speed==0);
    Tick(4);
    assert(std::abs(P.X-215)<.01&&P.Y==200&&R.Speed==0);
    Tick(10);
    assert(std::abs(Stride-115)<.01);
    for(int I=0;I<6000;++I){
        double Old=Stride;
        Tick(.05);
        assert(Stride>=Old&&Stride-Old<=3.001);
        assert(std::hypot(P.X-100,P.Y-200)<=PastureRoam::Radius+.001&&P.Y>=150);
        assert(SheepOnWalk(State,1,false)==Sheep::Roaming);
    }
    assert(Stride>1000&&SheepOnRequest(State)==Sheep::Following);

    R={};
    State=Sheep::Staying;
    Blocked=true;
    R.Dawn();
    const double Before=Stride;
    Tick(0);
    assert(State==Sheep::Staying);
    Tick(20);
    assert(State==Sheep::Roaming&&Stride==Before);
    Blocked=false;
    Tick(10);
    assert(Stride>Before);
}
