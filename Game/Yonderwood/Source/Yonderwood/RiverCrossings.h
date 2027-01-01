#pragma once

#include "PlaceDefinition.h"
#include "RiverLanding.h"
#include "RiverSite.h"

namespace Farm::River
{
// Rehearsal uses the same stable vocabulary as the place registry. These are
// stream crossings, not additions to the trail order that seeds vegetation.
inline std::string RouteAt(Footing::XY At)
{
    if (NearCrossings(At.X, At.Y))
    {
        if (std::abs(At.Y - FordY) <= LaneRadius) return Places::Join("valley.stream", "ford");
        if (std::abs(At.Y - GapY) <= LaneRadius) return Places::Join("valley.stream", "gap");
    }
    return {};
}

inline const char* Reason(Reject Why)
{
    switch (Why)
    {
        case Reject::None: return "";
        case Reject::Boundary: return "boundary";
        case Reject::Wall: return "wall";
        case Reject::Headroom: return "headroom";
        case Reject::Depth: return "depth";
        case Reject::Outside: return "outside";
        case Reject::Support: return "support";
        case Reject::Landing: return "landing";
        case Reject::Clearance: return "clearance";
    }
    return "unknown";
}

// Owned by the same player as Feet. Reset together on transport. A preview
// never emits sound, changes the held object, or increments these counters.
struct Traversal
{
    Flight Plan;
    Reject Last = Reject::None;
    std::uint64_t Accepted = 0;
    double Takeoff = 0., Airtime = 0., LandingDepth = 0.;

    template<class World, class Emit>
    void Record(const Segment& Part, const World& Scene, Emit Receive)
    {
        if (Part.Why != Reject::None)
        {
            // A slide or continued push must not hide a refused launch.
            if (Last == Reject::None) Last = Part.Why;
            return;
        }
        ++Accepted;
        for (int I = 0; I < Part.Motion.Count; ++I)
        {
            const auto& E = Part.Motion.Events[I];
            if (E.Type == Footing::Kind::Takeoff) Takeoff = E.Time;
            if (E.Type == Footing::Kind::Landing)
            {
                Airtime = E.Time - Takeoff;
                LandingDepth = Scene.Depth(E.At);
            }
            Receive(E);
        }
    }

    // Look ahead only on a fresh launch. Retain ordinary grounded control
    // if the destination is unsafe. A cleared jump uses its launch velocity
    // until contact, independent of input, water below or a changed pace.
    template<class World, class Emit>
    double Begin(Footing::State& Feet, Footing::XY Velocity, double Pace, double Dt,
                 bool Held, bool& Launch, const World& Scene, Emit Receive)
    {
        if (!Plan.Active && Launch && !Feet.Airborne && Dt > 0.)
        {
            Last = Reject::None;
            Airtime = LandingDepth = 0.;
            Plan = Preflight(Feet, Velocity, Pace, Scene);
            Last = Plan.Why;
            Launch = false;
        }
        if (!Plan.Active) return Dt;
        Launch = false;
        return Fly(Plan, Feet, Dt, Held, Scene,
                   [&](const Segment& Part) { Record(Part, Scene, Receive); });
    }
};
}
