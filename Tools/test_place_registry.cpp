#include "../Game/Yonderwood/Source/Yonderwood/PlaceRegistry.h"
#include <cassert>
#include <limits>

using namespace Farm::Places;

static Region Pair()
{
    Place home{"fixture.home", {}, {{"road", {{}, {120, 20, 5}}}},
               {{"yard.bell", Kind::Bell, {120, 20, 5}, 0}}};
    Place neighbor = home;
    neighbor.Id = "fixture.neighbor";
    neighbor.Pose = {{1000, 2000, 40}, 90};
    return {"fixture", {home, neighbor},
            {{"fixture.crossing.road", {home.Id, "road", true}, {neighbor.Id, "road", false}}}};
}

static void CheckPair(const Registry& registry)
{
    const auto* home = registry.FindPlace("fixture.home");
    const auto* neighbor = registry.FindPlace("fixture.neighbor");
    assert(home && neighbor && home != neighbor);
    const auto* bell = registry.FindObject("fixture.neighbor.yard.bell");
    assert(bell && bell == &neighbor->Objects.front());
    assert(registry.FindObject("fixture.home.yard.bell") == &home->Objects.front());
    const Vec at = neighbor->Pose.World(bell->At);
    assert(at.X == 980 && at.Y == 2120 && at.Z == 45);
    assert(registry.FindRoute("fixture.neighbor.road") == &neighbor->Routes.front());
    const auto* link = registry.FindCrossing("fixture.crossing.road");
    assert(link);
    assert(registry.Across({"fixture.home", "road", true}) == &link->B);
    assert(registry.Across(link->B) == &link->A);
    assert(!registry.Across({"fixture.home", "road", false}));
    assert(!registry.FindPlace("home") && !registry.FindRoute("road"));
    assert(!registry.FindObject("yard.bell") && !registry.FindCrossing("crossing.road"));
}

static void Registration()
{
    Registry registry;
    const Region host{"fixture", {}, {}};
    assert(registry.Load(host));
    for (const Place& place : Pair().Places)
    {
        assert(registry.Load({"fixture", {place}, {}}));
        assert(registry.FindPlace(place.Id));
        assert(!registry.Across({place.Id, "road", true}));
    }
    Region pair = Pair();
    assert(registry.Load(pair));
    CheckPair(registry);
    std::reverse(pair.Places.begin(), pair.Places.end());
    assert(registry.Load(pair));
    CheckPair(registry);
    Registry copy = registry;
    assert(copy.FindPlace("fixture.home") != registry.FindPlace("fixture.home"));
    assert(registry.Load(host));
    assert(!registry.FindObject("fixture.home.yard.bell"));
    assert(!registry.FindCrossing("fixture.crossing.road"));
    CheckPair(copy);
    Registry moved = std::move(copy);
    CheckPair(moved);

    pair.Crossings.push_back({"fixture.return", {"fixture.neighbor", "road", true},
                               {"fixture.home", "road", false}});
    std::reverse(pair.Crossings.begin(), pair.Crossings.end());
    assert(registry.Load(pair));
    const auto* back = registry.FindCrossing("fixture.return");
    assert(back && registry.Across({"fixture.home", "road", false}) == &back->A);
    pair.Places.front().Objects.front().At.Z = 75;
    assert(registry.Load(pair));
    const auto* movedBell = registry.FindObject("fixture.neighbor.yard.bell");
    assert(movedBell && movedBell->At.Z == 75);
}

int main()
{
    Registration();
    Registry registry;
    assert(registry.Load(Pair()));
    const auto* original = registry.FindPlace("fixture.home");
    auto reject = [&](auto edit)
    {
        Region bad = Pair();
        edit(bad, bad.Places.front(), bad.Crossings.front());
        assert(!registry.Load(bad));
        assert(!registry.Error().empty());
        assert(registry.FindPlace("fixture.home") == original);
        CheckPair(registry);
    };

    reject([](Region& r, Place&, Crossing&) { r.Id = "fixture."; });
    reject([](Region& r, Place& p, Crossing&) { r.Places.push_back(p); });
    reject([](Region&, Place& p, Crossing&) { p.Id = "fixturex.home"; });
    reject([](Region&, Place& p, Crossing&) { p.Routes.push_back(p.Routes[0]); });
    reject([](Region&, Place& p, Crossing&) { p.Objects.push_back(p.Objects[0]); });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].Id = "road"; });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].Id = "yard..bell"; });
    reject([](Region&, Place& p, Crossing& c) { p.Routes[0].Id = c.A.RouteId = ".road"; });
    reject([](Region&, Place&, Crossing& c) { c.Id = "fixture.home.yard.bell"; });
    reject([](Region&, Place&, Crossing& c) { c.Id = "other.crossing"; });
    reject([](Region& r, Place&, Crossing&) {
        r.Places.push_back({"fixture.home.yard", {}, {}, {{"bell", Kind::Bell, {}, 0}}});
    });
    reject([](Region&, Place&, Crossing& c) { c.B.PlaceId = "fixture.missing"; });
    reject([](Region&, Place&, Crossing& c) { c.A.RouteId = "missing"; });
    reject([](Region&, Place&, Crossing& c) { c.B = c.A; });
    reject([](Region& r, Place&, Crossing& c) {
        r.Crossings.push_back({"fixture.other", {"fixture.home", "road", false}, c.A});
    });
    reject([](Region& r, Place&, Crossing& c) {
        r.Crossings.push_back({c.Id, {"fixture.home", "road", false}, {"fixture.neighbor", "road", true}});
    });
    reject([](Region& r, Place&, Crossing& c) {
        r.Places.push_back({"fixture.home.yard", {}, {{"road", {{}, {1, 0, 0}}}}, {}});
        c.A.RouteId = "yard.road";
    });

    constexpr double nan = std::numeric_limits<double>::quiet_NaN();
    constexpr double inf = std::numeric_limits<double>::infinity();
    reject([](Region&, Place& p, Crossing&) { p.Pose.Yaw = nan; });
    reject([](Region&, Place& p, Crossing&) { p.Pose.Origin.Z = inf; });
    reject([](Region&, Place& p, Crossing&) { p.Pose.Yaw = -361; });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].Yaw = inf; });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].Yaw = 361; });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].At.Y = nan; });
    reject([](Region&, Place& p, Crossing&) { p.Objects[0].Type = static_cast<Kind>(99); });
    reject([](Region&, Place& p, Crossing&) { p.Routes[0].Points.clear(); });
    reject([](Region&, Place& p, Crossing&) { p.Routes[0].Points.resize(1); });
    reject([](Region&, Place& p, Crossing&) { p.Routes[0].Points.push_back({120, 20, 8}); });
    reject([](Region&, Place& p, Crossing&) { p.Routes[0].Points[1].X = inf; });
    reject([](Region&, Place& p, Crossing&) {
        p.Pose.Origin.X = -100;
        p.Objects[0].At.X = 1000001;
    });
    reject([](Region&, Place& p, Crossing&) {
        p.Pose.Origin.X = -100;
        p.Routes[0].Points[1].X = 1000001;
    });
    reject([](Region&, Place& p, Crossing&) {
        p.Pose = {{0, 999800, 0}, 90};
        p.Objects[0].At.X = 201;
    });
    reject([](Region&, Place& p, Crossing&) {
        p.Pose = {{0, 999800, 0}, 90};
        p.Routes[0].Points[1].X = 201;
    });
    assert(registry.Load(Pair()) && registry.Error().empty());
}
