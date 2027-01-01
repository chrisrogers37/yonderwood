#include "../Game/Yonderwood/Source/Yonderwood/NearbySupport.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using Farm::Footing::XY;
using Farm::Nearby::Patch;
using Farm::Places::Frame;

static void Close(double Actual, double Expected)
{
    assert(std::abs(Actual - Expected) < 1.e-8);
}

// Use known direction cosines, independent of the frame's rotation math.
static void Bank(Frame Pose, double C, double S)
{
    const auto At = [&](double X, double Y) {
        return XY{Pose.Origin.X + X*C - Y*S, Pose.Origin.Y + X*S + Y*C};
    };
    const Patch Left{Pose, {-120., -40., 0., 40.}, 0., -.1, .05, 1, 0, 0, 5.};
    const Patch Right{Pose, {0., -40., 120., 40.}, 0., -.1, .05, 2, 0, 1, 5.};
    for (const Patch* Part : {&Left, &Right})
    {
        const auto Bounds = Part->WorldBounds();
        for (int I = 0; I <= 120; ++I)
        {
            const double X = Part == &Left ? -I : I;
            for (int Y = -40; Y <= 40; ++Y)
            {
                const XY P = At(X, Y);
                assert(Bounds.MinX <= P.X && P.X <= Bounds.MaxX);
                assert(Bounds.MinY <= P.Y && P.Y <= Bounds.MaxY);
                const auto Hit = Part->Sample(P.X, P.Y);
                assert(Hit && Hit->Floor.Region == Part->Region && Hit->Floor.Material == 0);
                const double Height = (Y - 2.*X)/20.;
                Close(Hit->Floor.Z, Pose.Origin.Z + Height);
                Close(Hit->Depth, Height < 5. ? 5. - Height : 0.);
                if (I > 0) assert(!(Part == &Left ? Right : Left).Sample(P.X, P.Y));
            }
        }
        const XY Off = At(Part == &Left ? -60. : 60., 40.001);
        assert(!Part->Sample(Off.X, Off.Y));
    }

    // The two sides share a closed seam. Walk downhill and back through it.
    const auto Ground = [&](XY P) {
        const auto B = Right.Sample(P.X, P.Y);
        if (B) return B->Floor;
        return Left.Sample(P.X, P.Y).value().Floor;
    };
    XY Start = At(-117., 20.);
    auto Player = Farm::Footing::Spawn(Start, Ground(Start));
    for (int Sign : {1, -1})
    {
        for (int I = -111; I <= 117; I += 6)
        {
            const double X = Sign*I;
            const auto Result = TryMove(Player, At(X, 20.), 6./328., 328., false, true, Ground);
            assert(Result.Accepted && !Player.Airborne);
            Close(Player.Z, Pose.Origin.Z + 1. - X/10.);
            assert(Player.Floor.Region == (X < 0. ? 1 : 2));
        }
    }
}

static void Crossing()
{
    // At world X = -256 the same plane changes local axes and elevation datum.
    const Patch Home{{{-356., 100., 80.}, 0.}, {0., -50., 100., 50.}, 0., -.1, 0., 3, 0, 0, -5.};
    const Patch Away{{{-156., 100., 60.}, 90.}, {-50., 0., 50., 100.}, 0., 0., .1, 4, 0, 1, 15.};
    Farm::Nearby::Index Index;
    const auto A = Index.Insert(Home.WorldBounds());
    const auto B = Index.Insert(Away.WorldBounds());
    assert(A && B && A != B);
    const auto Probe = [&](double X, int Expected)
    {
        int Hits = 0;
        Index.Visit({X, 112., X, 112.}, [&](auto Id, const auto&) {
            const auto Hit = (Id == A ? Home : Away).Sample(X, 112.);
            if (!Hit) return;
            Close(Hit->Floor.Z, 70. - (X + 256.)/10.);
            Close(Hit->Depth, 5. + (X + 256.)/10.);
            ++Hits;
        });
        assert(Hits == Expected);
    };
    Probe(-256.01, 1);
    Probe(-256., 2);
    Probe(-255.99, 1);
    assert(Index.Erase(B));
    Probe(-256., 1);
    Probe(-255.99, 0);
}

static void Steps()
{
    const Frame Pose{{-500., 800., -30.}, 90.};
    const Patch Bed{Pose, {-100., -40., 100., 40.}, 0., 0., 0., 1, 0, 0, 9.};
    Patch Deck{Pose, {0., -30., 100., 30.}, 15., 0., 0., 2, 1, 10, 9.};
    const auto Ground = [&](XY P) {
        const auto Timber = Deck.Sample(P.X, P.Y);
        if (Timber && Deck.Priority > Bed.Priority) return Timber->Floor;
        return Bed.Sample(P.X, P.Y).value().Floor;
    };
    const XY A{-500., 797.}, B{-500., 803.};
    Close(Bed.Sample(B.X, B.Y).value().Depth, 9.);
    Close(Deck.Sample(B.X, B.Y).value().Depth, 0.);
    auto Player = Farm::Footing::Spawn(A, Ground(A));
    assert(TryMove(Player, B, 6./328., 328., false, true, Ground).Accepted);
    assert(Player.Z == -15. && Player.Floor.Material == 1);
    assert(TryMove(Player, A, 6./328., 328., false, true, Ground).Accepted);
    assert(Player.Z == -30. && Player.Floor.Material == 0);
    Deck.Z = 26.;
    assert(!TryMove(Player, B, 6./328., 328., false, true, Ground).Accepted);
    assert(Player.At.Y == A.Y && Player.Z == -30.);
    Deck.WaterZ.reset();
    Deck.Z = -50.;
    Close(Deck.Sample(B.X, B.Y).value().Depth, 0.);
    assert(!Deck.Sample(std::numeric_limits<double>::quiet_NaN(), B.Y));
}

int main()
{
    Bank({{}, 0.}, 1., 0.);
    Bank({{-3000., 1024., -85.}, 90.}, 0., 1.);
    Bank({{12000., -8900., 140.}, 36.86989764584402}, .8, .6);
    Crossing();
    Steps();
    std::puts("Nearby support passed: 58806 samples, 234 seam-route moves, 5 indexed probes, 3 step attempts");
}
