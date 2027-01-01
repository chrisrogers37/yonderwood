#include "../Game/Yonderwood/Source/Yonderwood/RigidCarry.h"
#include "../Game/Yonderwood/Source/Yonderwood/PailPlacement.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>

using namespace Farm;

static void Near(double A,double B,double Epsilon=1.e-9)
{
    assert(std::isfinite(A)&&std::abs(A-B)<=Epsilon);
}

static double MaxReach=0.,MaxWaterError=0.,FloorGap=100.,RimGap=100.,WallGap=100.;
static int Transfers=0;

// Compare against the original visible water path in CanMotion, in the frame
// of the staves. Test both the direction and magnitude of the clamped normal.
static void CheckSurface(const RigidCarry& Pose,double Water,double X,double Y,double Z)
{
    const auto Disk=Pose.Surface(X,Y,Z,Water);
    const double Height=3.+23.*Water;
    const double Radius=13.+.12*Height;
    Near(Disk.Level,Height);
    Near(Disk.Radius,Radius/16.4);
    const double A=(X+.04*Pose.Weight.Bob)/std::max(.25,Z);
    const double B=(Y+.065*Pose.Weight.Swing)/std::max(.25,Z);
    const double Limit=std::min(Height-2.5,29.8-Height)/16.4;
    const double Length=std::hypot(A,B);
    const double Scale=Length>Limit?Limit/Length:1.;
    Near(Disk.SlopeX,A*Scale);
    Near(Disk.SlopeY,B*Scale);

    // Barn.cpp has a 20-sided tapered shell, a .2 cm thick disk and
    // small highlights inset from the edge. Bound the outer wall only.
    const double Slope=std::hypot(Disk.SlopeX,Disk.SlopeY);
    const double SinTilt=Slope/std::hypot(1.,Slope);
    const double Edge=Radius*SinTilt;
    const double Glint=std::hypot(7.,8.)*Disk.Radius*SinTilt+.25;
    const double Facet=std::cos(.15707963267948966);
    const double Wall=(14.+4.*Height/30.)*Facet/std::hypot(1.,4.*Facet/30.);
    FloorGap=std::min(FloorGap,Height-Edge-.2-2.);
    RimGap=std::min(RimGap,30.-Height-std::max(Edge,Glint));
    WallGap=std::min(WallGap,Wall-std::hypot(Radius,.2));
}

struct Inertia {double Stop,Turn;};

static Inertia PailWalk(int Hz,int Id,bool Loaded)
{
    CarryResponse State;
    PailPlacement Slots;
    BucketMotion Motion;
    const int Other=1-Id;
    const double Dt=1./Hz;
    double X=0.,Travel=0.,Yaw=0.;
    int Held=Id;
    if(Loaded)assert(Slots.Fill(Id));
    Motion.Pickup(0.);

    auto Frame=[&](int Tick,bool Walking){
        const double T=Tick*Dt;
        const bool Out=Motion.Busy(T);
        const int Home=Out?Motion.Home:Held;
        const bool Full=Held>=0&&Slots.Full[Held];
        const auto F=Motion.At(T,Full);
        assert(Home==Id);
        assert(!Slots.Full[Other]&&Slots.At[Other].Yard==Other);
        if(Walking){
            X+=328.*Dt;
            Travel+=(114.+.23*328.)*Dt;
        }
        const CarryResponse::Sample Current{T,X,0.,Yaw};
        const auto R=RigidCarry::At(State,Current,Travel,Home,F,true);
        const auto Before=State.Current();
        const auto Repeat=RigidCarry::At(State,Current,Travel,Home,F,true);
        Near(R.Weight.Swing,Repeat.Weight.Swing);
        Near(R.Weight.Bob,Repeat.Weight.Bob);
        Near(R.Weight.Side,Repeat.Weight.Side);
        Near(R.Forward,Repeat.Forward);
        Near(R.Right,Repeat.Right);
        Near(Before.Stride,State.Current().Stride);
        const auto Original=PailWeight::At(T,Travel,true,F.Lift,F.Water,F.Ground,F.Settle);
        Near(R.Weight.Load,Original.Load);
        Near(R.Weight.Rise,Original.Rise);
        if(F.Ground>=1.||F.Support>=1.||F.Dip>=1.){
            Near(R.Forward,0.);
            Near(R.Right,0.);
        }
        if(F.Water>.01)CheckSurface(R,F.Water,.2,-.3,.9327379053088815);
        if(!Motion.Active(T)){
            const auto& W=R.Weight;
            const double Reach=std::hypot(60.+1.6*W.Swing+R.Forward,
                26.+1.2*W.Side+R.Right,-8.6+.7*W.Bob+.36*std::sin(2.7*T)-W.Load);
            assert(Reach<89.);
            MaxReach=std::max(MaxReach,Reach);
        }
        return F;
    };

    for(int I=0;I<Hz;++I){
        auto F=Frame(I,I>Hz/2);
        Near(F.Water,Loaded?1.:0.);
    }
    // Stop in stride. Travel freezes but the gait fades instead of vanishing.
    double Peak=0.;
    for(int I=Hz;I<2*Hz;++I){
        Frame(I,false);
        Peak=std::max(Peak,State.Current().Forward);
        if(I==Hz)assert(State.Current().Stride>0.);
    }
    assert(State.Current().Stride<1.e-10);
    for(int I=2*Hz;I<3*Hz;++I){
        Yaw+=180.*Dt;
        Frame(I,false);
    }
    const double Turn=-State.Current().Right;
    assert(Turn>.95);

    assert(Slots.RestAtWell(Id));
    Motion.Return(3.,Slots.Full[Id],Id);
    Held=-1;
    int Landings=0;
    for(int I=3*Hz;Motion.Active(I*Dt);++I){
        const auto F=Frame(I,true);
        Near(F.Water,Loaded?1.:0.);
        if(F.Ground==1.&&!Landings)++Landings;
        if(Landings)assert(F.Ground==1.);
    }
    assert(Landings==1&&Slots.Occupant(-1)==Id&&Slots.Full[Id]==Loaded);
    assert(!Slots.RestAtWell(Other));
    State.Reset();
    Held=Id;
    Motion.Pickup(4.);
    for(int I=4*Hz;I<5*Hz;++I){
        const auto F=Frame(I,false);
        Near(F.Water,Loaded?1.:0.);
        assert(Slots.Occupant(Held)<0);
    }
    if(!Loaded){
        assert(Slots.Fill(Held));
        Motion.Draw(5.);
    }
    double Last=0.;
    for(int I=5*Hz;I<6*Hz;++I){
        const auto F=Frame(I,true);
        assert(F.Water>=Last&&F.Water<=1.);
        Last=F.Water;
    }
    assert(Last==1.&&Slots.Empty(Held)&&!Slots.Empty(Held));
    Slots.Place(Held,Other,0.,-140.);
    Motion.Pour(6.,Other,Held);
    Held=-1;
    double Water=1.;
    bool Planted=false;
    for(int I=6*Hz;Motion.Active(I*Dt);++I){
        const double T=I*Dt;
        const auto F=Frame(I,true);
        assert(F.Water<=Water&&F.Water>=0.);
        Water=F.Water;
        const double Arrived=Motion.Fill(T);
        assert(Water+Arrived<=1.+1.e-12);
        const double AtLip=Motion.At(std::max(6.,T-BucketMotion::Flight),false).Water;
        const double Error=std::abs(AtLip+Arrived-1.);
        MaxWaterError=std::max(MaxWaterError,Error);
        assert(Error<1.e-12);
        if(Planted)assert(F.Ground==1.);
        if(F.Ground==1.){Planted=true;assert(Arrived==1.&&Water==0.);}
    }
    assert(Planted&&!Slots.Full[Id]&&Slots.At[Id].Yard==Other);
    ++Transfers;
    return {Peak,Turn};
}

// Approach and leave the fully dipped / assisted interval while walking.
// Check both sides of the endpoint, including the final fractional interval.
static void ConstraintEdges()
{
    for(bool Pour:{false,true}){
        CarryResponse S;
        BucketMotion Motion;
        if(Pour)Motion.Pour(1.,1,0);
        else Motion.Draw(1.);
        for(int I=0;I<=1500;++I){
            const double T=I*.001;
            const auto F=Motion.At(T,true);
            const auto R=RigidCarry::At(S,{T,328.*T,0.,0.},189.44*T,0,F,true);
            const double Free=(1.-F.Dip)*(1.-F.Support);
            const double Gait=std::hypot(R.Weight.Swing,R.Weight.Side);
            if(Gait>Free+1.e-10||std::abs(R.Weight.Bob)>Free+1.e-10){
                std::fprintf(stderr,"Constraint at %.3f s left gait %.6f above %.6f\n",T,Gait,Free);
                std::exit(1);
            }
            if(Free<.0005){
                assert(std::abs(R.Forward)<.0041&&std::abs(R.Right)<.0014);
            }
        }
    }
}

static void Ownership()
{
    CarryResponse State;
    const CarryResponse::Sample A{1.,0.,0.,0.},B{1.05,12.,0.,16.},C{1.1,16.,0.,52.};
    State.Advance(3,A,{.45,1.});
    State.Advance(3,B,{.45,1.});
    const double Cloth=State.Current().Right;
    assert(Cloth<0.);
    RigidCarry::At(State,B,0.,-1,{},false);
    Near(State.Current().Right,Cloth);
    Near(RigidCarry::At(State,B,0.,0,{},true).Right,0.);
    assert(RigidCarry::At(State,C,0.,0,{},true).Right<0.);
    Near(RigidCarry::At(State,C,0.,1,{},true).Right,0.);
    assert(RigidCarry::At(State,{1.15,16.,0.,0.},0.,1,{},true).Right>0.);
    RigidCarry::At(State,C,0.,1,{},false);
    Near(State.Current().Right,0.);
}

int main()
{
    Ownership();
    ConstraintEdges();
    for(int Hz:{15,20,24,30,60,90,120,144})
        for(int Id:{0,1}){
            const auto Light=PailWalk(Hz,Id,false);
            const auto Heavy=PailWalk(Hz,Id,true);
            assert(Light.Stop>.4&&Heavy.Stop>Light.Stop+1.);
            assert(Heavy.Turn>Light.Turn+1.);
            if(Hz==60&&Id==0)std::printf("60 Hz empty/full stop %.3f/%.3f, turn %.3f/%.3f cm\n",
                                        Light.Stop,Heavy.Stop,Light.Turn,Heavy.Turn);
        }
    // Sweep from the visibility threshold to the full rim. A nearly
    // horizontal up vector forces the largest permitted tilt at every fill.
    for(int I=10;I<=1000;++I){
        const double Water=.001*I;
        CheckSurface({},Water,0.,0.,1.);
        CheckSurface({},Water,-.6,.8,0.);
        CheckSurface({},Water,.8,0.,-.6);
    }
    assert(FloorGap>.43&&RimGap>.35&&WallGap>.74);
    std::printf("%d well return/retake/pour paths. Max free reach %.3f cm, phase error %.3g, "
                "floor/rim/outer wall margins %.3f/%.3f/%.3f cm\n",
                Transfers,MaxReach,MaxWaterError,FloorGap,RimGap,WallGap);
}
