#pragma once
#include "BreezeResponse.h"
#include <algorithm>
#include <cmath>

namespace Farm::Storm
{
// Air already includes weather strength. Exposure belongs to the object,
// independent of the camera. Apply it once, including the loose-edge flutter.
inline double ClothExposure(double Exposure)
{
    return std::isfinite(Exposure) ? std::clamp(Exposure,0.,1.) : 0.;
}

struct TipMotion
{
    double X,Y,Z;
};

// The shared closed panel falls 120 cm from its rod. Keep the original
// folds and apply 04's displacement in the local basis of the actual opening.
inline TipMotion LinenOffset(const BreezeResponse::Linen& Pair,double X,double Z)
{
    const double Drift=Pair.Drift(X,-Z/120.);
    return {std::copysign(.23*Drift,X),Drift,.17*Drift};
}

// In world cm. Use full exposure on the shared Wind material and put
// local shelter in the vertex alpha alongside the root-to-tip weight.
inline TipMotion TipOffset(const BreezeResponse::Wind& Wind,double Exposure)
{
    const double E=ClothExposure(Exposure);
    return {E*Wind.X,E*Wind.Y,E*(-.055*Wind.Bend)};
}

// Read the motion history at these active seconds, even before time zero.
// Keep the loose edge in phase with the delayed gust at the same pin.
inline double FlagTime(double Seconds,int Index,int Count)
{
    return Seconds-(Count-1-Index)*.115;
}

inline constexpr double AwningDelay=.48;

// Radians about the existing cord, rail and nail respectively.
inline double FlagAngle(const ValleyAir::Frame& Delayed,double LocalTime,int Index,double Exposure)
{
    const double Flick=std::sin(6.1*LocalTime+Index*1.7);
    return ClothExposure(Exposure)*(.13+.46*Delayed.Gust+.21*Delayed.Sway+(.022+.075*Delayed.Gust)*Flick);
}

inline double AwningAngle(const ValleyAir::Frame& Delayed,double Exposure)
{
    return ClothExposure(Exposure)*(.045+.26*Delayed.Gust+.115*Delayed.Sway+.08*Delayed.Cross);
}

inline double PaperAngle(const ValleyAir::Frame& Air,double Exposure)
{
    return ClothExposure(Exposure)*(.06+.13*Air.Gust+.05*Air.Sway);
}
}
