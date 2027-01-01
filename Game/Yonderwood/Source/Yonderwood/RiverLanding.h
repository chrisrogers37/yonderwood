#pragma once
#include "RiverPassage.h"
#include <algorithm>
#include <cmath>

namespace Farm::River
{
// One grounded press in the catchment. Keep the takeoff velocity even for a
// vertical hop or a jump along the bank. Otherwise late steering could hit
// the deep-water cutoff in midair. Discard this plan with feet on transport.
struct Flight
{
    bool Deep = false, Active = false;
    Reject Why = Reject::None;
    int Segments = 0, Completed = 0;
    Footing::Event Touchdown{};
    Footing::XY Velocity{};
    double Pace = 0., Step = 0., FinalStep = 0., Credit = 0.;
};

namespace LandingDetail
{
template<class World>
Segment Move(const Flight& Plan, Footing::State& Feet, double Dt, bool First, bool Held, const World& Scene)
{
    const Footing::XY To{Feet.At.X + Plan.Velocity.X * Dt, Feet.At.Y + Plan.Velocity.Y * Dt};
    return Advance(Feet, To, Dt, Plan.Pace, First || Held, First, true, Scene);
}
}

// Static corridor only. Keep one partition through preview and play, even
// when sprint speed changes, inputs reverse, or a frame spans multiple ticks.
template<class World>
Flight Preflight(Footing::State Feet, Footing::XY Velocity, double Pace, const World& Scene)
{
    Flight Plan;
    Plan.Velocity = Velocity;
    Plan.Pace = Pace;
    const double Speed = std::hypot(Velocity.X, Velocity.Y);
    if (Feet.Airborne || Feet.JumpHeld || !std::isfinite(Speed) || !(Pace > 0.) || !std::isfinite(Pace))
    {
        Plan.Why = Reject::Support;
        return Plan;
    }
    Plan.Step = Speed > 0. ? std::min(1. / 120., 7. / Speed) : 1. / 120.;
    const double StartDepth = Scene.Depth(Feet.At);
    // At default sprint, two seconds of path budget vs ~0.66 s level flight.
    for (int I = 0; I < 240; ++I)
    {
        const auto Before = Feet;
        auto Part = LandingDetail::Move(Plan, Feet, Plan.Step, I == 0, true, Scene);
        Plan.Deep |= Part.Deep;
        if (Part.Why != Reject::None)
        {
            Plan.Why = Part.Why;
            return Plan;
        }
        ++Plan.Segments;
        if (Feet.Airborne) continue;

        // 03 can land partway through a segment. Keep the grounded remainder
        // for normal input. A tiny margin preserves the downward crossing.
        for (int J = 0; J < Part.Motion.Count; ++J)
            if (Part.Motion.Events[J].Type == Footing::Kind::Landing)
                Plan.Touchdown = Part.Motion.Events[J];
        // Require firm banks only when actually clearing deep water.
        // Ordinary hops can still land on a supported wading shelf.
        if (Plan.Touchdown.Type != Footing::Kind::Landing ||
            (Plan.Deep && (!(StartDepth <= 3.) || !(Scene.Depth(Plan.Touchdown.At) <= 3.))))
        {
            Plan.Why = Reject::Landing;
            return Plan;
        }
        Plan.FinalStep = std::min(Plan.Step, Plan.Touchdown.Time - Before.Time + 1.e-10);
        Feet = Before;
        Part = LandingDetail::Move(Plan, Feet, Plan.FinalStep, I == 0, true, Scene);
        if (Part.Why != Reject::None || Feet.Airborne || (Plan.Deep && !(Scene.Depth(Feet.At) <= 3.)))
        {
            Plan.Why = Part.Why != Reject::None ? Part.Why : Reject::Landing;
            return Plan;
        }
        Plan.Active = true;
        return Plan;
    }
    Plan.Why = Reject::Landing;
    return Plan;
}

// Return active seconds still available for ordinary travel. Pause supplies
// zero. The caller must keep the same feet and static world until touchdown.
template<class World, class Emit>
double Fly(Flight& Plan, Footing::State& Feet, double Dt, bool Held, const World& Scene, Emit Receive)
{
    if (!(Dt > 0.) || !std::isfinite(Dt)) return 0.;
    if (!Plan.Active) return Dt;
    Plan.Credit += Dt;
    while (Plan.Completed < Plan.Segments)
    {
        const double Slice = Plan.Completed + 1 == Plan.Segments ? Plan.FinalStep : Plan.Step;
        if (Plan.Credit < Slice) return 0.;
        const auto Part = LandingDetail::Move(Plan, Feet, Slice, Plan.Completed == 0, Held, Scene);
        if (Part.Why != Reject::None)
        {
            // A changed scene invalidates the preview. Never bypass a sweep.
            Plan.Why = Part.Why;
            break;
        }
        Plan.Credit -= Slice;
        ++Plan.Completed;
        Receive(Part);
    }
    Plan.Active = false;
    const double Left = Plan.Credit;
    Plan.Credit = 0.;
    return Left;
}
} // namespace Farm::River
