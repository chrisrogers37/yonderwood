#include "../Game/Yonderwood/Source/Yonderwood/Footfall.h"
#include <cassert>
#include <cstdio>

using Farm::Footfall;
using namespace Farm::Footing;

static Support Ground(XY P)
{
    return P.X < 100. ? Support{20., 1, 1} : Support{20., 2, 0};
}

static void Feed(Footfall& F, Result R, bool Audible = true)
{
    assert(R.Accepted);
    for (int I = 0; I < R.Count; ++I)
    {
        F.Receive(R.Events[I], Audible);
        F.Receive(R.Events[I], Audible); // repeated adapter callback
    }
}

static void Seam()
{
    const XY Start{96., 830.};
    State S = Spawn(Start, Ground(Start));
    Footfall F;
    S.Phase = .74;
    Feed(F, TryMove(S, {102., 830.}, 6./328., 328., false, true, Ground));
    assert(S.Floor.Material == 0 && F.Strides == 1 && F.Consume(true) == 3);

    // Jump in place. The last frame runs off the boards after touchdown.
    S = Spawn(Start, Ground(Start));
    F = {};
    S.Phase = .74;
    for (int I = 0; I < 65; ++I)
        Feed(F, TryMove(S, Start, .01, 328., true, true, Ground));
    assert(S.Airborne && F.Takeoffs == 1 && F.Landings == 0 && F.Consume(true) == -1);
    Feed(F, TryMove(S, {102., 830.}, 6./328., 328., true, true, Ground));
    assert(!S.Airborne && S.Floor.Material == 0 && S.Phase > .75);
    assert(F.HitMaterial == 1 && F.Hit.X < 100. && F.Hit.Y == 830.);
    assert(std::abs(F.HitTime - 2.*Launch/Gravity) < 1.e-9);
    assert(F.Landings == 1 && F.Strides == 0 && F.Consume(true) >= 6);
    assert(F.Consume(true) == -1 && F.Queued == 1);
}

static void Stationary()
{
    const XY Start{175., 530.};
    State S = Spawn(Start, Ground(Start));
    Footfall F;
    for (int I = 0; I < 120; ++I)
    {
        Feed(F, TryMove(S, Start, 1./60., 328., true, true, Ground));
        const int Index = F.Consume(true);
        if (Index >= 0) assert(Index == 4 || Index == 5);
        assert(Footfall::Eye(S) == 0. && Footfall::Carry(S) == 0.);
    }
    assert(F.Takeoffs == 1 && F.Landings == 1 && F.Strides == 0 && F.Queued == 1);
}

static void Mixer()
{
    Footfall F;
    Event Step{Kind::Step, {}, {0., 1, 2}, .5, 0., 1};
    F.Receive(Step, false);
    F.Receive(Step, true);
    assert(F.Strides == 1 && F.Consume(true) == -1);
    Step.Id++;
    F.Receive(Step, true);
    assert(F.Consume(false) == -1 && F.Consume(true) == -1 && F.Queued == 0);
    Step.Id++;
    F.Receive(Step, true);
    assert(F.Consume(true) == 1); // stone shares earth variants
    Step.Id++;
    F.Receive(Step, true);
    F.Receive({Kind::Landing, {}, {0., 1, 1}, .5, -300., 5}, true);
    F.Receive(Step, true); // stale ID
    Step.Id = 6;
    F.Receive(Step, true); // even a later stride cannot mask touchdown
    assert(F.Consume(true) >= 6 && F.Consume(true) == -1);
    assert(F.Strides == 5 && F.Landings == 1 && F.Queued == 2);
    for (int I = 0; I < Footfall::BankSize; ++I)
    {
        assert(Footfall::Variant(I) == I % 4);
        assert(Footfall::Gain(I) == (I < 4 ? 1. : 1.12));
    }
}

static void Rhythm(int Hz, double Speed, int Expected)
{
    State S = Spawn({}, Ground({}));
    Footfall F;
    const int Parts = int(std::ceil(Speed / Hz / 7.));
    double Peak = 0.;
    for (int Frame = 0; Frame < Hz * 5; ++Frame)
    {
        const double Before = Footfall::Eye(S);
        for (int I = 0; I < Parts; ++I)
        {
            const double Dt = 1. / (Hz * Parts);
            Feed(F, TryMove(S, {S.At.X + Speed * Dt, 0.}, Dt, Speed, false, true, Ground));
        }
        F.Consume(true);
        const double Eye = Footfall::Eye(S);
        assert(std::abs(Eye) <= .55 && std::abs(Eye/.55 - Footfall::Carry(S)/.40) < 1.e-12);
        Peak = std::max(Peak, std::abs(Eye - Before));
    }
    assert(int(F.Strides) == Expected && F.Queued == F.Strides && Peak * Hz < 10.);
    const double Phase = S.Phase, Paused = Footfall::Eye(S);
    Feed(F, TryMove(S, S.At, 0., Speed, true, true, Ground));
    assert(Footfall::Eye(S) == Paused && F.Takeoffs == 0);
    for (int I = 0; I < Hz; ++I)
        Feed(F, TryMove(S, S.At, 1./Hz, Speed, false, true, Ground));
    assert(S.Phase == Phase && Footfall::Eye(S) == 0. && F.Consume(true) == -1);
    std::printf("%d Hz %.0f cm/s: %d contacts, peak %.4f cm/frame\n", Hz, Speed, Expected, Peak);
}

int main()
{
    Seam();
    Stationary();
    Mixer();
    for (int Hz : {30, 60, 120})
    {
        Rhythm(Hz, 328., 10);
        Rhythm(Hz, 452., 11);
        Rhythm(Hz, 630., 13);
    }
}
