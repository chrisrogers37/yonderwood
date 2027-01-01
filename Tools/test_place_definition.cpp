#include "../Game/Yonderwood/Source/Yonderwood/PlaceDefinition.h"
#include <cassert>
#include <utility>

using namespace Farm::Places;

int main()
{
    for (std::string_view Bad : {"", ".", "..", ".home", "home.", "home..bell",
                                 "Home", "home bell", "home/bell", "home\\bell",
                                 "home_bell", "b\xC3\xA9ll", "bell\n"})
    {
        assert(!ValidId(Bad));
        assert(Join(Bad, "bell").empty());
        assert(Join("fixture.home", Bad).empty());
    }
    assert(!ValidId(std::string_view("bell\0extra", 10)));
    assert(Join("test-2", "pail.0") == "test-2.pail.0");
    assert(Join("fixture.home", std::string_view("road!", 4)) == "fixture.home.road");

    const Route Road{"road", {{0, 0, 0}, {100, 0, 0}}};
    const Instance Bell{"yard.bell", Kind::Bell, {25, 10, 0}, 0};
    Region Map{"fixture",
               {{"fixture.home", {}, {Road}, {Bell}},
                {"fixture.neighbor", {{100, 0, 0}, 90}, {Road}, {Bell}}},
               {{"fixture.crossing.road", {"fixture.home", "road", true},
                                          {"fixture.neighbor", "road", false}}}};
    auto BellId = [](const Place& P) { return Join(P.Id, P.Objects.front().Id); };
    const auto Home = BellId(Map.Places[0]);
    const auto Neighbor = BellId(Map.Places[1]);
    assert(Home == "fixture.home.yard.bell");
    assert(Neighbor == "fixture.neighbor.yard.bell");

    Map.Places[0].Objects[0].At = {12, 70, 4};
    Map.Places[1].Pose.Yaw = 180;
    std::swap(Map.Places[0], Map.Places[1]);
    assert(BellId(Map.Places[1]) == Home);
    assert(BellId(Map.Places[0]) == Neighbor);
    const auto& Link = Map.Crossings.front();
    assert(Link.Id == Join(Map.Id, "crossing.road"));
    assert(Link.A.AtEnd && !Link.B.AtEnd);
    assert(Join(Link.A.PlaceId, Link.A.RouteId) == Join(Map.Places[1].Id, Road.Id));
    assert(Join(Link.B.PlaceId, Link.B.RouteId) == Join(Map.Places[0].Id, Road.Id));
}
