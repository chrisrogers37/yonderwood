#pragma once

#include "ClimateCatalog.h"

namespace Farm::Climate
{
// Project the accepted position from the seam toward B, regardless of route owner.
inline double AcrossWeight(double signedCm)
{
    constexpr double halfWidth = 260.;
    if (!(signedCm > -halfWidth)) return 0.; // Includes NaN.
    if (signedCm >= halfWidth) return 1.;
    const double t = (signedCm + halfWidth) / (2. * halfWidth);
    return t * t * (3. - 2. * t);
}

// Blend presentation only. Both samples belong to the same world instant.
inline Environment AcrossBlend(const Environment& a, const Environment& b, double weight)
{
    if (!(weight > 0.)) return a;
    if (weight >= 1.) return b;
    const auto mix = [weight](double from, double to) { return from + (to - from) * weight; };
    return {mix(a.Cloud, b.Cloud), mix(a.Precipitation, b.Precipitation),
            mix(a.Mist, b.Mist), mix(a.Wind, b.Wind)};
}
}
