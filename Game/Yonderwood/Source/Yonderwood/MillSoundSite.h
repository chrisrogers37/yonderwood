#pragma once

#include "PlaceEmitters.h"
#include "SoundScreen.h"
#include "VillagePlans.h"

namespace Farm::PlaceAudio
{
// The painted sign and the bend of the creek are on the mill side of the
// crossing. Keep the sound off the bridge and out of the farm meadow.
inline double MillExposure(Places::Vec listener)
{
    const auto p = Village::MillFrame.Local(listener);
    // In this frame the deck ends at local X -911 and its north rail at
    // local Y -2169. Leave the deck silent before opening onto the path.
    const double beyond = BreezeResponse::Exposure(std::max(-p.X-911., p.Y+2169.)/55.);
    const double path = BreezeResponse::Exposure((p.Y+2169.)/490.);
    const double bank = BreezeResponse::Exposure((Village::Axle.X+660.-p.X)/600.);
    // A short opening in the trees at the sign. Let the softened beat
    // reach the turn without carrying across the bridge or down the road.
    const double turn = BreezeResponse::Exposure((p.Y+2520.)/190.)
                      * BreezeResponse::Exposure((-p.X-100.)/600.);
    const double west = BreezeResponse::Exposure((p.X+1500.)/400.);
    return beyond * west * bank * std::max(path, .85 * turn);
}

inline Screen Stone(const Village::Wall& wall)
{
    const auto c = wall.Center, s = wall.Size;
    return {Village::MillFrame, {c.X-s.X/2, c.Y-s.Y/2, c.Z-s.Z/2},
                                {c.X+s.X/2, c.Y+s.Y/2, c.Z+s.Z/2}};
}

struct Riverside
{
    Emitters Sources;
    bool Screened = false;
    double WheelDistance = 0.;

    bool Bind(Places::Vec bend)
    {
        // The village river already has an authored, curved shoreline. Enclose
        // both banks in the index and let the shoreline set the exact gain.
        return Sources.Bind("valley.mill", Village::MillFrame,
                            {"wheel", Kind::Wheel, Village::Axle, 1800., 5200.})
            && Sources.Bind("valley.glenoran", {bend, 0.},
                            {"bend", Kind::River, {}, 5400., 5700.});
    }

    Selection Listen(Places::Vec listener, double shoreline)
    {
        Screened = false;
        WheelDistance = 0.;
        return Sources.Select(listener, [&](const Signal& source)
        {
            if (source.Id == "valley.glenoran.bend") return source.Gain * shoreline;
            if (source.Id != "valley.mill.wheel") return source.Gain;
            WheelDistance = source.Distance;
            // The two building volumes have disjoint interiors. A ray from
            // the fork only grazes a corner. Two metres give the full cut.
            const double inside = Stone(Village::MillBase).Overlap(listener, source.Anchor)
                                + Stone(Village::AnnexWall).Overlap(listener, source.Anchor);
            Screened = inside > 0.;
            const double wall = Transmission(Screened, 1. - inside * source.Distance / 200.);
            return .52 * source.Gain * MillExposure(listener) * wall;
        });
    }
};
}
