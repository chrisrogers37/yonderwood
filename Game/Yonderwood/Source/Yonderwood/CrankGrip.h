#pragma once
#include "HandleGrip.h"
#include <algorithm>

namespace Farm::CrankGrip
{
template<class V> struct Pose
{
    V Palm,Forward,Back;
    double Reach,Curl,Load;
};

// Eye space, with the pin and its axis taken from the moving windlass.
template<class V> Pose<V> Solve(double Age,bool FromPositiveY,V Pin,V Axis)
{
    auto Ease=[](double A,double B,double T){
        const double U=std::clamp((T-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    };
    const V Sight=Pin.GetSafeNormal();
    const double View=Ease(12.,36.,Pin.X)*Ease(.56,.86,Sight.X);
    const double Reach=Ease(0.,.2,Age)*(1.-Ease(.53,.8,Age))*View;
    const double Release=Ease(.46,.65,Age);
    const double Curl=Ease(.11,.24,Age)*(1.-Release*Release)*View;
    const double Load=.56*Curl*Ease(.2,.36,Age)*(1.-Ease(.45,.57,Age));

    // Bring the open hand up from below, then ease it back under the
    // picture when the player looks away. Only shorten along the pin ray.
    const V Rest{39.,26.,-48.};
    const V Pad=Rest+(Pin.GetClampedToMaxSize(67.)-Rest)*Reach;
    // Start in line with the dropped elbow. Let the wrist extend a little
    // towards the shoulder as it takes the weight.
    const V Guide{-12.,41.-17.*Reach,-53.+22.*Reach};
    const V Forward=(Pad-Guide).GetSafeNormal();
    // Cross the arm direction with the normal of the eye/pin plane so the
    // finger row lies in that plane. This keeps the grip aligned in projection
    // while letting the knuckles follow the arm. Ease upright when looking
    // end-on, where the shaft has no reliable screen direction.
    const V Up{0.,0.,1.};
    const V Normal=(Sight^Axis)*(FromPositiveY?1.:-1.);
    const V Across=Up+(Normal-Up)*(Reach*Ease(.08,.42,Normal.Z));
    const auto Hand=HandleGrip::Place(Pad,Forward,Across);
    return {Hand.Palm,Hand.Forward,Hand.Back,Reach,Curl,Load};
}
}
