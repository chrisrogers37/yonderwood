#include "../Game/Yonderwood/Source/Yonderwood/PlaceVoices.h"
#include <cassert>
#include <cmath>

using namespace Farm::PlaceAudio;

static Selection Pair()
{
    Selection pair;
    pair.Count = 2;
    pair.Signals[0] = {"fixture.home.mill.primary-wheel", Kind::Wheel, {}, 0., .8};
    pair.Signals[1] = {"fixture.home.bend", Kind::River, {}, 0., .5};
    return pair;
}

static void Near(double actual, double expected)
{
    assert(std::abs(actual-expected) < 1e-10);
}

static void Mix()
{
    Voices whole, parts;
    auto pair = Pair();
    whole.Update(pair, .1, 1., false);
    for (int i = 0; i < 10; ++i) parts.Update(pair, .01, .5, false);
    const auto& wheel = whole.Slots[0];
    const auto& river = whole.Slots[1];
    Near(wheel.Gain, .8*(1.-std::exp(-1.)));
    Near(parts.Slots[0].Gain, wheel.Gain*.5);
    Near(parts.Slots[1].Gain, river.Gain*.5);

    whole.Update(pair, 3., 1., false);
    Near(wheel.Gain, .8);
    Near(river.Gain, .5);
    whole.Update(pair, .01, 1., true);
    assert(wheel.Gain < .8 && wheel.Gain > .7);
    whole.Update(pair, 3., 1., true);
    Near(wheel.Gain, .28);
    Near(river.Gain, .5);
    pair.Signals[0].Gain = .05;
    whole.Update(pair, .01, 1., false);
    assert(wheel.Gain > .05 && wheel.Gain < .28);
    pair.Signals[0].Gain = .8;
    const double far = wheel.Gain;
    whole.Update(pair, .01, 1., false);
    assert(wheel.Gain > far && wheel.Gain < .4);
    assert(whole.Starts == 2 && whole.Stops == 0);
}

static void Lifetime()
{
    Voices voices;
    auto pair = Pair();
    const auto& first = voices.Slots[0];
    const auto& second = voices.Slots[1];
    voices.Update(pair, 0., 1., false);
    assert(voices.Starts == 0);
    {
        std::string owner(pair.Signals[0].Id);
        auto transient = pair;
        transient.Signals[0].Id = owner;
        voices.Update(transient, .02, 1., false);
        owner[0] = 'x';
        assert(first.Id == pair.Signals[0].Id);
    }
    assert(first.Start && second.Start);
    const double held = first.Gain;
    const auto* storage = first.Id.data();
    std::swap(pair.Signals[0], pair.Signals[1]);
    voices.Update(pair, 0., 1., true);
    assert(first.Paused && second.Paused && !first.Start && !second.Start);
    Near(first.Gain, held);
    voices.Update(pair, .02, 1., false);
    assert(first.Id == pair.Signals[1].Id && first.Id.data() == storage);
    assert(!first.Paused && !first.Start && !first.Stop && first.Gain > held);

    pair.Signals[0] = {"fixture.neighbor.mill.wheel", Kind::Wheel, {}, 0., .4};
    voices.Update(pair, .01, 1., false);
    assert(!first.Start && !first.Stop && second.Stop && second.Start);
    assert(second.Type == Kind::Wheel && second.Id == pair.Signals[0].Id);
    Near(second.Gain, .4*(1.-std::exp(-.1)));
    pair.Count = 1;
    voices.Update(pair, 0., 1., false);
    assert(first.Stop && first.Id.empty() && first.Gain == 0. && second.Paused);
    voices.Update(pair, 0., 0., false);
    assert(second.Stop && second.Id.empty() && second.Gain == 0. && !first.Stop);
    voices.Update(pair, .01, 0., false);
    assert(!second.Stop && voices.Starts == 3 && voices.Stops == 3);

    pair.Count = 2;
    pair.Signals[1] = pair.Signals[0];
    voices.Update(pair, .01, 1., false);
    assert(voices.Starts == 4 && second.Id.empty());
    voices.Reset();
    assert(first.Stop && voices.Stops == 4);
    voices.Reset();
    assert(!first.Stop && voices.Stops == 4);
}

static void Trips()
{
    Voices voices;
    for (int trip = 1; trip <= 20; ++trip)
    {
        voices.Update(Pair(), .01, 1., false);
        voices.Update(Pair(), .01, 1., false);
        assert(voices.Starts == 2u*trip && voices.Starts-voices.Stops == 2);
        voices.Update({}, .01, 1., false);
        assert(voices.Starts == voices.Stops);
        for (const auto& slot : voices.Slots)
            assert(slot.Stop && !slot.Start && slot.Id.empty() && slot.Gain == 0.);
    }
}

int main()
{
    Mix();
    Lifetime();
    Trips();
}
