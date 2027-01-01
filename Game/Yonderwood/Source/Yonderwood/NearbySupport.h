#pragma once

#include "Footing.h"
#include "NearbyIndex.h"
#include "PlaceFrame.h"
#include <algorithm>
#include <cmath>
#include <optional>

namespace Farm::Nearby
{
struct Surface
{
    Footing::Support Floor;
    double Depth;
};

// One rectangular plane in place-local centimeters. Give each side of a
// step its own region. Higher priority wins overlaps (e.g. timber over bed).
struct Patch
{
    Places::Frame Pose;
    Box Local;
    double Z, SlopeX, SlopeY; // height at local origin and rise per cm
    int Region, Material, Priority;
    std::optional<double> WaterZ{};

    // Keep closed seams closed through a yaw round trip. The world box must
    // include this margin on both local axes, even at a diagonal.
    static constexpr double Margin = 1.e-7;

    Box WorldBounds() const
    {
        const Places::Vec Corner = Pose.World({Local.MinX, Local.MinY, 0.});
        Box Bounds{Corner.X, Corner.Y, Corner.X, Corner.Y};
        for (double X : {Local.MinX, Local.MaxX})
        {
            for (double Y : {Local.MinY, Local.MaxY})
            {
                const Places::Vec P = Pose.World({X, Y, 0.});
                Bounds.MinX = std::min(Bounds.MinX, P.X);
                Bounds.MinY = std::min(Bounds.MinY, P.Y);
                Bounds.MaxX = std::max(Bounds.MaxX, P.X);
                Bounds.MaxY = std::max(Bounds.MaxY, P.Y);
            }
        }
        return {Bounds.MinX - 2.*Margin, Bounds.MinY - 2.*Margin,
                Bounds.MaxX + 2.*Margin, Bounds.MaxY + 2.*Margin};
    }

    std::optional<Surface> Sample(double WorldX, double WorldY) const
    {
        const Places::Vec P = Pose.Local({WorldX, WorldY, Pose.Origin.Z});
        if (!(Local.MinX - Margin <= P.X && P.X <= Local.MaxX + Margin &&
              Local.MinY - Margin <= P.Y && P.Y <= Local.MaxY + Margin)) return std::nullopt;

        const double Height = Z + P.X*SlopeX + P.Y*SlopeY;
        const double WorldZ = Pose.Origin.Z + Height;
        if (!std::isfinite(WorldZ) || (WaterZ && !std::isfinite(*WaterZ))) return std::nullopt;
        const double Depth = WaterZ ? std::max(0., *WaterZ - Height) : 0.;
        return Surface{{WorldZ, Region, Material}, Depth};
    }
};
}
