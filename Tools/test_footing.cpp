#include "../Game/Yonderwood/Source/Yonderwood/Footing.h"
#include <cassert>
#include <cstdio>
#include <limits>

namespace {
using namespace Farm::Footing;

void Crest()
{
    // Regression from independent review. A real launch on a ramp, then a
    // smooth crest in one 6 cm segment. Both endpoints are above the crest.
    auto ground = [](XY P) {
        const double U = (P.X - 3.) / 3.;
        return Support{P.X <= 0. ? (P.X + 104.96) * (50.254 / 104.96)
                                : 50.254 + .1 * (1. - U * U), 0, 5};
    };
    const XY Start{-104.96, 0.};
    State S = Spawn(Start, ground(Start));
    for (int I = 1; I <= 16; ++I) {
        const auto R = TryMove(S, {(I-16)*6.56, 0.}, .02, 328., true, true, ground);
        assert(R.Accepted && S.Airborne);
    }
    State Split = S;
    const auto Full = TryMove(S, {6., 0.}, 6./328., 328., true, true, ground);
    const auto First = TryMove(Split, {3., 0.}, 3./328., 328., true, true, ground);
    const auto Last = TryMove(Split, {6., 0.}, 3./328., 328., true, true, ground);
    assert(Full.Accepted && First.Accepted && Last.Accepted);
    assert(Full.Count == 1 && First.Count == 1 && Last.Count == 0);
    assert(Full.Events[0].Type == Kind::Landing && S.Sequence == 2);
    assert(std::abs(Full.Events[0].Time - First.Events[0].Time) < 1.e-10);
    assert(std::abs(S.Phase - Split.Phase) < 1.e-10);
    assert(!S.Airborne && !Split.Airborne && S.Z == Split.Z);
}

void FaceTie()
{
    auto ground = [](XY P) { return P.X < 0 ? Support{0., 1, 1} : Support{11., 2, 2}; };
    const XY Start{-2.5625, 0.};
    for (double Clearance : {-5.e-10, 0., 5.e-10}) {
        State S = Spawn(Start, ground(Start));
        S.Airborne = true;
        S.VZ = -128.;
        S.Z = S.ViewZ = 1. + 465./16384 + Clearance;
        const Result R = TryMove(S, {2.5625,0.}, 1./64, 328., false, true, ground);
        // The upward face owns the tie. Ground contact strictly before it
        // permits the normal walking step, otherwise try the slide instead.
        assert(R.Accepted == (Clearance < 0.));
        if (R.Accepted) {
            assert(R.Count == 1 && R.Events[0].At.X < 0. && S.Z == 11. && !S.Airborne);
        } else {
            assert(R.Count == 0 && S.Sequence == 0 && S.Time == 0. && S.At.X == Start.X);
        }
    }
}
void OffCenterCrest()
{
    // The midpoint and both endpoints clear the floor. The minimum gap is
    // at 1/4. Compare a real crossing with a 0.001 cm near miss.
    for (double Gap : {-.001, .001}) {
        const auto Ground = [Gap](XY P) {
            const double T = P.X / 328., D = P.X - 1.5;
            return Support{12. + 8.*T - 465.*T*T - (.04*D*D + Gap), 4, 2};
        };
        State S = Spawn({0.,0.}, Ground({0.,0.}));
        S.Airborne = true;
        S.VZ = 8.;
        S.Z = S.ViewZ = 12.;
        const auto R = TryMove(S, {6.,0.}, 6./328., 328., false, true, Ground);
        assert(R.Accepted && S.Airborne == (Gap > 0.));
        assert(R.Count == (Gap < 0. ? 1 : 0));
        if (R.Count) {
            assert(R.Events[0].Type == Kind::Landing);
            assert(std::abs(R.Events[0].At.X - (1.5 - std::sqrt(-Gap/.04))) < 1.e-8);
        }
    }
}

void Tangency()
{
    auto Ground = [](XY P) {
        const double T = P.X/328., D = T - 1./256.;
        return Support{12. + 8.*T - 465.*T*T - 64.*D*D, 1, 2};
    };
    State Full = Spawn({0.,0.}, Ground({}));
    Full.Airborne = true;
    Full.VZ = 8.;
    Full.Z = Full.ViewZ = 12.;
    State Split = Full;
    const auto Whole = TryMove(Full, {5.125,0.}, 1./64, 328., false, true, Ground);
    const auto ToTouch = TryMove(Split, {1.28125,0.}, 1./256, 328., false, true, Ground);
    const auto After = TryMove(Split, {5.125,0.}, 3./256, 328., false, true, Ground);
    assert(Whole.Accepted && ToTouch.Accepted && After.Accepted);
    assert(Whole.Count == 1 && ToTouch.Count == 1 && After.Count == 0);
    assert(Whole.Events[0].Type == Kind::Landing && ToTouch.Events[0].Type == Kind::Landing);
    assert(std::abs(Whole.Events[0].Time - 1./256) < 1.e-8);
    assert(std::abs(Whole.Events[0].Time - ToTouch.Events[0].Time) < 1.e-8);
    assert(!Full.Airborne && !Split.Airborne && Full.Z == Split.Z);
}

Support Flat(XY) { return {3., 2, 8}; }

void PressAndPause()
{
    constexpr XY P{21., -4.};
    for (int Hz : {15, 30, 60, 120, 144}) {
        State S = Spawn(P, Flat(P));
        const double Dt = 1./Hz;
        auto Tick = [&](bool Down, bool Allowed) {
            const auto R = TryMove(S, P, Dt, 328., Down, Allowed, Flat);
            assert(R.Accepted && S.Phase == 0.);
            return R;
        };
        // Deny a crouched press, stand while held, release and jump in place.
        assert(Tick(true, false).Count == 0);
        assert(Tick(true, true).Count == 0 && !S.Airborne);
        Tick(false, true);
        const double Start = S.Time;
        const auto LaunchEvent = Tick(true, true);
        assert(LaunchEvent.Count == 1 && LaunchEvent.Events[0].Type == Kind::Takeoff);
        assert(LaunchEvent.Events[0].Time == Start && LaunchEvent.Events[0].VZ == 306.);
        const State Frozen = S;
        for (int I = 0; I < 90; ++I) {
            const auto Pause = TryMove(S, P, 0., 328., false, true, Flat);
            assert(Pause.Accepted && Pause.Count == 0);
        }
        assert(S.Time == Frozen.Time && S.JumpHeld == Frozen.JumpHeld && S.Sequence == 1);
        assert(S.Z == Frozen.Z && S.VZ == Frozen.VZ && S.ViewZ == Frozen.ViewZ);
        // A new press in the air must not queue a second jump on contact.
        assert(Tick(false, true).Count == 0);
        int Landings = 0;
        for (int I = 0; I < 2*Hz; ++I) {
            const auto R = Tick(true, true);
            if (R.Count) {
                assert(R.Count == 1 && R.Events[0].Type == Kind::Landing);
                const Event& E = R.Events[0];
                assert(std::abs(E.Time - Start - 612./930.) < 1.e-10);
                assert(std::abs(E.VZ + 306.) < 1.e-8 && E.Floor.Material == 8);
                ++Landings;
            }
        }
        assert(Landings == 1 && S.Sequence == 2 && !S.Airborne && S.Z == 3.);
        Tick(false, true);
        assert(Tick(true, true).Count == 1 && S.Airborne);
        S = Spawn(P, Flat(P)); // reset in midair must not synthesize an impact
        assert(Tick(false, true).Count == 0 && S.Sequence == 0);
    }
}

void DifferentLandingHeights()
{
    // The feet follow their world arc across the discontinuity at t = .2.
    // Neither a passing change of material nor a rising floor is a second hit.
    for (double Rise : {-18., 18.}) {
        auto Floor = [Rise](XY P) {
            return P.X < 65.6 ? Support{0., 0, 1} : Support{Rise, 1, 2};
        };
        const double Hit = (306.+std::sqrt(306.*306.-1860.*Rise))/930.;
        for (int Hz : {15,30,60,120,144}) {
            State S = Spawn({0.,0.}, Floor({}));
            const int N = static_cast<int>(std::ceil(328./Hz/7.));
            const double Dt = 1./(N*Hz);
            int Jumps = 0, Lands = 0;
            for (int I = 1; I <= N*Hz; ++I) {
                const double T = I*Dt;
                const auto R = TryMove(S, {328.*T,0.}, Dt, 328., I == 1, true, Floor);
                assert(R.Accepted);
                assert(std::abs(S.Z - (T < Hit ? 306.*T - 465.*T*T : Rise)) < 1.e-8);
                for (int J = 0; J < R.Count; ++J) {
                    const Event& E = R.Events[J];
                    if (E.Type == Kind::Takeoff) ++Jumps;
                    if (E.Type == Kind::Landing) {
                        ++Lands;
                        assert(E.Floor.Material == 2 && E.Floor.Z == Rise);
                        assert(std::abs(E.Time - Hit) < 1.e-10);
                        assert(std::abs(E.At.X - 328.*Hit) < 1.e-7);
                    }
                }
            }
            assert(Jumps == 1 && Lands == 1 && !S.Airborne);
        }
    }
}

// The two lips are 120 cm apart, so each <=7 cm move sees at most one.
void Depression()
{
    for (double Pace : {328., 452., 630.}) {
        double HitX = 0.;
        for (int Hz : {15, 30, 60, 120, 144}) {
            const int N = Hz * static_cast<int>(std::ceil(Pace / Hz / 7.));
            for (double Depth : {12., 26.}) {
                auto Ground = [Depth](XY P) {
                    if (P.X < 30.) return Support{0., 1, 0};
                    if (P.X < 150.) return Support{-Depth, 2, 1};
                    return Support{0., 3, 2};
                };
                State S = Spawn({}, Ground({}));
                int Launches = 0, Lands = 0;
                for (int I = 1; I <= N; ++I) {
                    const XY To{Pace * I / N, 0.};
                    const State Before = S;
                    const auto R = TryMove(S, To, 1./N, Pace, true, true, Ground);
                    if (Depth == 26. && To.X >= 30.) {
                        assert(!R.Accepted && !R.Count && S.Airborne && S.At.X < 30.);
                        assert(S.At.X == Before.At.X && S.Time == Before.Time && S.Z == Before.Z);
                        assert(S.Sequence == 1 && S.VZ == Before.VZ);
                        break;
                    }
                    assert(R.Accepted);
                    if (To.X <= 150.) assert(S.Airborne && S.Z > 0.);
                    for (int J = 0; J < R.Count; ++J) {
                        const Event& E = R.Events[J];
                        if (E.Type == Kind::Takeoff) ++Launches;
                        if (E.Type != Kind::Landing) continue;
                        ++Lands;
                        HitX = E.At.X;
                        assert(HitX > 150. && E.Floor.Region == 3 && E.Floor.Material == 2);
                        assert(std::abs(HitX - Pace * 612./930.) < 1.e-7);
                        assert(std::abs(E.Time - 612./930.) < 1.e-10);
                    }
                }
                assert(Launches == 1 && Lands == (Depth == 12. ? 1 : 0));
            }
        }
        std::printf("%.0f cm/s: 5 shallow crossings landed at %.6f cm, 5 cutoff rejections.\n", Pace, HitX);
    }
}

void RejectionAndSlide()
{
    const XY P{-2., 0.};
    const auto Face = [](XY V) { return V.X < 0. ? Flat(V) : Support{14., 3, 6}; };
    State S = Spawn(P, Flat(P));
    const auto Denied = TryMove(S, {2.,2.}, .01, 452., true, true, Face);
    assert(!Denied.Accepted && Denied.Count == 0 && S.Time == 0. && !S.JumpHeld && S.Sequence == 0);
    const auto Slide = TryMove(S, {-2.,2.}, .01, 452., true, true, Face);
    assert(Slide.Accepted && Slide.Count == 1 && S.Airborne && S.Time == .01 && S.Phase == 0.);
    assert(S.At.X == -2. && S.At.Y == 2.);
    for (double H : {-26., 26., std::numeric_limits<double>::quiet_NaN()}) {
        auto Obstacle = [H](XY V) { return V.X < 0. ? Flat(V) : Support{3.+H, 9, 8}; };
        const auto R = TryMove(S, {2.,2.}, .01, 452., true, true, Obstacle);
        assert(!R.Accepted && R.Count == 0 && S.Time == .01 && S.Sequence == 1);
    }
    assert(!TryMove(S, {6.,2.}, .01, 452., false, true, Flat).Accepted);
    assert(!TryMove(S, S.At, -.1, 452., false, true, Flat).Accepted);
    assert(!TryMove(S, S.At, .1, 452., false, true, Flat).Accepted);
    assert(!TryMove(S, S.At, .01, 0., false, true, Flat).Accepted);
    for (double BadTime : {std::numeric_limits<double>::quiet_NaN(),
                           std::numeric_limits<double>::infinity(), .08001}) {
        const auto R = TryMove(S, S.At, BadTime, 452., false, true, Face);
        assert(!R.Accepted && !R.Count && S.Time == .01 && S.JumpHeld);
    }
    assert(!TryMove(S, {-2.,3.}, 0., 452., false, true, Face).Accepted);
    // A blocked frame still uses the stationary fallback to continue the arc.
    for (int I = 0; I < 70; ++I)
        assert(TryMove(S, S.At, .01, 452., true, true, Face).Accepted);
    assert(!S.Airborne && S.Sequence == 2 && S.At.X == -2.);
}

void Cadence()
{
    for (int Hz : {30,60,120}) {
        for (double Pace : {328.,452.,630.}) {
            State S = Spawn({0.,0.}, Flat({}));
            const int N = static_cast<int>(std::ceil(Pace / Hz / 7.));
            const double Dt = 1./(Hz*N);
            const double Cycles = (114.+.23*Pace)*.065/Turn;
            int Count = 0;
            for (int I = 0; I < 5*Hz*N; ++I) {
                const auto R = TryMove(S, {(I+1)*Pace*Dt,0.}, Dt, Pace, false, true, Flat);
                assert(R.Accepted && R.Count <= 1 && std::abs(S.Wave()) <= 1.);
                if (!R.Count) continue;
                const auto& E = R.Events[0];
                const double When = (.75 + Count) / Cycles;
                assert(E.Type == Kind::Step && E.Id == static_cast<std::uint64_t>(Count+1));
                assert(std::abs(E.Time - When) < 1.e-9 && std::abs(E.At.X - When*Pace) < 1.e-7);
                ++Count;
            }
            assert(Count == (Pace == 328. ? 10 : Pace == 452. ? 11 : 13));
            const double Phase = S.Phase;
            for (int I = 0; I < Hz; ++I) {
                const auto R = TryMove(S, S.At, 1./Hz, Pace, false, true, Flat);
                assert(R.Accepted && R.Count == 0 && S.Phase == Phase);
            }
            assert(S.Wave() == 0.);
        }
    }
    // Step before a material-only change on a continuous floor.
    const auto Surface = [](XY P) { return Support{3., 8, P.X < 4. ? 5 : 9}; };
    State S = Spawn({0.,0.}, Surface({}));
    S.Phase = .74;
    const auto Step = TryMove(S, {6.,0.}, 6./328., 328., false, true, Surface);
    assert(Step.Accepted && Step.Count == 1 && Step.Events[0].Floor.Material == 5);
    assert(Step.Events[0].At.X < 4. && S.Floor.Material == 9);
    // Land just before a beat. Count grounded travel after the hit but
    // consume the coinciding footstep without emitting another contact.
    S = Spawn({0.,0.}, Flat({}));
    S.Phase = .749;
    S.Airborne = true;
    S.Z = S.ViewZ = 3.1;
    S.VZ = -100.;
    auto R = TryMove(S, {6.,0.}, 6./328., 328., false, true, Flat);
    assert(R.Count == 1 && R.Events[0].Type == Kind::Landing && S.Phase > .75);
    const double Land = R.Events[0].Time;
    assert(std::abs(S.Phase - .749 - (6./328.-Land)*(114.+.23*328)*.065/Turn) < 1.e-9);
    for (int I = 0; I < 40; ++I) {
        R = TryMove(S, {S.At.X+6.,0.}, 6./328., 328., false, true, Flat);
        assert(R.Accepted);
        if (R.Count) assert(R.Events[0].Type == Kind::Step && R.Events[0].Time >= Land+.25);
    }
    assert(S.Sequence == 2);
}
} // namespace

int main()
{
    FaceTie();
    Crest();
    OffCenterCrest();
    Tangency();
    PressAndPause();
    DifferentLandingHeights();
    Depression();
    RejectionAndSlide();
    Cadence();
    std::puts("Edge tests passed for crests, tangency, riser tie, press, pause, reset, rejection and slide.");
    std::puts("5 level jumps and 10 jumps across +/-18 cm risers passed at 15/30/60/120/144 Hz.");
    std::puts("Cadence passed at 30/60/120 Hz. Walk/run/sprint produced 10/11/13 contacts over 5 s.");
}
