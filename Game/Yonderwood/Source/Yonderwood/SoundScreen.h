#pragma once

#include "BreezeResponse.h"
#include "PlaceFrame.h"
#include <algorithm>

namespace Farm::PlaceAudio
{
struct Screen
{
    Places::Frame Pose;
    Places::Vec Min, Max;

    bool Blocks(Places::Vec from, Places::Vec to) const { return Clip(from,to) >= 0.; }

    // Fraction of the listening ray inside this volume. A grazing touch
    // counts for visibility but passes almost all the sound.
    double Overlap(Places::Vec from, Places::Vec to) const
    {
        return std::max(0., Clip(from,to));
    }

private:
    double Clip(Places::Vec from, Places::Vec to) const
    {
        if (!Pose.Valid() || !Min.Valid() || !Max.Valid() || !from.Valid() || !to.Valid())
            return -1.;

        // Clip the finite segment to each local slab. Closed edges include
        // grazing contact, with a tiny allowance for world/local roundoff.
        const Places::Vec a = Pose.Local(from), b = Pose.Local(to);
        double enter = 0., leave = 1.;
        auto clip = [&](double start, double end, double low, double high)
        {
            if (low >= high) return false;
            constexpr double Margin = 1e-8; // cm
            low -= Margin;
            high += Margin;
            if (start == end) return low <= start && start <= high;
            double first = (low - start) / (end - start);
            double last = (high - start) / (end - start);
            if (first > last) std::swap(first, last);
            enter = std::max(enter, first);
            leave = std::min(leave, last);
            return enter <= leave;
        };
        if (!clip(a.X, b.X, Min.X, Max.X) || !clip(a.Y, b.Y, Min.Y, Max.Y)
            || !clip(a.Z, b.Z, Min.Z, Max.Z)) return -1.;
        return leave - enter;
    }
};

// Linear gain through the obstruction only. The mixer smooths changes over time.
inline double Transmission(bool blocked, double openness)
{
    return blocked ? .30 + .70 * BreezeResponse::Exposure(openness) : 1.;
}
}
