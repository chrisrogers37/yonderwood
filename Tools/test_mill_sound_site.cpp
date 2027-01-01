#include "../Game/Yonderwood/Source/Yonderwood/PlaceSound.h"
#include "../Game/Yonderwood/Source/Yonderwood/GroundSurface.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Farm::PlaceAudio;
using Farm::Places::Vec;

constexpr Vec FarmStep{-500,-2984,193}, Bridge{-4800,-1016,-354}, Fork{-5900,-1016,-354};
constexpr Vec DeckView{-5480,-1016,-250}, WestRoad{-6800,-1016,-250};
constexpr Vec Approach{-5710,-530,-273}, Far{-5270,-60,-223}, Near{-3970,900,-194};
constexpr Vec Open{-4090,760,-194}, Behind{-4540,1210,-194};
constexpr Vec Bend{-13850,3750,-652}, Bank{-13850,3520,-443};

static double Level(Playback& audio, Vec ear, double bank = 0.)
{
    for (int tick = 0; tick < 60; ++tick)
        audio.Update(ear, bank, 1./30, .76, false);
    return audio.Mix.Slots[0].Gain;
}

static void Route()
{
    Playback audio;
    assert(audio.Site.Bind(Bend));
    auto& mix = audio.Mix;
    const auto& slot = mix.Slots[0];
    for (auto ear : {FarmStep, Bridge, WestRoad, Vec{-1820,-226,40}, Vec{-2740,1150,0}})
        assert(Level(audio, ear) == 0.);
    for (auto ear : {DeckView, Vec{-5344,-1016,-354}, Vec{-5841,-1016,-354}, Vec{-5841,-869,-354}})
    {
        assert(Farm::GroundSurface::IsBridge({ear.X,ear.Y}));
        assert(Level(audio, ear) == 0.);
    }
    assert(!mix.Starts);
    // The painted marker fills the fork view before the rim is visible.
    assert(!Farm::GroundSurface::IsBridge({Fork.X,Fork.Y}));
    const double fork = Level(audio, Fork);
    assert(fork > .15 && mix.Starts == 1);
    const double approach = Level(audio, Approach);
    assert(slot.Id == "valley.mill.wheel" && audio.Site.Screened);
    const double far = Level(audio, Far);
    const double near = Level(audio, Near);
    assert(near > far && far > approach && approach > fork && !audio.Site.Screened);
    const double open = Level(audio, Open), radius = audio.Site.WheelDistance;
    assert(!audio.Site.Screened);
    const double screened = Level(audio, Behind);
    assert(audio.Site.Screened && std::abs(radius-audio.Site.WheelDistance) < .001);
    assert(std::abs(screened/open-.3) < 1e-6);
    assert(screened < fork);
    for (int n = 0; n < 60; ++n)
    {
        const double last = slot.Gain;
        audio.Update(n%2 ? Behind : Open, 0., 1./60, .76, false);
        assert(std::abs(last-slot.Gain) < .05 && !slot.Start && !slot.Stop);
    }
    audio.Update(Behind, 0., 0., .76, false);
    assert(slot.Paused && mix.Starts == 1);
    const double away = Level(audio, Far);
    assert(std::abs(away-far) < 1e-6);
    assert(Level(audio, FarmStep) == 0. && mix.Stops == 1);
    assert(Level(audio, {-13880,-435,-389}) == 0.);
    assert(std::abs(Level(audio, Bank, .998)-.76*.998) < 1e-6);
    assert(slot.Id == "valley.glenoran.bend" && mix.Starts == 2);
    audio.Update(Bank, 1., 0., 0., false);
    assert(slot.Id.empty() && slot.Stop && mix.Starts == mix.Stops);
    std::printf("Path %.5f far %.5f near %.5f open %.5f stone %.5f at %.2f cm, return %.5f\n",
                approach, far, near, open, screened, radius, away);
}

static void AnotherOwner()
{
    Playback audio;
    assert(audio.Site.Bind(Bend));
    auto& sources = audio.Site.Sources;
    // Even a quiet site inside a louder but fully screened-out area gets a slot.
    const Farm::Places::Frame rotated{Bridge,90};
    for (auto name : {"fork.a", "fork.b"})
        assert(sources.Bind(name, rotated, {"rill", Kind::River, {300.,0.,0.}, 0., 600.}));
    audio.Update(Bridge, 0., .1, 1., false);
    assert(audio.Mix.Starts == 2 && audio.Candidates == 3);
    assert(audio.Mix.Slots[0].Id == "fork.a.rill" && audio.Mix.Slots[1].Id == "fork.b.rill");
    assert(sources.Retire("fork.a") == 1);
    audio.Update(Bridge, 0., .1, 1., false);
    assert(audio.Mix.Stops == 1 && audio.Mix.Slots[0].Id.empty() && !audio.Mix.Slots[1].Start);
    audio.Update(FarmStep, 0., .1, 1., false);
    assert(audio.Mix.Stops == audio.Mix.Starts);
}

static void Queue()
{
    Stream stream;
    assert(stream.Refill(0, .75, true) == Stream::Capacity);
    assert(stream.Next == Farm::WheelSound::ContactSamples);
    stream.Next += Stream::Capacity;
    assert(!stream.Refill(Stream::Low, .85, false));
    assert(stream.Refill(1600, .923, false) == Stream::Capacity-1600);
    assert(stream.Next == Farm::WheelSound::ContactSamples + Stream::Capacity);
    assert(stream.Refill(0, 3., false) == Stream::Capacity);
    assert(stream.Next == 4 * Farm::WheelSound::ContactSamples);
    assert(stream.Refill(0, 0., true) == Stream::Capacity && stream.Next == 0);
}

static void PauseAndHitches()
{
    Playback sound;
    assert(sound.Site.Bind(Bend));
    double now = 0.;
    int available = 0, corrections = 0;
    auto& stream = sound.Streams[0];
    auto tick = [&](double elapsed, double dt, bool held)
    {
        const double step = sound.ActiveStep(now, dt);
        sound.Update(Near, 0., step, .76, false);
        const auto& voice = sound.Mix.Slots[0];
        assert(voice.Paused == held);
        if (held) return;
        const int added = stream.Refill(available, now, voice.Start);
        if (added)
        {
            if (stream.Previous != stream.Next) ++corrections;
            assert(std::abs(stream.Next-available-std::llround(now*24000.)) <= Stream::Tolerance);
            stream.Next += added;
            available += added;
        }
        available -= int(std::lround(elapsed*24000.));
        assert(available > 0);
    };
    for (int i = 0; i < 12; ++i)
    {
        now += 1./30;
        tick(1./30, 1./30, false);
        tick(.5, 0., true);
        tick(1./30, 1./30, true); // menu closed, no active time yet
    }
    assert(corrections == 0);
    for (int i = 0; i < 60; ++i)
    {
        now += .08; // capped simulation, while the mixer drains a full frame
        tick(i%2 ? .1 : .15, .08, false);
    }
    assert(corrections > 0 && sound.Mix.Starts == 1 && sound.Mix.Stops == 0);
    std::printf("12 pauses, 60 long frames, %d bounded clock corrections, one start\n", corrections);
}

int main()
{
    Route();
    AnotherOwner();
    Queue();
    PauseAndHitches();
}
