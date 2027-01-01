#include "../Game/Yonderwood/Source/Yonderwood/RiverLanding.h"
#include <cassert>
#include <iostream>

using namespace Farm;
using namespace Farm::River;
using Footing::XY;

struct Channel
{
    double Width = 290.;
    bool Open = true;
    bool Wall = false;

    Footing::Support Ground(XY P) const
    {
        return {std::clamp(.44 * (std::abs(P.X) - Width / 2.), -55., 15.), 42, 0};
    }
    double Depth(XY P) const { return std::max(0., -Ground(P).Z); }
    bool Gap(XY) const { return Open; }
    Reject Clear(XY From, XY To) const
    {
        assert(std::hypot(To.X - From.X, To.Y - From.Y) <= 7.000001);
        return Wall && To.X > 110. ? Reject::Wall : Reject::None;
    }
    double Roof(XY) const { return 100.; }
};

static void Replay(double Sign, double Dt, double Speed, double Side)
{
    Channel World;
    const XY Start{-200. * Sign, 70.};
    auto Feet = Footing::Spawn(Start, World.Ground(Start));
    auto Plan = Preflight(Feet, {Sign * Speed, Side}, std::hypot(Speed, Side), World);
    assert(Plan.Active && Plan.Deep && Plan.Why == Reject::None);
    assert(Feet.Sequence == 0 && !Feet.Airborne && Feet.At.X == Start.X);
    int Starts = 0, Lands = 0, Parts = 0;
    auto Receive = [&](const Segment& Part) {
        assert(Part.Motion.Accepted);
        ++Parts;
        for (int I = 0; I < Part.Motion.Count; ++I)
        {
            const auto& E = Part.Motion.Events[I];
            Starts += E.Type == Footing::Kind::Takeoff;
            if (E.Type == Footing::Kind::Landing)
            {
                ++Lands;
                assert(std::abs(E.Time - Plan.Touchdown.Time) < 1.e-9);
                assert(std::abs(E.At.X - Plan.Touchdown.At.X) < 1.e-6);
                assert(World.Depth(E.At) == 0. && E.Floor.Region == 42);
            }
        }
    };
    double Elapsed = 0.;
    // Tap shorter than the preview tick. Consume it once, even on release.
    assert(Fly(Plan, Feet, .001, true, World, Receive) == 0.);
    Elapsed += .001;
    for (int Frame = 0; Plan.Active; ++Frame)
    {
        assert(Frame < 220);
        const auto Before = Feet;
        const int Done = Plan.Completed;
        assert(Fly(Plan, Feet, 0., false, World, Receive) == 0.);
        assert(Feet.Time == Before.Time && Feet.At.X == Before.At.X && Done == Plan.Completed);
        const double Left = Fly(Plan, Feet, Dt, Frame > 6, World, Receive);
        Elapsed += Dt - Left;
        assert(Left >= 0. && Left <= Dt);
        assert(Sign * (Feet.At.X - Before.At.X) >= 0.);
        assert(std::abs(Feet.Time + Plan.Credit - Elapsed) < 1.e-9);
    }
    assert(Starts == 1 && Lands == 1 && Parts == Plan.Segments && !Feet.Airborne);
    assert(std::abs(Feet.At.X - Start.X - Speed * Sign * Elapsed) < 1.e-6);
    assert(std::abs(Feet.At.Y - Start.Y - Side * Elapsed) < 1.e-6);
    assert(std::abs(Elapsed - 2. * Footing::Launch / Footing::Gravity) < 1.e-8);
    assert(Fly(Plan, Feet, Dt, false, World, Receive) == Dt);
    if (Sign > 0. && Dt == .08)
        std::cout << "vx=" << Speed << " vy=" << Side << " s=" << Elapsed
                  << " parts=" << Parts << " landing=" << Feet.At.X << "\n";
}

int main()
{
    for (double Sign : {-1., 1.})
    {
        for (double Dt : {1./30., 1./60., 1./120., 1./240., .08})
        {
            Replay(Sign, Dt, 630., 0.);
            Replay(Sign, Dt, 600., 180.);
            Replay(Sign, Dt, 900., 0.);
        }
        Channel World;
        const XY Start{-200. * Sign, 0.};
        auto Feet = Footing::Spawn(Start, World.Ground(Start));
        auto Fail = [&](double Speed, const Channel& Test) {
            const auto Plan = Preflight(Feet, {Sign * Speed, 0.}, Speed, Test);
            assert(!Plan.Active && Plan.Why != Reject::None && Plan.Deep);
            assert(Feet.At.X == Start.X && Feet.Time == 0. && Feet.Sequence == 0);
            return Plan.Why;
        };
        Fail(328., World);
        assert(Fail(452., World) == Reject::Landing);
        // The actual hit is wet at 474 cm/s although the end of its tick is dry enough.
        assert(Fail(474., World) == Reject::Landing);
        assert(Preflight(Feet, {Sign * 475., 0.}, 475., World).Active);
        const XY Wet{-135. * Sign, 0.};
        const auto Wade = Preflight(Footing::Spawn(Wet, World.Ground(Wet)), {Sign * 630., 0.}, 630., World);
        assert(Wade.Deep && !Wade.Active && Wade.Why == Reject::Landing);
        assert(Fail(630., Channel{290., false}) == Reject::Outside);
        if (Sign > 0.) assert(Fail(630., Channel{290., true, true}) == Reject::Wall);
        const Channel Wide{560.};
        const XY Rim{-330. * Sign, 0.};
        const auto Short = Preflight(Footing::Spawn(Rim, Wide.Ground(Rim)), {630. * Sign, 0.}, 630., Wide);
        assert(Short.Deep && !Short.Active && Short.Why != Reject::None);
        const auto Along = Preflight(Feet, {0., 328.}, 328., World);
        assert(!Along.Deep && Along.Active && Along.Why == Reject::None);
        const auto Back = Advance(Feet, {Start.X - 4. * Sign, 0.}, .01, 452., true, false, false, World);
        assert(Back.Motion.Accepted && !Feet.Airborne && Feet.JumpHeld);
        assert(!Preflight(Feet, {Sign * 630., 0.}, 630., World).Active);
    }
    std::cout << "30 replays, both banks and rejection controls passed\n";
}
