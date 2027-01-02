#include "../Game/Yonderwood/Source/Yonderwood/ClimateCrossing.h"
#include "../Game/Yonderwood/Source/Yonderwood/SettlementTrial.h"
#include <cassert>
#include <iostream>
#include <limits>
#include <tuple>

namespace
{
using namespace Farm;
using Climate::Environment;
constexpr std::uint64_t Seed = 61226;

auto Events(const Weather::Sample& s)
{
    return std::make_tuple(s.Period, s.Previous, s.Current, s.Next, s.Blend,
                           s.Cloud, s.Precipitation, s.Mist, s.Wind);
}

bool Same(Environment a, Environment b)
{
    return a.Cloud == b.Cloud && a.Precipitation == b.Precipitation &&
           a.Mist == b.Mist && a.Wind == b.Wind;
}

// Use different clocks to catch a blend that applies one side's period to both.
// The data and continuity tests separately exercise the actual packaged profiles.
Climate::Catalog TestData(bool shared)
{
    Climate::Profile first{"climate.one", 14400, 1200, {4500,3000,1500,1000},
                           {{{.15,0,0,.85}, {.8,0,.08,1}, {1,.85,.16,1.35}, {.55,0,.8,.55}}}};
    auto second = first;
    second.Id = "climate.two";
    second.PeriodSeconds = 7200;
    second.Bins = {0,0,10000,0};
    return {"test-1", {first, second}, {{"weather.home",first.Id}, {"weather.neighbor",second.Id}},
            {{Portable::HomeId,"weather.home"}, {Portable::NeighborId,shared?"weather.home":"weather.neighbor"}}};
}

void Check(Places::Frame pose, bool reverse, bool shared)
{
    Settlement::Trial trial;
    assert(trial.Start(pose, 1, reverse, Seed, [](Places::Vec){ return true; }));
    const auto& registry = trial.Street.Registry;
    auto data = TestData(shared);
    using Climate::CrossingWeather;
    auto pair = CrossingWeather::Open(registry, Portable::RoadId, data, Seed, 16.7);
    assert(pair && pair->SampleCount() == (shared ? 1 : 2));
    assert((&pair->A() == &pair->B()) == shared);
    assert(!CrossingWeather::Open(registry, "missing", data, Seed, 16.7));
    const auto saved = Portable::Encode(trial.State());
    const auto a = pose.World({500, 0, 0}), b = pose.World({-500, 0, 0});
    const auto middle = pose.World({0, 0, 0});
    assert(pair->Weight(a) == 0 && pair->Weight(b) == 1 && pair->Weight(middle) == .5);
    for (const double seconds : {60120., 71999., 72000., 72600., 111599., 111600., 198000., 60120.})
    {
        assert(pair->Update(data, Seed, seconds/3600.));
        const auto home = Weather::ForPlace(data, Seed, Portable::HomeId, seconds);
        const auto away = Weather::ForPlace(data, Seed, Portable::NeighborId, seconds);
        assert(home && away && Events(pair->A()) == Events(*home) && Events(pair->B()) == Events(*away));
        assert(Same(pair->At(a), ValleyWeather::Channels(*home)));
        assert(Same(pair->At(b), ValleyWeather::Channels(*away)));
        for (int x = -500; x <= 500; x += 5)
        {
            const auto at = pose.World({double(x), 37, 140});
            const auto t = pair->Weight(at);
            assert(std::abs(t - Climate::AcrossWeight(-x)) < 1.e-12);
            if (shared) assert(Same(pair->At(at), pair->At(a)));
            else assert(Same(pair->At(at), Climate::AcrossBlend(pair->At(a), pair->At(b), t)));
        }
        assert(Events(pair->A()) == Events(*home) && Events(pair->B()) == Events(*away));
    }
    const auto before = pair->At(middle);
    auto changed = data;
    assert(!pair->Update(changed, Seed, 55.)); // Even an equal revision cannot rebind cached pointers.
    changed.Revision += "-next";
    assert(!pair->Update(changed, Seed, 55.));
    // A revision mismatch on the original source also blocks a load.
    data.Revision += "-next";
    assert(!pair->Matches(data, Seed) && !pair->Update(data, Seed, 55.));
    data.Revision = "test-1";
    assert(pair->Matches(data, Seed));
    assert(!pair->Update(data, Seed + 1, 55.));
    assert(!pair->Update(data, Seed, std::numeric_limits<double>::quiet_NaN()));
    changed.Places.pop_back();
    assert(!CrossingWeather::Open(registry, Portable::RoadId, changed, Seed, 16.7));
    assert(Same(before, pair->At(middle)) && pair->A().Period == 4);
    assert(Portable::Encode(trial.State()) == saved && trial.Crossings() == 0);

    // Swap A and B (including which end of the polyline meets the seam).
    auto region = trial.Street.Visible;
    auto& road = region.Crossings.front();
    std::swap(road.A, road.B);
    Places::Registry swapped;
    assert(swapped.Load(region));
    auto other = CrossingWeather::Open(swapped, road.Id, data, Seed, 16.7);
    assert(other && Same(other->At(a), pair->At(a)) && Same(other->At(b), pair->At(b)));
    assert(Same(other->At(middle), before) && other->Weight(a) == 1);
}

void Scale(int count, bool last)
{
    const auto base = TestData(false);
    auto data = Climate::ScaleTrial(base, Portable::NeighborId, count, last);
    assert(data && data->Places.size() == base.Places.size() + count);
    assert(data->Regions.size() == base.Regions.size() + count);
    assert(data->Profiles.size() == base.Profiles.size() + count);
    const auto& binding = last ? data->Places.back() : data->Places.front();
    assert(binding.PlaceId == Portable::NeighborId);
    assert((last ? data->Regions.back() : data->Regions.front()).Id == binding.RegionId);
    assert((last ? data->Profiles.back() : data->Profiles.front()).Id == "climate.two");
    assert(!Climate::ScaleTrial(base, "absent", count, last));
    assert(!Climate::ScaleTrial(base, Portable::HomeId, 0, last));

    Settlement::Trial walk;
    assert(walk.Start({}, 1, false, Seed, [](Places::Vec){ return true; }));
    auto pair = Climate::CrossingWeather::Open(walk.Street.Registry, Portable::RoadId, *data, Seed, 16.7);
    assert(pair && pair->SampleCount() == 2 && !pair->ForPlace("not.registered"));
    assert(!pair->RegionFor("not.registered"));
    assert(walk.Save(false));
    Weather::Endpoint loaded;
    for (int pass = 0; pass < 40; ++pass)
    {
        const int sign = pass % 2 ? -1 : 1;
        assert(walk.Move({3.*sign,0,0}, {-3.*sign,0,0}));
        const auto& place = walk.State().Visitor.Place;
        const auto expected = Weather::ForPlace(base, Seed, place, walk.State().Second);
        assert(expected);
        const auto* local = pair->ForPlace(place);
        const auto* region = data->ForPlace(place);
        assert(local && Events(*local) == Events(*expected));
        if (sign > 0)
        {
            assert(!walk.Restore(false)); // The saved outing is on the other side.
            assert(!loaded.Update(*data, Seed, "absent", 16.7));
            assert(walk.State().Visitor.Place == Portable::NeighborId);
        }
        for (int read = 0; read < 256; ++read)
        {
            assert(loaded.Update(*data, Seed, place, 16.7));
            assert(pair->RegionFor(place) == region && pair->ForPlace(place) == local);
            assert(Events(loaded.Read()) == Events(*expected));
            assert(Same(pair->At({-320.*sign,0,0}), ValleyWeather::Channels(*expected)));
        }
        assert(!loaded.Update(*data, Seed, "missing.place", 55.));
        assert(Events(loaded.Read()) == Events(*expected));
        assert(!pair->Update(*data, Seed, -1.) && Events(*local) == Events(*expected));
        assert(!pair->Update(*data, Seed+1, 55.) && Events(*local) == Events(*expected));
    }
    assert(walk.Crossings() == 40 && walk.Restore(false));
    assert(pair->Update(*data, Seed, walk.State().Second / 3600.));
    assert(pair->ForPlace(walk.State().Visitor.Place) == &pair->A());
}
}

int main()
{
    for (bool shared : {false, true})
        for (bool reverse : {false, true})
            for (auto pose : {Places::Frame{}, Places::Frame{{-14900,-650,-560},90},
                              Places::Frame{{624,-91,27},-31}})
                Check(pose, reverse, shared);
    for (int count : {1, 10, 100})
        for (bool last : {false, true}) Scale(count, last);
    std::cout << "12 layouts, 8 times, 201 positions each. 6 scale runs, 61440 repeated reads passed\n";
}
