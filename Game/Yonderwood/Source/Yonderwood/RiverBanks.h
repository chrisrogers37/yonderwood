#pragma once
#include "RiverSite.h"
#include <cstdint>

namespace Farm { struct Clay; }

namespace Farm::River
{
// Flow is opaque. Open only the shallow rows, keeping the existing
// animated traces above the bed. The creek mesh samples every 40 cm.
inline bool OpenWaterRow(double MidY)
{
    return std::abs(MidY - FordY) < LaneRadius;
}

// Scallop the two cut edges without folding an adjacent row. Pull each
// edge further in at the sides so the central gravel bar reads first.
inline double LipOffset(double X, double Y)
{
    const double Along = Y - FordY;
    if (OpenWaterRow(Y - 20.) == OpenWaterRow(Y + 20.)) return 0.;
    const double Across = (X - CenterX) / HalfWidth;
    const double Inset = std::clamp(26. * Across * Across, 0., 25.);
    return std::copysign(1., Along) * (8. - Inset) + 7. * std::sin(2.8 * Across + Along);
}

struct Pigment
{
    std::uint32_t Hex;
    double Weight;
};

inline Pigment BankTint(double X, double Y, double Depth)
{
    const double Across = std::abs(X - CenterX);
    const double Fade = std::clamp((310. - Across) / 85., 0., 1.);
    const double Ford = LaneWeight(Y - FordY);
    if (Ford > 0.)
    {
        // Cool the exposed wet bed. Match the two ends to the dark current.
        const double End = std::abs(Y - FordY);
        if (Depth > 0.)
            return {End >= 110. || Depth > 30. ? 0x32676bu : 0x65968au, Fade * Ford};
        return {0xc5ac80u, Fade * Ford * .85};
    }
    return {0x807871u, Fade * LaneWeight(Y - GapY) * .94};
}

void ShapeWater(Clay& Water, int Index);
void FordRipples(Clay& Water);
void Shingle(Clay& Litter);
}
