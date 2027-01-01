#pragma once

#include <cmath>

namespace Farm::Places
{
// Centimeters, Z up. Bound both authored and transformed points in the pilot.
struct Vec
{
    double X = 0, Y = 0, Z = 0;

    bool Valid() const
    {
        constexpr double Limit = 1'000'000;
        return std::abs(X) <= Limit && std::abs(Y) <= Limit && std::abs(Z) <= Limit;
    }
};

// Unreal yaw in degrees. A positive quarter turn sends +X to +Y.
struct Frame
{
    Vec Origin{};
    double Yaw = 0;

    bool Valid() const { return Origin.Valid() && std::abs(Yaw) <= 360; }

    Vec World(Vec local) const
    {
        const Vec delta = Rotate(local, Yaw);
        return {Origin.X + delta.X, Origin.Y + delta.Y, Origin.Z + delta.Z};
    }

    Vec Local(Vec world) const
    {
        return Rotate({world.X - Origin.X, world.Y - Origin.Y, world.Z - Origin.Z}, -Yaw);
    }

    // Leave the composed angle unwrapped for callers interpolating across zero.
    double Heading(double localYaw) const { return Yaw + localYaw; }

    // A contact or standing point starts in the object's own axes.
    Vec ObjectPoint(Vec at, double localYaw, Vec offset) const
    {
        return World(Frame{at, localYaw}.World(offset));
    }

    // Ignore probe altitude. Sample the place's local height field at local XY.
    template<class Sample>
    double TerrainZ(Vec world, Sample sample) const
    {
        const Vec local = Local(world);
        return Origin.Z + sample(local.X, local.Y);
    }

private:
    static Vec Rotate(Vec point, double degrees)
    {
        constexpr double RadiansPerDegree = 3.14159265358979323846 / 180;
        const double c = std::cos(degrees * RadiansPerDegree);
        const double s = std::sin(degrees * RadiansPerDegree);
        return {c * point.X - s * point.Y, s * point.X + c * point.Y, point.Z};
    }
};
}
