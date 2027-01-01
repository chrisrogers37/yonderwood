#pragma once
#include "CarryResponse.h"
#include "BlanketFold.h"

// Project the carrier response onto a fold supported by both hands.
namespace Farm::SoftCarry
{
constexpr unsigned ClothKey=3; // pail 0 and 1 use keys 1 and 2
constexpr CarryResponse::Material Wool{.45,1.};

// A shelf return reverses the original reach without changing the action timer.
// ReturnedAt is the contact instant, not the start of the reach.
constexpr double Landing=.40;
inline bool Returning(double Time,double ReturnedAt)
{
    return ReturnedAt>=0.&&Time+Landing>=ReturnedAt&&Time<=ReturnedAt+.45+1.e-9;
}

inline double ReturnTouch(double Time,double ReturnedAt)
{
    const double Delta=Time-ReturnedAt;
    if(Delta<0.)return .47*std::clamp((Time+Landing-ReturnedAt)/Landing,0.,1.);
    return .47+.38*std::clamp(Delta/.45,0.,1.);
}

// End-on the grips overlap in projection but the shelf is still in view.
// Only the direction and depth of the centre govern its approach.
inline double ReturnWeight(double Front,double Depth)
{
    auto Ease=[](double Low,double High,double Value){
        const double T=std::clamp((Value-Low)/(High-Low),0.,1.);
        return T*T*(3.-2.*T);
    };
    return Ease(.45,.72,Front)*Ease(32.,55.,Depth);
}

// A fold at arm depth has the right outline but would draw through the shelf.
// Ease it out along its sightlines before contact, and back in on pickup.
// Return the projection from that visible surface to the short view arms.
inline double ArmProjection(double Touch,double Ratio,double Weight)
{
    const double T=std::clamp((Touch-.08)/.32,0.,1.);
    return 1./(1.+(1./Ratio-1.)*Weight*T*T*(3.-2.*T));
}

// Advance normally on a consumed tick. On the first visible sample after
// inspection, evaluate the current static lift with no gait history. A paused
// redraw is already visible and must leave the exact previous motion intact.
inline bool AdvanceFold(BlanketFold& Fold,double Active,bool Revealed,
                        double Touch,double Travel,bool Moving)
{
    if(Active>0.)return Fold.Advance(Active,Touch,Travel,Moving);
    if(!Revealed)return false;
    Fold={};
    Fold.Advance(1.,Touch,0.,false);
    return true;
}

// PoseSheep runs first. A held or outgoing pail delegates the tick to
// ShowBucketMotion, which knows its final visibility. An empty hold clears history.
inline double WoolStep(CarryResponse& State,CarryResponse::Sample Now,
                       bool HasPail,bool Holding,bool Parked)
{
    if(HasPail)return 0.;
    return State.Advance(Holding||Parked?ClothKey:0u,Now,Wool,Holding?1.:0.);
}

// The unit axes project the camera's forward and right into the fold's local
// frame. Supply the real rotation from the final fold transform, without scale.
struct FoldAxes
{
    double XForward,XRight,YForward,YRight;
};

struct Cloth
{
    double Forward,Right; // shift the carry transform before solving either hand
    double Across,Along;  // local deformation channels, clamped at the fold

    bool BendChanged(const Cloth& Last)const
    {
        return Across!=Last.Across||Along!=Last.Along;
    }

    BlanketFold::Bend Drape(const BlanketFold& Fold,double X,double Y)const
    {
        auto B=Fold.Drape(X,Y);
        const double U=X/BlanketFold::SupportX,V=(Y-BlanketFold::SupportY)/27.;
        const double Span=std::max(0.,1.-U*U);
        const double Drop=2.*Across*U+.85*Along*V;
        B.Drop+=Drop*Span*Span;
        B.Dx+=(2.*Across*Span*Span-4.*U*Span*Drop)/BlanketFold::SupportX;
        B.Dy+=.85*Along*Span*Span/27.;
        return B;
    }
};

inline Cloth FoldPose(const CarryResponse& State,double Draw,FoldAxes Basis)
{
    const auto P=State.Current();
    const double X=P.Forward/Wool.Gain(),Y=P.Right/(CarryResponse::SideRatio*Wool.Gain());
    Draw=std::clamp(Draw,0.,1.);
    // Emit one exact final zero so the mesh can stop updating at rest.
    auto Channel=[Draw](double V){
        const double Value=Draw*std::clamp(V,-1.,1.);
        return std::abs(Value)<1.e-5?0.:Value;
    };
    return {Draw*P.Forward,Draw*P.Right,
            Channel(Basis.XForward*X+Basis.XRight*Y),
            Channel(Basis.YForward*X+Basis.YRight*Y)};
}

// The authored shelf fold starts at Z=0. Compress its thickness once on
// contact, then recover without lifting the base or rewriting the rest mesh.
inline double ShelfThickness(double Time,double ReturnedAt)
{
    const double Age=Time-ReturnedAt;
    if(ReturnedAt<0.||Age<0.||Age>=.24)return 1.;
    const double T=Age/.24;
    return 1.-.075*(1.-T)*(1.-T)*(1.+2.*T);
}
}
