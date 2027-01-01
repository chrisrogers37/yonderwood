#include "../Game/Yonderwood/Source/Yonderwood/PortableRecovery.h"
#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include "../Game/Yonderwood/Source/Yonderwood/PailOffer.h"
#include "../Game/Yonderwood/Source/Yonderwood/PailPlacement.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string_view>

namespace
{
using namespace Farm::Portable;
constexpr auto Home = "fixture.home";
constexpr auto Neighbor = "fixture.neighbor";
constexpr auto Well = "fixture.neighbor.yard.well";
constexpr auto BucketId = "fixture.home.pail.0";

std::string Fixture()
{
    std::ifstream input(std::filesystem::path(__FILE__).parent_path() / "fixtures/portable-world-v1.txt",
                        std::ios::binary);
    assert(input);
    return {std::istreambuf_iterator<char>(input), {}};
}

// Check against independently specified facts, including both pending keys.
// Comparing encodings alone would miss fields dropped by the writer and reader.
void Expect(const World& live, const World& expected)
{
    assert(live.Second == expected.Second);
    assert(live.Visitor.Place == expected.Visitor.Place);
    assert(live.Visitor.Berries == expected.Visitor.Berries);
    assert(live.Bucket.Id == expected.Bucket.Id);
    assert(live.Bucket.Rest == expected.Bucket.Rest);
    assert(live.Bucket.Full == expected.Bucket.Full);
    assert(live.Areas.size() == expected.Areas.size());
    for (const auto& [place, facts] : expected.Areas)
    {
        const auto& area = live.Areas.at(place);
        assert(area.Rings == facts.Rings && area.Dawns == facts.Dawns);
        assert(area.Last == facts.Last && area.Next == facts.Next);
    }
}

std::string Journey(const PlacesList& places)
{
    World expected{60120, {Home, 3}, {BucketId, "", true},
                   {{Home, {2, 1, "fixture.home.yard.bell/dawn/25200",
                                  "fixture.home.yard.bell/dawn/111600"}}}};
    Checkpoint slot;
    assert(slot.Record(expected, {}, {Home}, 1));
    const auto v1 = Fixture();
    assert(slot.LastGood() == v1);

    World live;
    assert(slot.Restore(v1, live, {}, places));
    expected.Areas.emplace(Neighbor, Area{0, 0, "", "fixture.neighbor.yard.bell/dawn/111600"});
    Expect(live, expected);
    assert(Cross(live, {}, Home, Neighbor));
    expected.Visitor.Place = Neighbor;
    Expect(live, expected);

    // Undo a set-down, a departure, a change to inventory and a missed dawn.
    assert(slot.Record(live, {}, places));
    const auto carried = slot.LastGood();
    assert(Rest(live, {}, Well));
    assert(Cross(live, {}, Neighbor, Home));
    live.Visitor.Berries = 0;
    live.Bucket.Full = false;
    assert(Advance(live, 111600));
    const auto changed = live;
    for (Activity busy : {Activity{true}, Activity{false, true}, Activity{false, false, true}})
    {
        assert(!slot.Record(live, busy, places));
        assert(!slot.Restore(carried, live, busy, places));
        assert(slot.LastGood() == carried);
        Expect(live, changed);
    }
    assert(slot.Restore(carried, live, {}, places));
    Expect(live, expected);

    assert(Rest(live, {}, Well));
    live.Areas.at(Neighbor).Rings = 7;
    live.Visitor.Berries += 2;
    assert(Advance(live, 111599));
    expected.Bucket.Rest = Well;
    expected.Areas.at(Neighbor).Rings = 7;
    expected.Visitor.Berries = 5;
    expected.Second = 111599;
    Expect(live, expected);
    assert(slot.Record(live, {}, places));
    const auto resting = slot.LastGood();

    assert(Lift(live, {}, BucketId));
    assert(Cross(live, {}, Neighbor, Home));
    live.Areas.at(Home).Rings = 18;
    live.Areas.at(Neighbor).Rings = 0;
    live.Bucket.Full = false;
    const auto beforeFailure = live;
    auto corrupt = v1;
    corrupt.at(corrupt.find("60120")) = '7';
    assert(!slot.Restore(corrupt, live, {}, places));
    Expect(live, beforeFailure);
    assert(slot.LastGood() == resting);
    assert(slot.Restore(slot.LastGood(), live, {}, places));
    Expect(live, expected);
    assert(!Rest(live, {}, Well));
    assert(Cross(live, {}, Neighbor, Home));
    assert(!Lift(live, {}, BucketId));
    assert(Cross(live, {}, Home, Neighbor));
    Expect(live, expected);

    assert(Advance(live, 111600));
    expected.Second = 111600;
    expected.Areas.at(Home) = {2, 2, "fixture.home.yard.bell/dawn/111600",
                                    "fixture.home.yard.bell/dawn/198000"};
    expected.Areas.at(Neighbor) = {7, 1, "fixture.neighbor.yard.bell/dawn/111600",
                                        "fixture.neighbor.yard.bell/dawn/198000"};
    Expect(live, expected);
    assert(slot.Record(live, {}, places));
    const PlacesList reversed{places.back(), places.front()};
    for (int i = 0; i < 3; ++i)
    {
        assert(Advance(live, 198000));
        assert(slot.Restore(slot.LastGood(), live, {}, reversed));
        assert(Advance(live, 111600));
        Expect(live, expected);
    }

    assert(Lift(live, {}, BucketId));
    assert(!Lift(live, {}, BucketId));
    assert(Cross(live, {}, Neighbor, Home));
    assert(Advance(live, 111601));
    expected.Second = 111601;
    expected.Bucket.Rest.clear();
    expected.Visitor.Place = Home;
    Expect(live, expected);
    assert(!Advance(live, 111600));
    assert(!Advance(live, 315360001));
    Expect(live, expected);
    assert(slot.Record(live, {}, places));
    return slot.LastGood();
}

// Independent control for the default assignments used by Life::AdvanceTo.
// The packaged restart check covers the controller that invokes them.
void OrdinaryOuting()
{
    Farm::PailPlacement pails;
    Farm::BucketMotion motion;
    assert(pails.Fill(1) && pails.RestAtWell(1));
    assert(pails.Occupant(-1) == 1);
    motion.Pickup(8.);
    assert(motion.QueueWhileLifting(8.1));
    pails = {};
    motion = {};
    assert(pails.At[0].Yard == 0 && pails.At[1].Yard == 1);
    assert(!pails.Full[0] && !pails.Full[1] && pails.Occupant(-1) == -1);
    assert(!motion.Active(8.1) && !motion.ReturnQueued && !motion.Loaded);
    assert(motion.Kind == Farm::BucketMotion::Action::None);
    const int occupant = pails.Occupant(-1);
    assert(!Farm::DecidePailOffer(Farm::Aim::PailRest, occupant, -1, false, false, occupant, false).Available);
    const auto offer = Farm::DecidePailOffer(Farm::Aim::Pail, 1, -1, false, false, occupant, false);
    assert(offer.Available && std::string_view(offer.Verb) == "Take the bucket");
}
}

int main()
{
    OrdinaryOuting();
    const auto result = Journey({Home, Neighbor});
    assert(Journey({Neighbor, Home}) == result);
    OrdinaryOuting();
}
