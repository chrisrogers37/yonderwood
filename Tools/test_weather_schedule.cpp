#include "../Game/Yonderwood/Source/Yonderwood/WeatherForecast.h"
#include "../Game/Yonderwood/Source/Yonderwood/ClimateImport.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <vector>

using namespace Farm::Weather;
using Farm::Climate::Catalog;
using Farm::Climate::Event;

constexpr std::uint64_t Seed = 61226;
constexpr auto Valley = "weather.valley";
constexpr auto Neighbor = "weather.neighbor";

// Independent pins for the ordinary valley-1 package, including the two trial places.
static const Catalog Ordinary{
    "valley-1",
    {{"climate.valley", 14400, 1200, {4500, 3000, 1500, 1000},
      {{{.15, 0, 0, .85}, {.8, 0, .08, 1}, {1, .85, .16, 1.35}, {.55, 0, .8, .55}}}}},
    {{Valley, "climate.valley"}, {"weather.home", "climate.valley"}, {Neighbor, "climate.valley"}},
    {{"valley.farm", Valley}, {"valley.glenoran", Valley},
     {"fixture.home", "weather.home"}, {"fixture.neighbor", Neighbor}}};

static bool Same(const Sample& a, const Sample& b)
{
    return a.Period == b.Period && a.Previous == b.Previous && a.Current == b.Current &&
           a.Next == b.Next && a.Blend == b.Blend && a.Cloud == b.Cloud &&
           a.Precipitation == b.Precipitation && a.Mist == b.Mist && a.Wind == b.Wind;
}

static void Examples()
{
    const auto sample = [](double second) { return At(Ordinary, Seed, Valley, second).value(); };
    const auto before = sample(57599), edge = sample(57600), after = sample(57601);
    assert(before.Period == 3 && before.Current == Event::Clear && before.Next == edge.Current);
    assert(edge.Period == 4 && edge.Previous == before.Current && edge.Current == Event::Overcast &&
           edge.Next == Event::Clear && edge.Blend == 0 && edge.Cloud == before.Cloud);
    assert(after.Period == 4 && after.Blend > 0 && after.Cloud > edge.Cloud);
    assert(Same(sample(60120), {4, Event::Clear, Event::Overcast, Event::Clear, 1, .8, 0, .08, 1}));
    assert(ForPlace(Ordinary, Seed, "fixture.home", 60120)->Current == Event::Overcast);
    assert(ForPlace(Ordinary, Seed, "fixture.neighbor", 60120)->Current == Event::Rain);
    assert(Same(sample(111600), {7, Event::Overcast, Event::Clear, Event::Clear, 1, .15, 0, 0, .85}));
    const auto distant = sample(365 * 86400. + 57600);
    assert(distant.Period == 2194);
    assert(Same(edge, sample(57600)));
    assert(Same(distant, sample(WorldSeconds(365 * 24. + 16))));
}

static void CheckCatalogChanges()
{
    Catalog shared = Ordinary;
    shared.Places.back().RegionId = "weather.home";
    Catalog rainy = Ordinary;
    rainy.Revision = "rain-test";
    auto wet = rainy.Profiles.front();
    wet.Id = "climate.rain";
    wet.Bins = {0, 0, 10000, 0};
    rainy.Profiles.push_back(wet);
    rainy.Regions.back().ProfileId = wet.Id;
    std::reverse(rainy.Places.begin(), rainy.Places.end());
    std::reverse(rainy.Regions.begin(), rainy.Regions.end());
    std::reverse(rainy.Profiles.begin(), rainy.Profiles.end());

    bool changed = false;
    for (int period = 0; period < 60; ++period)
    {
        const double time = period * 14400. + 600;
        const auto home = ForPlace(Ordinary, Seed, "fixture.home", time).value();
        assert(Same(home, ForPlace(shared, Seed, "fixture.neighbor", time).value()));
        assert(Same(home, ForPlace(rainy, Seed, "fixture.home", time).value()));
        assert(Same(At(Ordinary, Seed, Valley, time).value(), At(rainy, Seed, Valley, time).value()));
        const auto rain = ForPlace(rainy, Seed, "fixture.neighbor", time).value();
        assert(rain.Current == Event::Rain && rain.Blend == 1 && rain.Precipitation == .85);
        changed |= At(Ordinary, Seed, Neighbor, time)->Current != rain.Current;
    }
    assert(changed);
}

static void InvalidInputs()
{
    assert(!At(Ordinary, Seed, "valley.farm", 0));
    assert(!ForPlace(Ordinary, Seed, Valley, 0));
    assert(!ForPlace(Ordinary, Seed, "", 0));
    for (double bad : {-1., MaxWorldHours * 3600 + 1, std::numeric_limits<double>::infinity(),
                       std::numeric_limits<double>::quiet_NaN()})
        assert(!At(Ordinary, Seed, Valley, bad));
    Catalog broken = Ordinary;
    broken.Profiles.front().Bins[0] = 4501;
    assert(!At(broken, Seed, Valley, 0));
    broken.Profiles.front().Bins[0] = 4499;
    assert(!At(broken, Seed, Valley, 0));
}

static void Frequencies(std::string_view region, std::string_view place, std::array<int, 4> expected)
{
    constexpr std::uint64_t seeds[]{0, 1, 2, 42, Seed, 123456789, 2147483647, 4294967295};
    constexpr int periods = 365 * 6;
    std::array<int, 4> totals{};
    for (auto seed : seeds)
    {
        std::vector<Sample> forward;
        for (int p = 0; p < periods; ++p)
        {
            const auto s = At(Ordinary, seed, region, p * 14400. + 600).value();
            assert(s.Period == p);
            if (p) assert(s.Previous == forward.back().Current && s.Current == forward.back().Next);
            ++totals.at(static_cast<unsigned>(s.Current));
            forward.push_back(s);
        }
        // Repeat the same endpoints in reverse from the place instead of the region.
        for (int p = periods - 1; p >= 0; --p)
        {
            const auto s = ForPlace(Ordinary, seed, place, p * 14400. + 600).value();
            assert(Same(s, forward[p]));
            if (region == Valley)
                assert(Same(s, ForPlace(Ordinary, seed, "valley.glenoran", p * 14400. + 600).value()));
        }
    }
    assert(totals == expected);
    std::cout << region << " clear overcast rain mist:";
    for (int count : totals)
    {
        assert(count > 0);
        std::cout << ' ' << count;
    }
    std::cout << " / " << periods * std::size(seeds) << '\n';
}

// weather_observations.py supplies the observed absolute hours, never the observed event.
static int Observe(const Catalog& data, std::string_view place, const char* hours)
{
    char* end = nullptr;
    const double hour = std::strtod(hours, &end);
    if (end == hours || *end) return 2;
    const auto s = ForPlace(data, Seed, place, WorldSeconds(hour));
    if (!s) return 2;
    const auto* region = data.ForPlace(place);
    std::cout << Seed << ' ' << data.Revision << ' ' << region->Id << ' ' << region->ProfileId
              << ' ' << s->Period << ' ' << int(s->Previous) << ' ' << int(s->Current) << ' '
              << int(s->Next) << std::setprecision(17) << ' ' << s->Blend << ' ' << s->Cloud
              << ' ' << s->Precipitation << ' ' << s->Mist << ' ' << s->Wind << '\n';
    return 0;
}

int main(int argc, char** argv)
{
    if (argc == 4 && std::string_view(argv[1]) == "--sample") return Observe(Ordinary, argv[2], argv[3]);
    if (argc == 4 && std::string_view(argv[1]) == "--catalog")
    {
        const std::string json{std::istreambuf_iterator<char>(std::cin), {}};
        Catalog data;
        std::string error;
        if (!Farm::Climate::Import(json, data, error)) return 2;
        return Observe(data, argv[2], argv[3]);
    }
    if (argc != 1) return 2;
    Examples();
    CheckCatalogChanges();
    InvalidInputs();
    Frequencies(Valley, "valley.farm", {8094, 5186, 2502, 1738});
    Frequencies(Neighbor, "fixture.neighbor", {7860, 5230, 2663, 1767});
}
