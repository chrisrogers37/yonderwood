#pragma once

#include "PlaceFrame.h"
#include <cmath>

namespace Farm::Nearby
{
struct Target
{
    Places::Frame Pose{}; // Hand spot. Approach from local -X.
    double Reach = 178, Cosine = .936;
};

struct Sight
{
    Places::Vec Eye{}, View{}, Pointer{}; // Unit directions, as in FirstWalk.
    bool Click = false;
};

// Rank before considering availability. A recovering bell still owns its hit.
inline double Rank(const Target& target, const Sight& sight)
{
    const Places::Vec spot = target.Pose.Origin;
    const Places::Vec ray{spot.X - sight.Eye.X, spot.Y - sight.Eye.Y, spot.Z - sight.Eye.Z};
    const double horizontal = ray.X * ray.X + ray.Y * ray.Y;
    if (std::sqrt(horizontal) > target.Reach) return 0;

    const Places::Vec local = target.Pose.Local(sight.Eye);
    // A quarter turn can move an exact open edge a few ulps into the yard.
    const double margin = target.Pose.Yaw == 0 ? 0 : 1e-9;
    if (local.X >= 7 - margin || local.Y <= -139 + margin || local.Y >= 154 - margin)
        return 0;

    const double squared = horizontal + ray.Z * ray.Z;
    if (squared < 1e-8) return 0; // FVector::GetSafeNormal
    const double inv = 1 / std::sqrt(squared);
    const Places::Vec aim = sight.Click ? sight.Pointer : sight.View;
    const double score = ray.X * inv * aim.X + ray.Y * inv * aim.Y + ray.Z * inv * aim.Z;
    return score >= target.Cosine ? score + (sight.Click ? 1 : 0) : 0;
}

// Clip only the eye-to-contact segment against a closed, centered local box.
// The caller supplies solid blockers, excluding the target's own geometry.
inline bool Occludes(Places::Vec eye, Places::Vec spot, const Places::Frame& pose,
                     Places::Vec halfSize)
{
    const Places::Vec a = pose.Local(eye), b = pose.Local(spot);
    double enter = 0, leave = 1;
    const auto clip = [&](double start, double end, double extent)
    {
        const double delta = end - start;
        if (delta == 0) return std::abs(start) <= extent;
        const double nearFace = delta > 0 ? -extent : extent;
        const double first = (nearFace - start) / delta;
        const double last = (-nearFace - start) / delta;
        if (first > enter) enter = first;
        if (last < leave) leave = last;
        return enter <= leave;
    };
    // Keep a vertical sightline on a rotated face inside the closed box.
    const double margin = pose.Yaw == 0 ? 0 : 1e-9;
    return clip(a.X, b.X, halfSize.X + margin) && clip(a.Y, b.Y, halfSize.Y + margin) &&
           clip(a.Z, b.Z, halfSize.Z);
}
}
