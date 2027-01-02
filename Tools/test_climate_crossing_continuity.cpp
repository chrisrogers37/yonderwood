#include "SettlementTrial.h"
#include "ClimateImport.h"
#include "WeatherEndpoint.h"
#include "WeatherForecast.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <tuple>

namespace
{
using namespace Farm;
using Portable::HomeId;
using Portable::NeighborId;
using Settlement::Trial;

// The portable outing stores the committed second. The caller keeps the
// same seed and immutable imported revision for the whole replay.
constexpr std::uint64_t Seed = 61226;

auto Fields(Weather::Sample s)
{
    return std::make_tuple(s.Period, s.Previous, s.Current, s.Next, s.Blend,
                           s.Cloud, s.Precipitation, s.Mist, s.Wind);
}

auto Observe(const Trial& walk, const Climate::Catalog& data, Weather::Endpoint& local)
{
    const auto& state = walk.State();
    const auto home = Weather::ForPlace(data, Seed, HomeId, state.Second);
    const auto away = Weather::ForPlace(data, Seed, NeighborId, state.Second);
    assert(home && away && home->Period == state.Second / 14400 && away->Period == home->Period);
    if (data.ForPlace(HomeId) == data.ForPlace(NeighborId))
        assert(Fields(*home) == Fields(*away));
    else
        assert(away->Current == Climate::Event::Rain);
    assert(local.Update(data, Seed, state.Visitor.Place, state.Second / 3600.));
    assert(Fields(local.Read()) == Fields(state.Visitor.Place == HomeId ? *home : *away));
    const auto bytes = Portable::Encode(state);
    assert(!bytes.empty());
    return std::make_tuple(bytes, Fields(*home), Fields(*away));
}

void Cross(Trial& walk)
{
    const double x = walk.State().Visitor.Place == HomeId ? 3 : -3;
    assert(walk.Move({x, 0, 0}, {-x, 0, 0}));
    assert(walk.State().Visitor.Place == (x > 0 ? NeighborId : HomeId));
}

void Check(const Climate::Catalog& data, bool reverse, std::int64_t second, int dawns)
{
    Trial direct, steps;
    for (auto* walk : {&direct, &steps})
        assert(walk->Start({}, 1, reverse, Seed, [](Places::Vec){return true;}));

    Weather::Endpoint waiting, moving;
    assert(direct.AdvanceTo(second));
    const auto expected = Observe(direct, data, waiting);
    for (const auto& [place, area] : direct.State().Areas)
    {
        const auto prefix = place + ".yard.bell/dawn/";
        assert(area.Dawns == dawns && area.Rings == 0);
        assert(area.Last == (dawns ? prefix + std::to_string(25200 + dawns * 86400) : ""));
        assert(area.Next == prefix + std::to_string(111600 + dawns * 86400));
    }

    // Cross, stay away through intervening forecast changes, and return.
    Observe(steps, data, moving);
    Cross(steps);
    Observe(steps, data, moving);
    for (auto t = steps.State().Second + 300; t < second; t += 300)
    {
        assert(steps.AdvanceTo(t));
        Observe(steps, data, moving);
    }
    assert(steps.AdvanceTo(second));
    const auto away = Observe(steps, data, moving);
    Cross(steps);
    assert(Observe(steps, data, moving) == expected);

    // Save each side in turn. An invalid restore cannot rewind the clock,
    // change sides, or destroy the good slot. Tomorrow has the same clock face.
    for (const auto* saved : {&expected, &away})
    {
        assert(steps.Save(false));
        Cross(steps);
        const auto other = Observe(steps, data, moving);
        assert(!steps.Restore(false) && Observe(steps, data, moving) == other);
        Cross(steps);
        assert(steps.AdvanceTo(second + 86400));
        const auto tomorrow = Observe(steps, data, moving);
        assert(moving.Read().Period == second / 14400 + 6);
        assert(!steps.Restore(true) && Observe(steps, data, moving) == tomorrow);
        assert(steps.Restore(false) && Observe(steps, data, moving) == *saved);
        assert(steps.AdvanceTo(second) && Observe(steps, data, moving) == *saved);
        assert(steps.AdvanceTo(second + 86400) && Observe(steps, data, moving) == tomorrow);
        assert(steps.Restore(false));
        Cross(steps);
    }

    Portable::Trial load;
    const auto& bytes = std::get<0>(expected);
    assert(load.Load(steps.Street.Visible, {}, bytes));
    assert(load.Travel({}) && load.Ring() && load.Record({}));
    const auto struck = load.Saved();
    assert(load.Travel({}) && load.AdvanceTo({}, second + 86400));
    const auto before = Portable::Encode(load.State());
    assert(!load.Load(steps.Street.Visible, {}, bytes.substr(0, bytes.size() / 2)));
    assert(load.Saved() == struck && Portable::Encode(load.State()) == before);
    assert(load.Load(steps.Street.Visible, {}, struck));
    assert(load.State().Areas.at(NeighborId).Rings == 1 && load.State().Areas.at(HomeId).Rings == 0);
    assert(load.Travel({}) && load.AdvanceTo({}, second + 86400));
    assert(Portable::Encode(load.State()) == before);
}

void Run(const char* path, const char* revision)
{
    std::ifstream file(path);
    assert(file);
    Climate::Catalog data;
    std::string error;
    const std::string json{std::istreambuf_iterator<char>(file), {}};
    assert(Climate::Import(json, data, error) && data.Revision == revision);
    const bool shared = data.Revision == "crossing-shared-1";
    assert((data.ForPlace(HomeId) == data.ForPlace(NeighborId)) == shared);
    for (bool reverse : {false, true})
    {
        Check(data, reverse, 111599, 0);
        Check(data, reverse, 111600, 1);
        Check(data, reverse, 198000, 2);
    }
    std::cout << revision << " seed " << Seed << " both orders at 111599, 111600, 198000 passed\n";
}
}

int main(int argc, char** argv)
{
    assert(argc == 3);
    Run(argv[1], "crossing-1");
    Run(argv[2], "crossing-shared-1");
}
