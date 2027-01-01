#include "../Game/Yonderwood/Source/Yonderwood/PortableCodec.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace Farm::Portable;

static std::string Fixture()
{
    const auto file = std::filesystem::path(__FILE__).parent_path() / "fixtures/portable-world-v1.txt";
    std::ifstream input(file, std::ios::binary);
    assert(input);
    return {std::istreambuf_iterator<char>(input), {}};
}

// Recompute after damage to exercise semantic and structural checks independently.
static std::string Checked(const std::string& body)
{
    return body + "check " + std::to_string(Codec::Checksum(body)) + "\n";
}

static void Migration(const std::string& bytes)
{
    const std::string home = "fixture.home", neighbor = "fixture.neighbor";
    World state;
    assert(Decode(bytes, {home}, state));
    assert(state.Second == 60120 && state.Visitor.Place == home && state.Visitor.Berries == 3);
    assert(state.Bucket.Id == "fixture.home.pail.0" && state.Bucket.Full && state.Bucket.Rest.empty());
    assert(state.Areas.at(home).Rings == 2 && state.Areas.at(home).Dawns == 1);
    assert(Encode(state, 1) == bytes);
    assert(Encode(state, 3).empty());
    const auto singleV2 = Encode(state);
    assert(!Decode(singleV2, {home, neighbor}, state));
    assert(Encode(state, 1) == bytes);

    // Only permanent IDs cross this boundary. Renaming the visible places and
    // reversing their registration cannot change the migrated records.
    struct Display { std::string Id, Label; };
    Display farm{home, "Farm"}, town{neighbor, "Village"};
    assert(Decode(bytes, {farm.Id, town.Id}, state));
    assert(Encode(state, 1).empty());
    const auto migrated = Encode(state);
    farm.Label = "Old field";
    town.Label = "Town";
    assert(Decode(bytes, {town.Id, farm.Id}, state));
    assert(Encode(state) == migrated);
    const auto& added = state.Areas.at(neighbor);
    assert(added.Rings == 0 && added.Dawns == 0 && added.Last.empty());
    assert(added.Next == "fixture.neighbor.yard.bell/dawn/111600");
    World original = state;
    original.Areas.erase(neighbor);
    assert(Encode(original, 1) == bytes);

    state.Visitor.Place = neighbor;
    state.Bucket.Rest = neighbor + ".yard.well";
    state.Bucket.Full = false;
    state.Areas.at(neighbor).Rings = 7;
    assert(Advance(state, 111600));
    const auto changed = Encode(state);
    World restored;
    assert(Decode(changed, {neighbor, home}, restored));
    assert(Encode(restored) == changed);
    assert(restored.Areas.at(home).Rings == 2 && restored.Areas.at(neighbor).Rings == 7);
    assert(restored.Areas.at(home).Dawns == 2 && restored.Areas.at(neighbor).Dawns == 1);
    assert(restored.Bucket.Rest == neighbor + ".yard.well" && !restored.Bucket.Full);

    const auto first = changed.find("area ");
    const auto second = changed.find("area ", first + 1);
    const auto end = changed.find("check ");
    const auto reversed = changed.substr(0, first) + changed.substr(second, end - second)
                        + changed.substr(first, second - first);
    assert(!Decode(Checked(reversed), {home, neighbor}, restored));
    assert(Encode(restored) == changed);
}

static void Reject(const std::string& bytes)
{
    const PlacesList both{"fixture.home", "fixture.neighbor"};
    World previous;
    assert(Decode(bytes, both, previous));
    previous.Visitor.Berries = 99;
    const auto good = Encode(previous);
    const auto reject = [&](const std::string& bad)
    {
        assert(!Decode(bad, both, previous));
        assert(Encode(previous) == good);
    };
    const auto body = bytes.substr(0, bytes.find("check "));
    reject(bytes + "\n");
    reject(bytes + std::string(1, '\0'));
    reject(std::string(1025, 'a'));
    reject(Checked(body + body.substr(body.find("area "))));
    reject(Checked(body + "input jump\n"));
    reject(Checked(body.substr(0, body.find("area "))));
    const auto replace = [&](const std::string& from, const std::string& to)
    {
        auto changed = body;
        changed.replace(changed.find(from), from.size(), to);
        reject(Checked(changed));
    };
    replace("world 1", "world 3");
    replace("60120", "060120");
    replace("60120", "999999999999999999999");
    replace("60120", "25200x");
    replace("home 3", "home 100");
    replace("home 3", "neighbor 3");
    replace(" / ", " fixture.neighbor.yard.well ");
    replace("111600", "198000");
    replace("area ", "region ");
    replace("2 1", "2 0");
    replace("pail.0", "pail.1");
    auto corrupt = bytes;
    corrupt[corrupt.find("60120")] = '7';
    reject(corrupt);
    assert(!Decode(bytes, {"renamed.home", "fixture.neighbor"}, previous));
    assert(!Decode(bytes, {"fixture.home", "fixture.home"}, previous));
    assert(Encode(previous) == good);
}

static void LargestFields()
{
    const std::string a(64, 'a'), b(64, 'b');
    World world;
    world.Visitor = {b, 99};
    world.Bucket = {a + ".pail.0", b + ".yard.well", true};
    assert(AddArea(world, a) && AddArea(world, b));
    world.Areas.at(a).Rings = world.Areas.at(b).Rings = 1000000;
    assert(Advance(world, 315360000));
    const auto bytes = Encode(world);
    World restored;
    assert(Decode(bytes, {a, b}, restored));
    assert(Encode(restored) == bytes);
}

int main()
{
    // Decimal formatting must remain canonical even in a localized host.
    struct Grouped : std::numpunct<char>
    {
        std::string do_grouping() const override { return "\3"; }
    };
    const auto before = std::locale::global(std::locale(std::locale::classic(), new Grouped));
    const auto bytes = Fixture();
    Migration(bytes);
    Reject(bytes);
    LargestFields();
    std::locale::global(before);
}
