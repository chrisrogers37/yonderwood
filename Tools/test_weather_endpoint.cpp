#include "../Game/Yonderwood/Source/Yonderwood/OutingClock.h"
#include "../Game/Yonderwood/Source/Yonderwood/PortableRecovery.h"
#include "../Game/Yonderwood/Source/Yonderwood/WeatherEndpoint.h"
#include <cassert>
#include <limits>
#include <string>

namespace
{
using namespace Farm;
using namespace Farm::Weather;
constexpr std::uint64_t Seed = 61226;
const Climate::Catalog Valley{
    "valley-1",
    {{"climate.valley", 14400, 1200, {4500, 3000, 1500, 1000},
      {{{0.15, 0, 0, 0.85}, {0.8, 0, 0.08, 1}, {1, 0.85, 0.16, 1.35}, {0.55, 0, 0.8, 0.55}}}}},
    {{"weather.valley", "climate.valley"}, {"weather.home", "climate.valley"},
     {"weather.neighbor", "climate.valley"}},
    {{"valley.farm", "weather.valley"}, {"valley.glenoran", "weather.valley"},
     {"fixture.home", "weather.home"}, {"fixture.neighbor", "weather.neighbor"}}};

void Expect(const Sample& a, const Sample& b)
{
    assert(a.Period == b.Period && a.Previous == b.Previous && a.Current == b.Current && a.Next == b.Next);
    assert(a.Blend == b.Blend && a.Cloud == b.Cloud && a.Precipitation == b.Precipitation);
    assert(a.Mist == b.Mist && a.Wind == b.Wind);
}

void Walk(int hz)
{
    Distant::WorldSum clock;
    Endpoint live;
    double hour = 15.;
    assert(live.Update(Valley, Seed, std::string("valley.farm"), hour));
    const auto step = Distant::Step(1. / hz, 12., false, false);
    // Cross 16:00 and reach the midpoint of the clear to overcast transition.
    for (int frame = 1; frame <= 350 * hz; ++frame)
    {
        hour = clock.Add(hour, step.WorldHours);
        assert(live.Update(Valley, Seed, "valley.glenoran", hour));
        if (frame % hz == 0)
            Expect(live.Read(), ForPlace(Valley, Seed, "valley.farm", 54000 + 12 * (frame / hz)).value());
    }
    const auto walked = live.Read();
    assert(walked.Period == 4 && walked.Blend == 0.5);
    Endpoint waited;
    assert(waited.Update(Valley, Seed, "valley.farm", 0.));
    assert(waited.Update(Valley, Seed, "valley.farm", 58200. / 3600.));
    Expect(walked, waited.Read());

    const auto paused = Distant::Step(1. / hz, 12., false, true);
    const auto frozen = Distant::Step(1. / hz, 0., false, false);
    assert(paused.ActiveSeconds == 0. && frozen.ActiveSeconds > 0.);
    for (auto tick : {paused, frozen})
    {
        hour = clock.Add(hour, tick.WorldHours);
        assert(live.Update(Valley, Seed, "valley.farm", hour));
        Expect(walked, live.Read());
    }
}

void Restore()
{
    using namespace Farm::Portable;
    const PlacesList places{"fixture.home", "fixture.neighbor"};
    World world{60120, {"fixture.home", 3}, {"fixture.home.pail.0", "", true},
                {{"fixture.home", {2, 1, "fixture.home.yard.bell/dawn/25200",
                                   "fixture.home.yard.bell/dawn/111600"}}}};
    Checkpoint slot;
    assert(slot.Record(world, {}, {"fixture.home"}, 1));
    assert(slot.Restore(slot.LastGood(), world, {}, places));
    const auto update = [&](Endpoint& forecast) {
        return forecast.Update(Valley, Seed, world.Visitor.Place, world.Second / 3600.);
    };
    Endpoint live;
    assert(update(live));
    const auto home = live.Read();
    assert(home.Period == 4 && home.Current == Climate::Event::Overcast);
    assert(Cross(world, {}, "fixture.home", "fixture.neighbor"));
    assert(update(live) && live.Read().Current == Climate::Event::Rain);
    assert(Advance(world, 315360000));
    assert(update(live));
    Expect(live.Read(), ForPlace(Valley, Seed, "fixture.neighbor", world.Second).value());
    assert(slot.Restore(slot.LastGood(), world, {}, places));
    assert(update(live));
    Expect(home, live.Read());
    Endpoint restarted;
    assert(update(restarted));
    Expect(home, restarted.Read());
}

// Count calls at the catalog boundary, without timing noise or production counters.
struct CountedCatalog : Climate::Catalog
{
    mutable int PlacesRead = 0, ProfilesRead = 0;
    const Climate::Region* ForPlace(std::string_view id) const
    {
        ++PlacesRead;
        return Catalog::ForPlace(id);
    }
    const Climate::Profile* ForRegion(std::string_view id) const
    {
        ++ProfilesRead;
        return Catalog::ForRegion(id);
    }
};

void BindingCost(int count)
{
    CountedCatalog catalog;
    catalog.Revision = Valley.Revision;
    for (int i = 0; i < count; ++i)
    {
        const auto id = std::to_string(i);
        catalog.Places.push_back({"site." + id, "weather." + id});
        catalog.Regions.push_back({"weather." + id, "climate." + id});
        catalog.Profiles.push_back(Valley.Profiles.front());
        catalog.Profiles.back().Id = "climate." + id;
    }
    const auto id = "site." + std::to_string(count - 1);
    Endpoint live;
    assert(live.Update(catalog, Seed, std::string(id), 15.));
    assert(catalog.PlacesRead == 1 && catalog.ProfilesRead == 1);
    for (int i = 0; i < 10000; ++i)
        assert(live.Update(catalog, Seed, id, 15. + i / 10000.));
    for (double hour : {16., 876000., 15.})
        assert(live.Update(catalog, Seed, id, hour));
    assert(catalog.PlacesRead == 1 && catalog.ProfilesRead == 1);

    const auto old = live.Read();
    assert(!live.Update(catalog, Seed + 1, "missing", 31.));
    assert(!live.Update(Valley, Seed, "fixture.home", -1.));
    Expect(live.Read(), old);
    assert(live.Update(catalog, Seed, id, 15.));
    assert(catalog.PlacesRead == 2 && catalog.ProfilesRead == 1);
    Expect(live.Read(), old);
}

void Invalidation()
{
    auto rain = Valley;
    rain.Profiles.front().Bins = {0, 0, 10000, 0};
    auto invalid = Valley;
    invalid.Profiles.front().Bins = {};
    Endpoint live;
    for (double second : {57599., 57600., 57601., 57599., 0., 315360000., 58200.})
    {
        assert(live.Update(Valley, Seed, "valley.farm", second / 3600.));
        Expect(live.Read(), At(Valley, Seed, "weather.valley", second).value());
    }
    assert(live.Update(Valley, Seed + 1, "valley.farm", 58200. / 3600.));
    Expect(live.Read(), At(Valley, Seed + 1, "weather.valley", 58200.).value());
    assert(live.Update(rain, Seed + 1, "valley.farm", 58200. / 3600.));
    assert(live.Read().Current == Climate::Event::Rain && live.Read().Blend == 1.);
    assert(!live.Update(invalid, Seed + 1, "valley.farm", 58200. / 3600.));
    assert(!live.Update(Valley, Seed, "missing", 0.));
    assert(!live.Update(rain, Seed + 1, "valley.farm", -1.));
    assert(!live.Update(Valley, Seed, "valley.farm", std::numeric_limits<double>::quiet_NaN()));
    assert(live.Update(Valley, Seed, "valley.farm", 16.));
    Expect(live.Read(), At(Valley, Seed, "weather.valley", 57600.).value());
}
}

int main()
{
    assert(Valley.Revision == "valley-1");
    for (int hz : {30, 60, 120}) Walk(hz);
    for (int count : {1, 100}) BindingCost(count);
    Restore();
    Invalidation();
}
