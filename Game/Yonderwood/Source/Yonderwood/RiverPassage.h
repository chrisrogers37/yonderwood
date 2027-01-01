#pragma once

#include "Footing.h"

namespace Farm::River
{
enum class Reject { None, Boundary, Wall, Headroom, Depth, Outside, Support, Landing, Clearance };
struct Segment
{
    Reject Why;
    Footing::Result Motion;
    bool Deep = false; // Any inspected depth above the wading limit, even on rejection.
};

// One <=7 cm interval on a static patch. Clear sweeps walls, gates and
// bounds independent of water. Subdivide at finer water or roof features.
// Only the local flight planner may authorize a deep crossing.
template<class World>
Segment Advance(Footing::State& feet, Footing::XY to, double dt, double pace,
                bool held, bool launch, bool crossing, const World& world)
{
    const Reject block = world.Clear(feet.At, to);
    if (block != Reject::None) return {block, {}};

    auto ground = [&](Footing::XY at) { return world.Ground(at); };
    auto next = feet;
    auto motion = Footing::TryMove(next, to, dt, pace, held, launch, ground);
    if (!motion.Accepted) return {Reject::Support, {}};

    bool deep = false;
    auto assess = [&](Footing::XY at, double floor, double z, bool flying) {
        const double depth = world.Depth(at);
        if (!std::isfinite(depth) || !std::isfinite(floor) || !std::isfinite(z))
            return Reject::Support;
        if (depth > 39.) deep = true;
        if (!(z <= world.Roof(at))) return Reject::Headroom;
        if (depth <= 39.) return Reject::None;
        if (!flying || !crossing) return Reject::Depth;
        if (!world.Gap(at)) return Reject::Outside;
        return z > floor + depth ? Reject::None : Reject::Clearance;
    };

    Reject why = assess(feet.At, feet.Floor.Z, feet.Z, feet.Airborne);
    if (why != Reject::None) return {why, {}, deep};

    // A touchdown can precede a dry endpoint. Inspect the actual contact
    // found by Footing, including a crest between two clear endpoints.
    double flight = feet.Airborne ? dt : 0.;
    double vz = feet.VZ;
    for (int i = 0; i < motion.Count; ++i)
    {
        const auto& event = motion.Events[i];
        if (event.Type == Footing::Kind::Takeoff)
        {
            flight = dt;
            vz = event.VZ;
        }
        if (event.Type == Footing::Kind::Landing)
        {
            flight = event.Time - feet.Time;
            why = assess(event.At, event.Floor.Z, event.Floor.Z, false);
            if (why == Reject::Depth) why = Reject::Landing;
            if (why != Reject::None) return {why, {}, deep};
        }
    }

    // Probe the same ballistic arc for clearance only. A low ceiling can
    // clip the apex even when both ends and the midpoint fit.
    auto probe = [&](double t) {
        const auto at = Footing::Detail::Along(feet.At, to, t / dt);
        const double floor = ground(at).Z;
        const bool flying = t < flight || (t == flight && next.Airborne);
        const double z = flying ? feet.Z + t * (vz - .5 * Footing::Gravity * t) : floor;
        return assess(at, floor, z, flying);
    };
    if (dt > 0.)
    {
        why = probe(.5 * dt);
        const double apex = vz / Footing::Gravity;
        if (why == Reject::None && apex > 0. && apex < flight) why = probe(apex);
    }
    if (why == Reject::None) why = assess(to, next.Floor.Z, next.Z, next.Airborne);
    if (why != Reject::None) return {why, {}, deep};
    feet = next;
    return {Reject::None, motion, deep};
}
} // namespace Farm::River
