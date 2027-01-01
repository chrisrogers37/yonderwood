#pragma once
#include "BucketMotion.h"
#include "CarryResponse.h"
#include "PailWeight.h"

namespace Farm
{
struct RigidCarry
{
    PailWeight Weight;
    double Forward,Right; // cm added once to the rod before solving both hands

    // During an outgoing transfer the motion still owns its original pail.
    // When neither pail owns this tick, leave any cloth response intact.
    static RigidCarry At(CarryResponse& State,CarryResponse::Sample Now,double Travel,
                         int Home,const BucketMotion::Frame& F,bool Available)
    {
        if(Home<0)return {};
        if(Home>1||!Available){State.Reset();return {};}
        const double Unassisted=(1.-F.Support)*(1.-F.Dip);
        State.Advance(1u+unsigned(Home),Now,{F.Water,0.},(1.-F.Ground)*Unassisted);
        const auto P=State.Current();
        auto W=PailWeight::At(Now.Time,Travel,true,F.Lift,F.Water,F.Ground,F.Settle);
        // Stride eases out as movement stops. Keep the existing phase,
        // pickup arc, ground and lift envelopes and the loaded grip height.
        const double Gait=P.Stride*Unassisted;
        W.Swing*=Gait;
        W.Side*=Gait;
        W.Bob*=Gait;
        return {W,P.Forward,P.Right};
    }

    struct WaterPlane
    {
        double Level,Radius; // local cm and radial mesh scale
        double SlopeX,SlopeY;
    };

    // World up in the final stave frame. The water follows the same gait
    // as the bail, with tilt limited by the nearer of the floor and rim.
    WaterPlane Surface(double X,double Y,double Z,double Water)const
    {
        constexpr double MeshRadius=16.4;
        const double Level=3.+23.*Water;
        const double Limit=std::min(Level-2.5,29.8-Level)/MeshRadius;
        X+=.04*Weight.Bob;
        Y+=.065*Weight.Swing;
        const double Divisor=std::max(std::max(.25,Z),std::hypot(X,Y)/Limit);
        return {Level,(13.+.12*Level)/MeshRadius,X/Divisor,Y/Divisor};
    }
};
}
