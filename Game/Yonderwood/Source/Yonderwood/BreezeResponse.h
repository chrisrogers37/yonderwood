#pragma once
#include "ValleyAir.h"
#include <algorithm>
#include <cmath>

namespace Farm::BreezeResponse
{
// Same world-space bend as ShowValleyBreeze. Cover and integrated Travel
// belong to the sky and currents. Neither is a local force. Pass the result
// of Read to both consumers. A malformed sample falls back to calm air.
struct Wind
{
    double Gust, Bend, X, Y;
};

inline Wind Read(const ValleyAir::Frame& Air)
{
    if(!std::isfinite(Air.Gust)||!std::isfinite(Air.Sway)||!std::isfinite(Air.Cross))return {};
    const double Gust=std::clamp(Air.Gust,0.,1.);
    const double Bend=3.8*Gust+7.6*std::clamp(Air.Sway,-1.,1.);
    const double Cross=std::clamp(Air.Cross,-1.,1.);
    return {Gust,Bend,Bend-1.2*Cross,.32*Bend+3.75*Cross};
}

// Open01 is this pair's measured hinge travel, 0 shut, 1 fully open.
// The moving hinge supplies the settling interval. No per-tick integration.
inline double Exposure(double Open01)
{
    if(!std::isfinite(Open01))return 0.;
    const double U=std::clamp(Open01,0.,1.);
    return U*U*(3.-2.*U);
}

struct Linen
{
    double LeftCm, RightCm;

    // Side follows the local shutter sign. Drop01 runs from rod to hem.
    double Drift(double Side,double Drop01) const
    {
        if(!std::isfinite(Drop01))return 0.;
        const double T=std::clamp(Drop01,0.,1.);
        return (Side<0.?LeftCm:RightCm)*T*T;
    }
};

inline Linen Curtain(const Wind& Air,double Open01,double YawDegrees)
{
    if(!std::isfinite(YawDegrees))return {};
    // Window-local +X runs across, +Y points indoors. A 15 cm reference
    // bounds either projection since |X| <= 12.6 and |Y| <= 7.398.
    const double Radians=YawDegrees*(3.14159265358979323846/180.);
    const double C=std::cos(Radians), S=std::sin(Radians);
    const double Across=(C*Air.X+S*Air.Y)/15.;
    const double Inward=(C*Air.Y-S*Air.X)/15.;
    const double Lift=15.*Exposure(Open01)*(.12+.88*Air.Gust);
    const double Mean=.8+.15*Inward;
    return {Lift*(Mean-.05*Across),Lift*(Mean+.05*Across)};
}

struct Ripple
{
    double Xcm, Ycm, WidthScale;
    static constexpr double LocalZcm=1.22; // .22 cm above the 2 cm slab
};

// Child of a world-aligned trough surface. The parent owns fill height.
inline Ripple Trough(const Wind& Air)
{
    return {.65*Air.X,.40*Air.Y,.32+.68*Air.Gust};
}
}
