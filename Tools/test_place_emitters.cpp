#include "../Game/Yonderwood/Source/Yonderwood/PlaceEmitters.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <string>

using namespace Farm::PlaceAudio;
using Farm::Places::Frame;

static void CopiesAndFalloff()
{
    Emitters sources;
    const Emitter wheel{"mill.wheel", Kind::Wheel, {100,20,30}, 50, 250};
    assert(sources.Bind("fixture.home", {{400,500,60},90}, wheel));
    assert(sources.Bind("fixture.neighbor", {{-400,-500,60},-90}, wheel));
    auto home = sources.Select({380,600,90});
    assert(home.Count == 1 && home.Candidates == 1);
    const auto& signal = home.Signals[0];
    assert(signal.Type == Kind::Wheel && signal.Id == "fixture.home.mill.wheel");
    assert(signal.Distance < 1.e-8 && signal.Gain == 1.);
    const auto other = sources.Select({-380,-600,90});
    assert(other.Count == 1 && other.Signals[0].Id == "fixture.neighbor.mill.wheel");
    assert(other.Signals[0].Distance < 1.e-8);

    // Vertical displacement alone follows the same cubic curve.
    for (int z = 0; z <= 300; ++z)
    {
        auto heard = sources.Select({380,600,90. + z});
        assert(heard.Count == (z < 250 ? 1u : 0u));
        const double t = std::clamp((z - 50.) / 200., 0., 1.);
        assert(std::abs(heard.Signals[0].Gain - (1. - t*t*(3. - 2.*t))) < 1.e-10);
    }

    assert(sources.Bind("fixture.home", {}, {"bend", Kind::River, {380,600,90}, 1, 100}));
    assert(sources.Select({380,600,90}).Count == 2);
    for (int i = 0; i < 20; ++i)
    {
        assert(sources.Retire("fixture.home") == 2);
        assert(sources.Retire("fixture.home") == 0);
        assert(sources.Select({380,600,90}).Candidates == 0);
        assert(other.Signals[0].Id == "fixture.neighbor.mill.wheel");
        assert(sources.Bind("fixture.home", {{400,500,60},90}, wheel));
        assert(sources.Bind("fixture.home", {}, {"bend", Kind::River, {380,600,90}, 1, 100}));
    }
}

static void Crowded(bool reversed)
{
    Emitters sources;
    for (int i = 0; i < 4; ++i)
    {
        const int n = reversed ? 3-i : i;
        assert(sources.Bind("fixture.home", {}, {std::to_string(n), Kind::River,
                                                {n == 0 ? 85. : 50.,0,0}, 0, 100}));
    }
    const auto first = sources.Select({});
    assert(first.Count == 2 && first.Candidates == 4);
    for (int i = 0; i < 4096; ++i)
        assert(sources.Bind("dormant." + std::to_string(i), {{10000.,10000.,0},0},
                            {"wheel", Kind::Wheel, {}, 5, 100}));
    assert(first.Signals[0].Id == "fixture.home.1" && first.Signals[1].Id == "fixture.home.2");
    const auto local = sources.Select({});
    assert(local.Count == 2 && local.Candidates == 4);
    assert(local.Signals[0].Gain == .5 && local.Signals[0].Type == Kind::River);
    assert(sources.Select({10000.,10000.,0}).Count == MaxVoices);
    assert(sources.Select({-10000.,-10000.,0}).Candidates == 0);
}

static void Invalid()
{
    Emitters sources;
    const double bad = std::numeric_limits<double>::quiet_NaN();
    const Emitter wheel{"wheel", Kind::Wheel, {}, 0, 100};
    assert(!sources.Bind("Bad", {}, wheel));
    assert(!sources.Bind("a", {}, {"", Kind::Wheel, {}, 0, 100}));
    assert(!sources.Bind("a", {{}, bad}, wheel));
    assert(!sources.Bind("a", {}, {"wheel", static_cast<Kind>(9), {}, 0, 100}));
    assert(!sources.Bind("a", {}, {"wheel", Kind::Wheel, {0,0,bad}, 0, 100}));
    assert(!sources.Bind("a", {}, {"wheel", Kind::Wheel, {}, -1, 100}));
    assert(!sources.Bind("a", {}, {"wheel", Kind::Wheel, {}, 100, 100}));
    assert(!sources.Bind("a", {}, {"wheel", Kind::Wheel, {}, 0, bad}));
    assert(!sources.Bind("a", {}, {"wheel", Kind::Wheel, {}, 0, 1.e8}));
    assert(sources.Bind("a.b", {}, wheel));
    assert(!sources.Bind("a.b", {}, wheel));
    assert(!sources.Bind("a", {}, {"b.wheel", Kind::River, {}, 0, 100}));
    assert(sources.Retire("a") == 0);
    assert(sources.Select({0,0,bad}).Candidates == 0);
    assert(sources.Select({}).Candidates == 1);
    assert(sources.Bind("a.b", {}, {"river", Kind::River, {}, 0, 100}));
    auto selected = sources.Select({});
    assert(sources.Retire(selected.Signals[0].Id.substr(0, 3)) == 2);
}

int main()
{
    static_assert(MaxVoices == 2);
    CopiesAndFalloff();
    Crowded(false);
    Crowded(true);
    Invalid();
}
