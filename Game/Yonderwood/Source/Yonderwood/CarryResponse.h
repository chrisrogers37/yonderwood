#pragma once
#include <algorithm>
#include <cmath>

namespace Farm
{
// One instance per carrier. Sample the resolved position once per active tick.
// No gameplay state, gameplay clock advancement or per-prop history lives here.
class CarryResponse
{
public:
    static constexpr double SideRatio=.65;

    struct Sample
    {
        double Time;       // active seconds, unchanged on pause
        double X,Y;        // world centimetres after movement and collision
        double Heading;    // degrees, positive toward the carrier's right
    };

    struct Material
    {
        double Load,Softness; // fractions. Load can vary during draw and pour.
        double Gain()const{return 1.6+2.4*std::clamp(Load,0.,1.);}
        double Lag()const{return .105+.145*std::clamp(Load,0.,1.)+.115*std::clamp(Softness,0.,1.);}
    };

    struct Pose
    {
        double Forward=0.,Right=0.; // cm in the carrier frame
        double Stride=0.;          // smoothed gait amplitude, before the prop's envelope
    };

    Pose Current()const{return Output;}
    void Reset(){*this=CarryResponse{};}

    // Key must identify a continuous hold. Use zero on loss of ownership or
    // visibility, also during pause. Freedom is zero on a planted contact.
    // Return the active interval consumed, so a dependent pose can use it too.
    double Advance(unsigned Key,Sample Now,Material M,double Freedom=1.)
    {
        if(!Key){Reset();return 0.;}
        if(Key==Owner&&Now.Time==Previous.Time)return 0.;
        if(!std::isfinite(Now.Time)||!std::isfinite(Now.X)||!std::isfinite(Now.Y)||
           !std::isfinite(Now.Heading)||!std::isfinite(M.Load)||!std::isfinite(M.Softness)||
           !std::isfinite(Freedom)){
            Reset();
            return 0.;
        }

        const double Dt=Now.Time-Previous.Time;
        const double X=Now.X-Previous.X,Y=Now.Y-Previous.Y;
        // The game caps an active tick at 80 ms. A gap, warp or new owner
        // seeds a fresh sample. Never turn that displacement into an impulse.
        if(Key!=Owner||Dt<=0.||Dt>.080001||std::hypot(X,Y)>800.*Dt){
            Reset();
            Owner=Key;
            Previous=Now;
            return 0.;
        }
        const double Yaw=std::remainder(Now.Heading,360.);
        const double Delta=std::remainder(Yaw-std::remainder(Previous.Heading,360.),360.);
        // A single half-turn has two equally short paths. Choose the positive
        // one consistently even when a replay adds a full revolution.
        const double Turn=std::abs(std::abs(Delta)-180.)<1.e-9?180.:Delta;
        Previous=Now;
        if(Freedom<=0.){
            Front={};
            Side={};
            Rotation=0.;
            Output={};
            return Dt;
        }

        constexpr double ReferenceSpeed=328., ReferenceTurn=180.;
        const double Radians=Yaw*.017453292519943295;
        const double C=std::cos(Radians),S=std::sin(Radians);
        const double U=Unit((C*X+S*Y)/(ReferenceSpeed*Dt));
        const double V=Unit((C*Y-S*X)/(ReferenceSpeed*Dt));
        // Exact exponential follow for a constant input over this interval.
        // Fast minus slow vanishes at steady speed and reverses on stopping.
        const double Lag=M.Lag();
        const double Fast=-std::expm1(-Dt/.035), Slow=-std::expm1(-Dt/Lag);
        Front.Follow(U,Fast,Slow);
        Side.Follow(V,Fast,Slow);
        Rotation+=(Unit(Turn/(ReferenceTurn*Dt))-Rotation)*(-std::expm1(-Dt/(.62*Lag)));
        const double Scale=M.Gain()*std::min(Freedom,1.);
        Output={Scale*(Front.Slow-Front.Fast),
                SideRatio*Scale*Unit(Side.Slow-Side.Fast-Rotation),
                std::min(1.,std::hypot(Front.Fast,Side.Fast))};
        return Dt;
    }

private:
    static double Unit(double Value){return std::clamp(Value,-1.,1.);}
    struct Axis
    {
        double Fast=0.,Slow=0.;
        void Follow(double Target,double A,double B)
        {
            Fast+=A*(Target-Fast);
            Slow+=B*(Target-Slow);
        }
    };
    unsigned Owner=0;
    Sample Previous{};
    Axis Front,Side;
    double Rotation=0.;
    Pose Output;
};
}
