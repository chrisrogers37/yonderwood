#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include "../Game/Yonderwood/Source/Yonderwood/HandAction.h"
#include <cassert>
#include <initializer_list>

using namespace Farm;

static BucketMotion::Frame Sample(const BucketMotion& Motion,double Now,bool Full)
{
    const auto F=Motion.At(Now,Full);
    const auto Paused=Motion.At(Now,Full);
    assert(Paused.Approach==F.Approach&&Paused.Curl==F.Curl&&Paused.Wrist==F.Wrist);
    assert(Paused.Ground==F.Ground&&Paused.Water==F.Water&&Paused.Support==F.Support);
    // The pail must have either a closed grip or a solid resting surface.
    if(F.Ground<1.)assert(F.Curl==1.&&F.Approach==1.&&F.Wrist==1.);
    if(F.Approach<1.)assert(F.Curl==0.&&F.Ground==1.);
    return F;
}

static void Landing(BucketMotion& Motion,int Rate,int Id,bool Full)
{
    int Landings=0;
    double Ground=0.;
    bool Released=false;
    const bool Pour=Motion.Kind==BucketMotion::Action::Tip;
    for(int I=0;I<=2*Rate;++I){
        const double Now=Motion.Start+double(I)/Rate;
        if(!Motion.Active(Now))break;
        assert(Motion.Busy(Now)&&Motion.Home==Id);
        assert(!Motion.QueueWhileLifting(Now)&&!Motion.ReturnQueued);
        const auto F=Sample(Motion,Now,false);
        assert(F.Ground>=Ground);
        if(Ground<1.&&F.Ground==1.){
            ++Landings;
            assert(F.Curl==1.&&F.Wrist==1.);
        }
        Ground=F.Ground;
        if(Pour){
            if(F.Stream>0.)assert(F.Support==1.);
            if(Ground==1.)assert(F.Water==0.&&Motion.Fill(Now)==1.);
        }else assert(F.Water==(Full?1.:0.));
        if(F.Curl==0.)Released=true;
        if(Released)assert(Ground==1.&&F.Curl==0.);
    }
    assert(Landings==1&&Released&&!Motion.Busy(Motion.Start+Motion.Duration()));
}

static void Pail(int Rate,int Id,bool Full)
{
    BucketMotion Motion;
    Motion.Pickup(7.);
    // Repeat Use before the grip closes and again after lift-off.
    double Ground=1.;
    for(int I=0;I<=Rate;++I){
        const double Now=7.+double(I)/Rate;
        if(I==1||I==Rate/2)assert(Motion.QueueWhileLifting(Now));
        const auto F=Sample(Motion,Now,Full);
        assert(F.Water==(Full?1.:0.)&&F.Ground<=Ground);
        if(I==1)assert(F.Ground==1.&&F.Curl==0.);
        if(I==Rate/2)assert(F.Ground<1.&&F.Curl==1.);
        Ground=F.Ground;
        if(!Motion.Active(Now))break;
    }
    assert(Ground==0.&&Motion.ReturnQueued);
    Motion.Return(8.,Full,Id);
    Landing(Motion,Rate,Id,Full);
    if(Full)for(int Row:{0,1}){
        Motion.Pour(10.,Row,Id);
        assert(Motion.Trough==Row);
        Landing(Motion,Rate,Id,true);
    }
}

static void Bowl(int Rate,int Id,Handling Kind,int Destination)
{
    const double Dt=1./Rate;
    HandAction Hand;
    assert(Hand.Start(Kind,Id,Destination));
    assert(!Hand.Advance(Hand.Contact()-Dt/2.,false));
    assert(!Hand.Advance(Dt,true)&&!Hand.Busy()&&!Hand.Committed);

    assert(Hand.Start(Kind,Id,Destination));
    int Transfers=0;
    for(int I=0;I<Rate&&Hand.Busy();++I){
        assert(Hand.Bowl()&&Hand.Kind==Kind&&Hand.Index==Id&&Hand.Destination==Destination);
        assert(!Hand.Start(Handling::Take,1-Id,1));
        const double Age=Hand.Age;
        assert(!Hand.Advance(0.,false)&&Hand.Age==Age);
        // AdvanceHands doubles follow-through speed on turning away
        // after contact. The two-handed gesture still has to finish.
        const bool Turn=Transfers!=0;
        const double Step=Turn?2.*Dt:Dt;
        const double Duration=Hand.Duration();
        if(Hand.Advance(Step,Turn)){
            ++Transfers;
            assert(Hand.Index==Id&&Hand.Destination==Destination);
            assert(Age<Hand.Contact()&&Hand.Age>=Hand.Contact());
        }
        if(Age+Step<Duration)assert(Hand.Busy());
        if(Hand.Busy())assert(Hand.Committed==(Transfers==1));
    }
    assert(Transfers==1&&!Hand.Busy()&&!Hand.Advance(Dt,true));
}

int main()
{
    for(int Rate:{30,60,120})for(int Id:{0,1}){
        for(bool Full:{false,true})Pail(Rate,Id,Full);
        Bowl(Rate,Id,Handling::Take,1);
        Bowl(Rate,Id,Handling::Return,0);
        for(int Mat:{2,3})Bowl(Rate,Id,Handling::Set,Mat);
    }
}
