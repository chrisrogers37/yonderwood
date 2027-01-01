#include "../Game/Yonderwood/Source/Yonderwood/GroundSurface.h"
#include "../Game/Yonderwood/Source/Yonderwood/RiverCrossings.h"
#include <cassert>
#include <iostream>

namespace
{
using namespace Farm;
using namespace Farm::River;
using Footing::XY;

// Extend the straight 44% cut past the lips. Real rolling approaches,
// scene walls, the pail and uninterrupted travel belong to the packaged walk.
struct Reach
{
    bool Wide = false;
    static double Water(XY P) { return -612. + (P.Y + 1016.) * .082; }
    Footing::Support Ground(XY P) const
    {
        return GroundSurface::Sample(P, [&](XY At){
            const double D = std::abs(At.X - CenterX);
            if (Wide) return Water(At) + std::clamp(.44 * (D - 265.), -55., 15.);
            return Bed(At.X, At.Y, Water(At), Water(At) + .44 * (D - HalfWidth));
        });
    }
    double Depth(XY P) const { return std::max(0., Water(P) - Ground(P).Z); }
    bool Gap(XY P) const { return InGap(P.X, P.Y); }
    Reject Clear(XY A, XY B) const
    {
        assert(std::hypot(A.X - B.X, A.Y - B.Y) <= 7.000001);
        return Reject::None;
    }
    double Roof(XY) const { return 500.; }
};

void Traverse(double Sign, double Dt, double Pace, double Y)
{
    const Reach Scene;
    const bool Bridge = Y == -1016.;
    const double Mid = Bridge ? -5344. : CenterX, Run = Bridge ? 490. : 200.;
    const XY Start{Mid - Sign * Run, Y};
    auto Feet = Footing::Spawn(Start, Scene.Ground(Start));
    double Peak = 0.;
    int Segments = 0;
    while (Sign * (Feet.At.X - Mid) < Run - .00001)
    {
        const double Speed = Scene.Depth(Feet.At) > 3. ? 104. : Pace;
        const double Distance = std::min(Speed * Dt, Run - Sign * (Feet.At.X - Mid));
        const int N = int(std::ceil(Distance / 7.));
        for (int I = 0; I < N; ++I)
        {
            const auto Before = Feet;
            const XY To{Feet.At.X + Sign * Distance / N, Y};
            auto Part = Advance(Feet, To, Distance / Speed / N, Speed, false, false, false, Scene);
            if (Part.Why != Reject::None)
            {
                assert(Y == GapY && Part.Why == Reject::Depth && Scene.Depth(To) > 39.);
                assert(Feet.At.X == Before.At.X && Feet.Time == Before.Time && !Part.Motion.Count);
                assert(Peak > 35. && Peak <= 39.);
                return;
            }
            ++Segments;
            assert(Segments < 1000);
            assert(!Feet.Airborne && Feet.Z == Feet.Floor.Z && Feet.At.X == To.X);
            if (Bridge) assert(Feet.Floor.Region == GroundSurface::Bridge);
            Peak = std::max(Peak, Scene.Depth(Feet.At));
        }
    }
    assert(Y != GapY && std::abs(Peak - (Bridge ? 0. : 24.)) < 1.e-7);
    assert(Scene.Depth(Feet.At) == 0.);
}

void Leap(double Sign, double Dt, double Side)
{
    const Reach Scene;
    const XY Start{CenterX - 200. * Sign, GapY - Side / 3.};
    auto Feet = Footing::Spawn(Start, Scene.Ground(Start));
    const XY V{Sign * std::sqrt(630.*630. - Side*Side), Side};
    auto Plan = Preflight(Feet, V, 630., Scene);
    assert(RouteAt(Start) == "valley.stream.gap");
    assert(Plan.Active && Plan.Deep && !Feet.Airborne);
    double Peak = 0.;
    int Hits = 0, Launches = 0;
    auto Observe = [&](const Segment& Part){
        assert(Part.Why == Reject::None && Part.Motion.Accepted);
        Peak = std::max(Peak, Scene.Depth(Feet.At));
        if (Scene.Depth(Feet.At) > 39.) assert(Feet.Airborne && Feet.Z > Scene.Water(Feet.At));
        assert(std::abs(Feet.At.X - Start.X - V.X * Feet.Time) < 1.e-6);
        assert(std::abs(Feet.At.Y - Start.Y - V.Y * Feet.Time) < 1.e-6);
        for (int I = 0; I < Part.Motion.Count; ++I)
        {
            const auto& E = Part.Motion.Events[I];
            Launches += E.Type == Footing::Kind::Takeoff;
            if (E.Type == Footing::Kind::Landing)
            {
                ++Hits;
                assert(Sign * (E.At.X - CenterX) > HalfWidth && Scene.Depth(E.At) == 0.);
                assert(E.Floor.Region == GroundSurface::Terrain && E.Floor.Z == Scene.Ground(E.At).Z);
            }
        }
    };
    for (int Frame = 0; Plan.Active; ++Frame)
    {
        assert(Frame < 100);
        if (Frame == 2)
        {
            const auto Before = Feet;
            Fly(Plan, Feet, 0., false, Scene, Observe);
            assert(Feet.Time == Before.Time && Feet.At.X == Before.At.X && Feet.Z == Before.Z);
        }
        Fly(Plan, Feet, Dt, Frame == 0, Scene, Observe);
    }
    assert(Plan.Completed == Plan.Segments && Launches == 1 && Hits == 1 && !Feet.Airborne);
    assert(std::abs(Peak - 55.) < 1.e-6);
    // On level shelves Y changes the impact height by .082 * Side * t.
    assert(std::abs(Feet.Time - 2. * (306. - .082 * Side) / 930.) < 1.e-6);
    if (Dt == 1./30. && Sign > 0.)
        std::cout << "span=290 depth=" << Peak << " seconds=" << Feet.Time
                  << " segments=" << Plan.Completed << " dry margin="
                  << Sign * (Feet.At.X - CenterX) - HalfWidth << '\n';
}

// A stationary launch and a jump along the wet shelf cannot be converted
// into a new crossing after takeoff. Apply the changed input every frame.
void LateTurn(double Sign, double Dt, double Along)
{
    const Reach Scene;
    const XY Start{CenterX - Sign * 58.5, GapY};
    auto Feet = Footing::Spawn(Start, Scene.Ground(Start));
    Traversal Trip;
    int Hits = 0;
    auto Receive = [&](const Footing::Event& Event) {
        if (Event.Type != Footing::Kind::Landing) return;
        ++Hits;
        assert(Event.At.X == Start.X);
        assert(std::abs(Event.At.Y - Start.Y - Along * Event.Time) < .001);
    };
    for (int I = 0; I < 100; ++I)
    {
        const XY Velocity = I == 0 ? XY{0., Along} : XY{Sign * 104., 0.};
        bool Press = I == 0;
        const double Rest = Trip.Begin(Feet, Velocity, 104., Dt, Press, Press, Scene, Receive);
        assert(!Press && (Hits || (Trip.Plan.Active && Rest == 0.)));
        assert(Trip.Last == Reject::None && Feet.At.X == Start.X);
        if (Hits) break;
    }
    assert(Hits == 1 && !Feet.Airborne && Trip.Airtime > .6);
}

void Denied(double Sign, double Speed, bool Wide, Reject Expected)
{
    const Reach Scene{Wide};
    const XY Start{CenterX - Sign * (Wide ? 320. : 200.), GapY};
    auto Feet = Footing::Spawn(Start, Scene.Ground(Start));
    Traversal Trip;
    bool Launch = true;
    int Events = 0;
    const double Left = Trip.Begin(Feet, {Sign * Speed, 0.}, Speed, 1./30., true, Launch,
                                   Scene, [&](const Footing::Event&){ ++Events; });
    const auto& Plan = Trip.Plan;
    assert(Plan.Deep && !Plan.Active && Scene.Depth(Start) == 0.);
    assert(Plan.Why == Expected && Trip.Last == Expected);
    assert(!Launch && !Events && Trip.Accepted == 0 && Left == 1./30.);
    assert(!Feet.Airborne && Feet.At.X == Start.X && Feet.Time == 0.);
    if (Sign > 0.) std::cout << "denied speed=" << Speed << " wide=" << Wide
                            << " reject=" << Reason(Plan.Why) << " preview=" << Plan.Segments << '\n';
}
}

int main()
{
    for (double Sign : {-1., 1.})
    {
        Denied(Sign, 328., false, Reject::Clearance);
        Denied(Sign, 470., false, Reject::Landing); // Just shy of firm support on the opposite lip.
        Denied(Sign, 630., true, Reject::Clearance);
        for (double Dt : {1./30., 1./60., 1./120., .08})
        {
            for (double Pace : {328., 630.})
                for (double Y : {FordY, GapY, -1016.}) Traverse(Sign, Dt, Pace, Y);
            for (double Side : {0., -100., 100.}) Leap(Sign, Dt, Side);
            for (double Along : {0., 104.}) LateTurn(Sign, Dt, Along);
        }
    }
}
