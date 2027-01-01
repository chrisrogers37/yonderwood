#include "../Game/Yonderwood/Source/Yonderwood/PortableFixture.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace
{
using namespace Farm::Portable;

std::string Run(Farm::Places::Frame pose)
{
    const auto first = TrialPlaces(false, {}, pose);
    const auto both = TrialPlaces(true, {}, pose);
    const Activity active{true, false, false};
    Farm::PailPlacement pails;
    Trial trip;
    assert(pails.Fill(0));
    assert(!trip.RecordFirst(first, active, 2, 0, pails));
    assert(!trip.RecordFirst(first, {}, 2, 1, pails));
    auto conflict = pails;
    conflict.At[1] = {Farm::PailPlacement::Well};
    assert(!trip.RecordFirst(first, {}, 2, 0, conflict) && trip.Saved().empty());
    assert(trip.RecordFirst(first, {}, 2, 0, pails));
    std::ifstream stream(std::filesystem::path(__FILE__).parent_path() / "fixtures/portable-world-v1.txt",
                         std::ios::binary);
    const std::string bytes{std::istreambuf_iterator<char>(stream), {}};
    assert(stream && trip.Saved() == bytes && !trip.Travel({}));
    assert(trip.Load(both, {}, trip.Saved()));
    assert(trip.Expanded() && !trip.Away());
    // A fresh two-area trial created at the same endpoint has no historical
    // deliveries. Both versions use the same absolute next event.
    World fresh;
    fresh.Second = 60120;
    fresh.Visitor = trip.State().Visitor;
    fresh.Bucket = trip.State().Bucket;
    assert(AddArea(fresh, HomeId) && AddArea(fresh, NeighborId));
    Trial newTrip;
    assert(newTrip.Load(both, {}, Encode(fresh)));
    assert(newTrip.State().Areas.at(HomeId).Dawns == 0);
    assert(newTrip.State().Areas.at(HomeId).Next == trip.State().Areas.at(HomeId).Next);
    assert(newTrip.AdvanceTo({}, 111600));
    assert(newTrip.State().Areas.at(HomeId).Dawns == 1 && newTrip.State().Areas.at(NeighborId).Dawns == 1);
    assert(!trip.Travel({false, true, false}) && !trip.Away());
    assert(trip.Travel({}) && trip.Away());
    const auto* bell = trip.NeighborObject("yard.bell");
    assert(bell && bell->Type == Farm::Places::Kind::Bell);
    const auto approach = pose.Local(pose.ObjectPoint(bell->At, bell->Yaw, {155, 0, 0}));
    assert(std::abs(approach.X) < 1e-8 && std::abs(approach.Y - 62) < 1e-8);
    const auto rest = trip.NeighborSocket("yard.well");
    const auto local = pose.Local(rest);
    assert(std::abs(local.X - 135) < 1e-8 && std::abs(local.Y) < 1e-8);
    // VillageStreet::Well builds the south cap on course 4 at full wear.
    // Barn's pail rests at local zero. Compare with the actual top face.
    constexpr double southCap = 19. * 4 - 3. + (18.7 - 1.3);
    assert(std::abs(local.Z - southCap) < 1e-8);
    assert(pails.RestAtWell(0));
    assert(!trip.Observe(active, -1, pails) && trip.State().Bucket.Rest.empty());
    conflict.At[0] = {Farm::PailPlacement::Well};
    assert(!trip.Observe({}, -1, conflict) && trip.State().Bucket.Rest.empty());
    assert(trip.Saved() == bytes);
    assert(trip.Observe({}, -1, pails));
    assert(trip.Ring() && trip.AdvanceTo({}, 111599));
    assert(trip.State().Areas.at(HomeId).Dawns == 1 && trip.State().Areas.at(NeighborId).Dawns == 0);
    assert(trip.AdvanceTo({}, 111600));
    assert(trip.Record({}));
    const auto saved = trip.Saved();
    assert(trip.Ring() && trip.Observe({}, 0, pails));
    const auto before = Encode(trip.State());
    assert(before != saved && trip.State().Bucket.Rest.empty());

    // Correct checksum and valid syntax do not establish that an object
    // exists. Preserve both the changed state and the prior restore point.
    auto wrong = trip.State();
    wrong.Bucket.Id = "fixture.neighbor.pail.0";
    assert(!Encode(wrong).empty() && !trip.Load(both, {}, Encode(wrong)));
    auto reject = [&](const Farm::Places::Region& bad)
    {
        assert(!trip.Load(bad, {}, saved));
        assert(trip.Saved() == saved && Encode(trip.State()) == before);
    };
    auto missing = both;
    missing.Places.front().Objects.pop_back();
    assert(!missing.Places.front().Objects.empty());
    reject(missing);
    auto swapped = both;
    swapped.Places.front().Objects.at(1).Type = Farm::Places::Kind::GardenWell;
    reject(swapped);
    swapped = both;
    swapped.Places.back().Objects.at(1).Type = Farm::Places::Kind::DecorativeWell;
    reject(swapped);
    auto duplicate = both;
    duplicate.Places.front().Objects.push_back(duplicate.Places.back().Objects.back());
    reject(duplicate);
    assert(!trip.Load(duplicate, {}, Encode(wrong)));
    duplicate.Places.front().Objects.back().Id = "pail.1";
    reject(duplicate);
    duplicate = both;
    duplicate.Places.back().Objects.push_back({"other", Farm::Places::Kind::Pail, {}, 0});
    reject(duplicate);
    auto broken = both;
    broken.Crossings.clear();
    reject(broken);
    assert(!trip.Load(both, active, saved));
    assert(!trip.Load(both, {}, saved.substr(0, saved.size() - 1)));
    assert(Encode(trip.State()) == before && trip.Saved() == saved);
    assert(trip.Load(both, {}, trip.Saved()));
    assert(trip.AdvanceTo({}, 111600) && Encode(trip.State()) == saved);
    Trial later = trip;
    assert(later.AdvanceTo({}, 198000));
    assert(later.State().Areas.at(HomeId).Dawns == 3 && later.State().Areas.at(NeighborId).Dawns == 2);
    assert(later.State().Areas.at(NeighborId).Last == "fixture.neighbor.yard.bell/dawn/198000");
    assert(later.State().Areas.at(HomeId).Next == "fixture.home.yard.bell/dawn/284400");
    assert(later.AdvanceTo({}, 198000) && later.State().Areas.at(HomeId).Dawns == 3);
    assert(trip.Travel({}) && !trip.Away() && !trip.Observe({}, 0, pails));
    assert(trip.Travel({}) && trip.Observe({}, 0, pails));
    assert(trip.Travel({}) && !trip.Away());
    assert(trip.State().Bucket.Full && trip.State().Bucket.Rest.empty());
    assert(trip.State().Areas.at(HomeId).Rings == 2);
    assert(trip.State().Areas.at(NeighborId).Rings == 1);
    assert(trip.State().Areas.at(HomeId).Dawns == 2);
    assert(trip.State().Areas.at(NeighborId).Dawns == 1);
    assert(trip.Record({}));
    return trip.Saved();
}
}

int main()
{
    const auto reference = Run({{-13880, -299, -560}, 90});
    assert(Run({{1200, 900, 80}, -35}) == reference);
    assert(Run({}) == reference);
}
