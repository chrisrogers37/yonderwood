#include "../Game/Yonderwood/Source/Yonderwood/CarryResponse.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using Rule=Farm::CarryResponse;
using Pose=Rule::Pose;
using Material=Rule::Material;
constexpr Material Empty{0.,0.},Full{1.,0.},Wool{.45,1.};

static void Near(double A,double B,double Tolerance=1.e-10)
{
    assert(std::isfinite(A)&&std::abs(A-B)<=Tolerance);
}
static void Same(Pose A,Pose B)
{
    Near(A.Forward,B.Forward);
    Near(A.Right,B.Right);
    Near(A.Stride,B.Stride);
}

struct Walk
{
    Rule Driver;
    Rule::Sample At{10.,0.,0.,0.};
    Material Profile;
    int Hz;
    int Step=0;

    Walk(Material M,int Rate):Profile(M),Hz(Rate)
    {
        assert(Driver.Advance(1,At,M)==0.);
    }

    Pose Move(double Duration,double Speed,double YawRate)
    {
        const double End=At.Time+Duration;
        constexpr double Uneven[]={.011,.08,.004,.021,.049,.016};
        while(End-At.Time>1.e-12){
            const double Dt=std::min(End-At.Time,Hz?1./Hz:Uneven[Step++%6]);
            At.Time+=Dt;
            At.Heading+=YawRate*Dt;
            const double Angle=At.Heading*std::acos(-1.)/180.;
            At.X+=Speed*Dt*std::cos(Angle);
            At.Y+=Speed*Dt*std::sin(Angle);
            Near(Driver.Advance(1,At,Profile),Dt);
        }
        return Driver.Current();
    }

    void Pause()
    {
        const auto Before=Driver.Current();
        for(int I=0;I<20;++I){
            // Overlay closes before the next play tick. Stale controls, fill
            // and location must neither change the result nor seed a later kick.
            assert(Driver.Advance(1,{At.Time,-200.,14.,151.},Empty,0.)==0.);
            Same(Driver.Current(),Before);
        }
    }
};

using Trace=std::array<Pose,6>;
static Trace Run(Material M,int Rate)
{
    Walk W(M,Rate);
    const auto Start=W.Move(.1,328.,0.);
    const auto Steady=W.Move(.4,328.,0.);
    const auto Turning=W.Move(.3,328.,180.);
    W.Pause();
    const auto Bend=W.Move(.2,328.,180.);
    const auto Stop=W.Move(.1,0.,0.);
    const auto Rest=W.Move(.9,0.,0.);
    assert(Start.Forward<Steady.Forward&&Steady.Forward<0.);
    assert(Turning.Right<0.&&Bend.Right<Turning.Right);
    assert(Stop.Forward>0.&&Stop.Stride>0.&&Stop.Stride<.06);
    assert(std::hypot(Rest.Forward,Rest.Right)<.1&&Rest.Stride<1.e-10);
    return {Start,Steady,Turning,Bend,Stop,Rest};
}

static void CompareRates(Material M,const char* Label,double StartLag,double TurnLag,double Follow)
{
    const Trace Reference=Run(M,60);
    // Independent, rounded expectations for a 328 cm/s straight, 90 degree
    // turn in half a second and stop. Each sample is at the same active time.
    Near(Reference[0].Forward,-StartLag,.00006);
    Near(Reference[3].Right,-TurnLag,.00006);
    Near(Reference[4].Forward,Follow,.00006);
    for(int Rate:{15,20,24,30,60,90,120,144,0}){
        const auto Actual=Run(M,Rate);
        for(unsigned I=0;I<Reference.size();++I)Same(Actual[I],Reference[I]);
    }
    std::printf("%s cm  start %.4f  turn %.4f  stop %.4f  residual %.4f\n",
        Label,Reference[0].Forward,Reference[3].Right,Reference[4].Forward,
        std::hypot(Reference[5].Forward,Reference[5].Right));
}

static void HeadingSeams()
{
    for(auto M:{Empty,Full,Wool}){
        auto Turn=[M](double From,double To){
            Rule S;
            S.Advance(1,{0.,0.,0.,From},M);
            S.Advance(1,{.05,0.,0.,To},M);
            return S.Current();
        };
        Same(Turn(179.,-179.),Turn(0.,2.));
        Same(Turn(-179.,179.),Turn(0.,-2.));
        Same(Turn(0.,180.),Turn(360.,540.));
        Same(Turn(0.,180.),Turn(0.,-180.));
        assert(Turn(0.,180.).Right<0.);
    }
}

static void Interruptions()
{
    Walk W(Full,30);
    W.Move(.2,328.,-180.);
    W.Pause();
    assert(W.Driver.Current().Right>0.);
    assert(W.Driver.Advance(0,W.At,Full)==0.);
    Same(W.Driver.Current(),{});
    assert(W.Driver.Advance(1,W.At,Full)==0.);
    Same(W.Move(.1,0.,0.),{});
    W.Move(.2,328.,180.);
    assert(W.Driver.Advance(2,W.At,Wool)==0.);
    Same(W.Driver.Current(),{});
    W.Profile=Wool;
    // The same instance can acquire a different grip without a clock reset.
    W.Driver.Reset();
    assert(W.Driver.Advance(1,W.At,Wool)==0.);
    W.Move(.1,328.,0.);
    W.At.X+=1000.;
    W.At.Time+=.016;
    assert(W.Driver.Advance(1,W.At,Wool)==0.);
    Same(W.Move(.05,0.,0.),{});
    W.Move(.1,0.,180.);
    W.At.Time+=.5;
    assert(W.Driver.Advance(1,W.At,Wool)==0.);
    Same(W.Driver.Current(),{});
    W.Move(.1,328.,0.);
    W.At.Time=0.;
    assert(W.Driver.Advance(1,W.At,Wool)==0.);
    Same(W.Driver.Current(),{});
}

static void SupportAndStrafe()
{
    Rule A,B;
    for(int I=0;I<=120;++I){
        const double T=I/60.;
        const double Y=328.*std::min(T,.5);
        const double Free=T<.6?1.:0.;
        A.Advance(9,{T,0.,Y,0.},Full,Free);
        B.Advance(9,{T,0.,-Y,0.},Full,Free);
        auto P=A.Current(),Q=B.Current();
        Near(P.Right,-Q.Right);
        Near(P.Forward,0.);
        if(I==6)assert(P.Right< -1.);
        if(I==34)assert(P.Right>1.);
        if(T>=.6)Same(P,{});
    }
    A.Advance(9,{2.01,0.,164.,0.},Full);
    Same(A.Current(),{});
    // Same physical speed after rotating the travel basis through 90 degrees.
    Rule C;
    C.Advance(1,{0.,0.,0.,90.},Full);
    C.Advance(1,{.05,0.,16.4,90.},Full);
    Near(C.Current().Right,0.);
    assert(C.Current().Forward< -2.);
}

// Replay a jagged path in a second town translated, rotated by 37 degrees
// and optionally reflected. Only a reflection changes the local right axis.
static void TransformedRoute(Material M,double Mirror)
{
    constexpr double Angle=37.;
    const double C=std::cos(Angle*std::acos(-1.)/180.);
    const double S=std::sin(Angle*std::acos(-1.)/180.);
    Rule A,B;
    double T=1024.,X=0.,Y=0.,Heading=178.;
    for(int I=0;I<=1200;++I){
        const double Dt=I%3==0?.08:I%3==1?.00625:.033;
        const double Sign=I%7<3?1.:-1.;
        T+=Dt;
        X+=Sign*Dt*510.;
        Y+=Sign*Dt*310.;
        Heading+=Sign*Dt*360.;
        Near(A.Advance(2,{T,X,Y,Heading},M),I?Dt:0.);
        Near(B.Advance(7,{T,12000.+C*X-S*Mirror*Y,-4800.+S*X+C*Mirror*Y,
                          Angle+Mirror*Heading+(I%2?720.:0.)},M),I?Dt:0.);
        const auto P=A.Current(),Q=B.Current();
        Same(P,{Q.Forward,Mirror*Q.Right,Q.Stride});
        assert(std::abs(P.Forward)<=2.*M.Gain()&&std::abs(P.Right)<=Rule::SideRatio*M.Gain());
        assert(P.Stride>=0.&&P.Stride<=1.);
        // Only one replay receives a paused redraw with stale movement.
        Near(A.Advance(2,{T,X+900.,Y,0.},M),0.);
        Same(A.Current(),P);
    }
    assert(A.Current().Stride>0.);
}

static void HandoffDuringPause()
{
    Rule A,Fresh;
    A.Advance(1,{0.,0.,0.,0.},Full);
    A.Advance(1,{.05,16.4,0.,9.},Full);
    assert(A.Current().Forward<0.&&A.Current().Right<0.);
    // An immediate handoff must discard both history and the old sample.
    for(auto* R:{&A,&Fresh}){
        Near(R->Advance(3,{.05,16.4,0.,9.},Wool),0.);
        Same(R->Current(),{});
        Near(R->Advance(3,{.1,16.4,5.,0.},Wool),.05);
    }
    Same(A.Current(),Fresh.Current());
    assert(A.Current().Stride>0.);
    Near(A.Advance(0,{.1,16.4,5.,0.},Wool),0.);
    Same(A.Current(),{});
    Near(A.Advance(3,{.1,16.4,5.,0.},Wool),0.);
    Near(A.Advance(3,{.15,16.4,5.,0.},Wool),.05);
    Same(A.Current(),{});
}

static void InvalidInput()
{
    constexpr double Bad=std::numeric_limits<double>::quiet_NaN();
    auto Reject=[](Rule::Sample At,Material M,double Freedom){
        Rule A;
        A.Advance(1,{0.,0.,0.,0.},Full);
        A.Advance(1,{.05,10.,0.,12.},Full);
        assert(A.Current().Stride>0.);
        Near(A.Advance(1,At,M,Freedom),0.);
        Same(A.Current(),{});
        Near(A.Advance(1,{.11,14.,0.,0.},Full),0.);
        Same(A.Current(),{});
        Near(A.Advance(1,{.13,19.,0.,0.},Full),.02);
        assert(A.Current().Forward<0.);
    };
    Reject({Bad,10.,0.,0.},Full,1.);
    Reject({.1,Bad,0.,0.},Full,1.);
    Reject({.1,10.,Bad,0.},Full,1.);
    Reject({.1,10.,0.,std::numeric_limits<double>::infinity()},Full,1.);
    Reject({.1,10.,0.,0.},{Bad,0.},1.);
    Reject({.1,10.,0.,0.},{1.,Bad},1.);
    Reject({.1,10.,0.,0.},Full,Bad);
}

int main()
{
    CompareRates(Empty,"empty",.5254,1.0395,.5254);
    CompareRates(Full,"full ",2.4515,2.4967,2.4024);
    CompareRates(Wool,"cloth",1.7336,1.6389,1.6769);
    for(auto M:{Empty,Full,Wool}){
        TransformedRoute(M,1.);
        TransformedRoute(M,-1.);
    }
    HandoffDuringPause();
    InvalidInput();
    HeadingSeams();
    Interruptions();
    SupportAndStrafe();
    std::puts("PASS 15/20/24/30/60/90/120/144 Hz + uneven 4-80 ms, pause, handoff, invalid inputs, strafe, support, 7200 transformed intervals");
}
