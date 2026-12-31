#pragma once
#include <algorithm>
#include <cmath>

namespace Farm::HandleGrip
{
inline constexpr double Radius=1.5;
template<class V> V Anchor(double Side=1.){return {3.65,-3.1*Side,0.};}

template<class V> struct Pose { V Palm,Forward,Back; };

// Forward and Back are local X and Y. The row of curled fingers follows Z.
// Mirror the offset as well as the hand mesh to keep both palms on the bar.
template<class V> Pose<V> Place(V Pad,V Forward,V Across,double Side=1.)
{
    const V Back=(Across-Forward*(Forward|Across)).GetSafeNormal();
    const V At=Anchor<V>(Side);
    return {Pad-Forward*At.X-Back*At.Y,Forward,Back};
}

// Pad and the bar axis are in eye space. At arm's length, keep
// the fingers parallel to the wood. For a distant prop, slide the direction
// along the sight ray until the row lies across the arm (same screen line).
template<class V> Pose<V> Align(V Pad,V Axis,V Rest,double Side,double Projection,
                                bool Directed=false,bool UprightGrip=false)
{
    const V Reach=Pad-V{-12.,41.*Side,-53.};
    // Keep the guide in front of the elbow even when looking straight down.
    const V Arm=V{std::max(40.,Reach.X),Reach.Y,Reach.Z}.GetSafeNormal();
    const V Neutral=(Rest-Arm*(Rest|Arm)).GetSafeNormal();
    const V Bar=Axis.GetSafeNormal();
    const V Sight=Pad.GetSafeNormal();
    const V Projected=((Sight^Bar)^Arm)*std::clamp(Sight.X/.45,0.,1.);
    // Keep the screen line until late in a lift, then settle onto the bar.
    const V Aim=Bar+(Projected-Bar)*(Projection*(2.-Projection));
    // A high side pour can turn the bar nearly along the forearm. Let
    // depth give way gradually before the wrist would have to fold back.
    const double Bend=std::clamp((std::abs(Arm|Aim)-.42)/.33,0.,1.);
    const double Yield=Bend*Bend*(3.-2.*Bend);
    // The upright can stays in hand. Keep a share of its real axis in
    // the tilted grip instead of straightening the wrist completely.
    // Weight by the shaft across the arm and its projected length. This
    // fades out along the forearm or end-on, preserving the screen line.
    const V Support=UprightGrip?Projected+Bar*((Arm^Bar).Size()*Projected.Size()):Projected;
    const V Row=Aim+(Support-Aim)*Yield;

    // Rungs and can handles have interchangeable ends. The yard motion
    // chooses a bail end at pickup. Follow it through an upright turn, but
    // fade to the relaxed hand for end-on or backwards views.
    const double Facing=Row|Neutral;
    const double Match=Directed?(Arm^Row).Size()+std::min(0.,Facing):Facing;
    const double T=std::clamp((std::abs(Match)-.04)/(Directed?.46:.26),0.,1.);
    const double Fit=T*T*(3.-2.*T);
    const V Along=(Neutral*(1.-Fit)+Row*(Match<0.?-Fit:Fit)).GetSafeNormal();
    const V Forward=(Arm-Along*(Arm|Along)).GetSafeNormal();
    return Place(Pad,Forward,Forward^Along,Side);
}

template<class V> Pose<V> Solve(V Pad,V Axis,double Side=1.)
{
    return Align(Pad,Axis,V{0.,Side,0.},Side,0.);
}

template<class V> Pose<V> Pail(V Pad,V Axis,double Ground)
{
    return Align(Pad,Axis,V{0.,1.,0.},1.,Ground,true);
}

template<class V> Pose<V> Upright(V Pad,V Axis)
{
    return Align(Pad,Axis,V{0.,0.,-1.},1.,0.,false,true);
}
}
