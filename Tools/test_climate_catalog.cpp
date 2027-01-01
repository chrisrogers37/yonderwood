#include "../Game/Yonderwood/Source/Yonderwood/ClimateCatalog.h"

#include <algorithm>
#include <cassert>
#include <cstddef>

using namespace Farm::Climate;

static_assert(static_cast<unsigned>(Event::Clear) == 0);
static_assert(static_cast<unsigned>(Event::Overcast) == 1);
static_assert(static_cast<unsigned>(Event::Rain) == 2);
static_assert(static_cast<unsigned>(Event::Mist) == 3);

static void CheckBindings(const Catalog& Data)
{
    const Region* Valley = Data.ForPlace("valley.farm");
    assert(Valley && Valley->Id == "weather.valley");
    assert(Data.ForPlace("valley.glenoran") == Valley);

    const Region* Home = Data.ForPlace("fixture.home");
    const Region* Neighbor = Data.ForPlace("fixture.neighbor");
    assert(Home && Home->Id == "weather.home");
    assert(Neighbor && Neighbor->Id == "weather.neighbor");

    const Profile* Local = Data.ForRegion(Valley->Id);
    assert(Local && Local->Id == "climate.valley");
    assert(Data.ForRegion(Home->Id) == Local);
    assert(Local->PeriodSeconds == 14400 && Local->TransitionSeconds == 1200);
    constexpr unsigned Edges[] = {0, 4500, 7500, 9000, 10000};
    for (std::size_t Index = 0; Index < Local->Bins.size(); ++Index)
        assert(Local->Bins[Index] == Edges[Index + 1] - Edges[Index]);
    assert(Local->Conditions[static_cast<unsigned>(Event::Rain)].Precipitation == 0.85);

    const Profile* Other = Data.ForRegion(Neighbor->Id);
    assert(Other && Other->Id == "climate.rain");
    assert(Other->Bins[static_cast<unsigned>(Event::Rain)] == 10000);
}

int main()
{
    Catalog Data{
        "trial-1",
        {{"climate.valley", 14400, 1200, {4500, 3000, 1500, 1000},
          {{{0.15, 0, 0, 0.85}, {0.8, 0, 0.08, 1}, {1, 0.85, 0.16, 1.35}, {0.55, 0, 0.8, 0.55}}}},
         {"climate.rain", 86400, 1200, {0, 0, 10000, 0}, {}}},
        {{"weather.home", "climate.valley"}, {"weather.neighbor", "climate.rain"},
         {"weather.valley", "climate.valley"}},
        {{"fixture.home", "weather.home"}, {"fixture.neighbor", "weather.neighbor"},
         {"valley.farm", "weather.valley"}, {"valley.glenoran", "weather.valley"}}};

    CheckBindings(Data);
    std::reverse(Data.Places.begin(), Data.Places.end());
    std::reverse(Data.Profiles.begin(), Data.Profiles.end());
    std::reverse(Data.Regions.begin(), Data.Regions.end());
    CheckBindings(Data);

    assert(!Data.ForPlace("fixture"));
    assert(!Data.ForRegion("climate.valley"));
    Data.Places.push_back({"fixture.lost", "weather.missing"});
    Data.Regions.push_back({"weather.lost", "climate.missing"});
    assert(!Data.ForPlace("fixture.lost"));
    assert(!Data.ForRegion("weather.lost"));
}
