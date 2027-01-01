#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

// World centimeters and active seconds. The caller still owns XY collision,
// movement speed, action bindings, pause, and special modes such as ladders.
namespace Farm::Footing
{
struct XY { double X, Y; };
struct Support { double Z; int Region, Material; };
enum class Kind { Takeoff, Landing, Step };
struct Event
{
    Kind Type;
    XY At;
    Support Floor;
    double Time, VZ; // incoming world velocity on landing
    std::uint64_t Id;
};
struct Result
{
    bool Accepted = false;
    int Count = 0;
    std::array<Event, 2> Events{};
};

constexpr double Gravity = 930.;
constexpr double Launch = 306.;
constexpr double Turn = 6.283185307179586;

struct State
{
    XY At{};
    Support Floor{};
    double Z = 0., VZ = 0., Time = 0., Phase = 0., ViewZ = 0.;
    bool Airborne = false;
    std::uint64_t Sequence = 0;
    bool JumpHeld = false;
    double QuietUntil = 0., Weight = 0., ViewVelocity = 0.;

    double Wave() const
    {
        return std::sin(Turn * Phase) * Weight * Weight * (3. - 2. * Weight);
    }
};

inline State Spawn(XY At, Support Floor)
{
    State S;
    S.At = At;
    S.Floor = Floor;
    S.Z = S.ViewZ = Floor.Z;
    return S;
}

namespace Detail
{
inline double Distance(XY A, XY B) { return std::hypot(B.X - A.X, B.Y - A.Y); }
inline XY Along(XY A, XY B, double F)
{
    if (F <= 0.) return A;
    if (F >= 1.) return B;
    return {A.X + F * (B.X - A.X), A.Y + F * (B.Y - A.Y)};
}

// Critically damped response to continuous support. Translate with the part
// of a steep grade the filter cannot keep up with, or the entire jump arc.
// Discrete risers change S.Z between patches, so they still smooth in full.
inline void View(State& S, double Target, double Dt)
{
    if (Dt <= 1.e-10) return;
    constexpr double Rate = 34., Limit = 118.;
    const double Rise = Target - S.Z;
    const double Slope = S.Airborne ? 0. : std::clamp(Rise / Dt, -Limit, Limit);
    const double Base = S.ViewZ + (Rise - Slope * Dt);
    const double D = S.ViewZ - S.Z + 2. * Slope / Rate;
    const double C = S.ViewVelocity - Slope + Rate * D;
    const double E = std::exp(-Rate * Dt);
    const double Next = Target - 2. * Slope / Rate + (D + C * Dt) * E;
    const double V = Slope + (C - Rate * (D + C * Dt)) * E;
    S.ViewZ = Base + std::clamp(Next - Base, -Limit * Dt, Limit * Dt);
    S.ViewVelocity = std::clamp(V, -Limit, Limit);
}

inline void Land(State& S, Result& Out, XY Hit, Support Floor, double Dt)
{
    View(S, Floor.Z, Dt);
    S.Time += Dt;
    S.At = Hit;
    S.Floor = Floor;
    S.Z = Floor.Z;
    S.Weight = std::max(0., S.Weight - Dt / .16);
    Out.Events[Out.Count++] = {Kind::Landing, Hit, Floor, S.Time, S.VZ - Gravity * Dt, ++S.Sequence};
    S.VZ = 0.;
    S.Airborne = false;
    S.QuietUntil = S.Time + .25;
}

// One continuous support patch. At most one landing, then only grounded
// distance contributes to phase. Surfaces are sampled at the actual events.
template<class Sample>
bool Patch(State& S, Result& Out, XY To, Support End, double Dt, double Pace, const Sample& Ground,
           bool OpenEnd = false)
{
    if (std::abs(End.Z - S.Floor.Z) >= 26.) return false;
    const double Finish = S.Time + Dt;
    auto Foot = [&](double T) { return S.Z + T * (S.VZ - .5 * Gravity * T); };
    if (S.Airborne && Dt > 0.)
    {
        const double Z = Foot(Dt);
        const double Gap = Z - End.Z;
        const bool Closing = (S.VZ - Gravity * Dt) * Dt < End.Z - S.Floor.Z;
        double Bracket = Gap < 0. || (!OpenEnd && Gap == 0. && Closing) ? Dt : 0.;
        if (Bracket == 0. && (S.At.X != To.X || S.At.Y != To.Y))
        {
            // A short convex clearance curve can dip through a crest between
            // two positive endpoints. Probe the midpoint and the minimum of
            // the fitted quadratic. Verify any prediction on actual support.
            const Support Mid = Ground(Along(S.At, To, .5));
            if (!std::isfinite(Mid.Z) || Mid.Region != End.Region) return false;
            const double Start = S.Z - S.Floor.Z, Half = Foot(.5 * Dt) - Mid.Z;
            const double A = 2. * (Start + Gap - 2. * Half);
            // A tangential touch from positive clearance counts whether it
            // occurs inside a segment or exactly at the end of one.
            if (Half < 0. || (Half == 0. && Start > 0.)) Bracket = .5 * Dt;
            else if (A > 0.)
            {
                const double F = (A + Start - Gap) / (2. * A);
                if (0. < F && F < 1. && Start <= A * F * F)
                {
                    const Support Dip = Ground(Along(S.At, To, F));
                    if (!std::isfinite(Dip.Z) || Dip.Region != End.Region) return false;
                    if (Foot(F * Dt) <= Dip.Z) Bracket = F * Dt;
                }
            }
        }
        if (Bracket > 0.)
        {
            // Resolve the first downward crossing, including curved ramps.
            // Only a landing pays for root refinement. Do not bisect a riser.
            double Lo = 0., Hi = Bracket;
            for (int I = 0; I < 38; ++I)
            {
                const double T = .5 * (Lo + Hi);
                const Support Here = Ground(Along(S.At, To, T / Dt));
                if (!std::isfinite(Here.Z) || Here.Region != End.Region) return false;
                if (Foot(T) > Here.Z) Lo = T;
                else Hi = T;
            }
            if (Hi <= 1.e-10 && Out.Count && Out.Events[0].Type == Kind::Takeoff)
                return false; // no positive clearance on this launch path
            const XY Hit = Along(S.At, To, Hi / Dt);
            const Support Floor = Ground(Hit);
            if (!std::isfinite(Floor.Z) || Floor.Region != End.Region) return false;
            Land(S, Out, Hit, Floor, Hi);
            Dt -= Hi;
        }
        else
        {
            View(S, Z, Dt);
            S.Z = Z;
            S.VZ -= Gravity * Dt;
            S.Weight = std::max(0., S.Weight - Dt / .16);
        }
    }
    if (!S.Airborne)
    {
        const double Length = Distance(S.At, To);
        const double Delta = Length * std::min(1., (114. + .23 * Pace) / Pace) * .065 / Turn;
        const double Beat = std::floor(S.Phase + .25) + .75;
        if (Delta > 0. && Beat <= S.Phase + Delta)
        {
            const double F = std::clamp((Beat - S.Phase) / Delta, 0., 1.);
            const double Time = S.Time + F * Dt;
            if (Time >= S.QuietUntil)
            {
                const XY At = Along(S.At, To, F);
                const Support Floor = Ground(At);
                if (!std::isfinite(Floor.Z)) return false;
                Out.Events[Out.Count++] = {Kind::Step, At, Floor, Time, 0., ++S.Sequence};
            }
        }
        S.Phase += Delta;
        S.Weight = std::clamp(S.Weight + (Length > 0. ? Dt : -Dt) / .16, 0., 1.);
        View(S, End.Z, Dt);
        S.Z = End.Z;
    }
    S.Time = Finish;
    S.At = To;
    S.Floor = End;
    return true;
}
} // namespace Detail

// Attempt ONE collision-cleared linear substep. Split paths with multiple
// region boundaries or unresolved terrain features before calling. Continuous
// patches need a concave or quadratic clearance curve, or explicit subdivision
// at its minima. Ground must be stable for this interval.
// Use a distinct region for each side of a height discontinuity. Pass the
// active time (up to 80 ms), positive movement setting even at rest, and
// hold JumpDown constant across the frame. Allowed requires a fresh press.
// Failed candidates commit nothing. Retry the slide or a stationary interval.
template<class Sample>
Result TryMove(State& Live, XY To, double Dt, double Pace, bool JumpDown, bool Allowed, const Sample& Ground)
{
    const double Length = Detail::Distance(Live.At, To);
    if (!(Length <= 7.000001) || !(Dt >= 0. && Dt <= .08000001) ||
        !std::isfinite(Live.Floor.Z) || !std::isfinite(Live.Z)) return {};
    if (Dt == 0.) return {Length == 0., 0, {}};
    if (!(Pace > 0.) || !std::isfinite(Pace)) return {};
    const Support End = Ground(To);
    if (!std::isfinite(End.Z) || std::abs(End.Z - Live.Floor.Z) >= 26.) return {};

    State S = Live;
    Result Out;
    if (JumpDown && !S.JumpHeld && Allowed && !S.Airborne)
    {
        S.VZ = Launch;
        S.Airborne = true;
        Out.Events[Out.Count++] = {Kind::Takeoff, S.At, S.Floor, S.Time, S.VZ, ++S.Sequence};
    }
    S.JumpHeld = JumpDown;
    if (End.Region != S.Floor.Region)
    {
        // Bracket this patch and the next to sub-nanometer precision.
        // Never blend the heights across a discontinuity.
        double Lo = 0., Hi = 1.;
        for (int I = 0; I < 48; ++I)
        {
            const double F = (Lo + Hi) * .5;
            const Support Here = Ground(Detail::Along(S.At, To, F));
            if (!std::isfinite(Here.Z)) return {};
            if (Here.Region == S.Floor.Region) Lo = F;
            else if (Here.Region == End.Region) Hi = F;
            else return {}; // caller must split a multi-patch segment
        }
        const bool Flying = S.Airborne;
        // When To is on the seam, splitting off a sub-picosecond tail can
        // round a descending foot onto the old surface or leave it hovering.
        // Integrate the whole arc once. Only the sample at To owns the tie.
        const XY Before = Detail::Along(S.At, To, Lo);
        const XY Next = Detail::Along(S.At, To, Hi);
        const bool Endpoint = Flying && ((Next.X == To.X && Next.Y == To.Y) || 1. - Lo <= 1.e-12);
        const XY After = Endpoint ? To : Next;
        const Support Near = Ground(Before), Far = Ground(After);
        if (!std::isfinite(Near.Z) || !std::isfinite(Far.Z) || std::abs(Far.Z - Near.Z) >= 26.) return {};
        const double First = Endpoint ? Dt : Dt * Lo;
        if (!Detail::Patch(S, Out, Before, Near, First, Pace, Ground, Endpoint)) return {};
        // An upward face wins a simultaneous low-side touchdown. Only
        // contact strictly before the riser can become a supported step.
        if (Flying && !S.Airborne && Far.Z > Near.Z + 1.e-9 &&
            S.Time - Out.Events[Out.Count - 1].Time <= 1.e-12) return {};
        if (S.Airborne && S.Z < Far.Z) return {}; // impact with a vertical face
        if (Endpoint && S.Airborne && S.Z == Far.Z && S.VZ < 0.)
            Detail::Land(S, Out, After, Far, 0.);
        S.At = After;
        S.Floor = Far;
        if (!S.Airborne) S.Z = Far.Z;
        Dt -= First;
    }
    if (!Detail::Patch(S, Out, To, End, Dt, Pace, Ground)) return {};
    Out.Accepted = true;
    Live = S;
    return Out;
}
} // namespace Farm::Footing
