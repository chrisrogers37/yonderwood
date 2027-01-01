#include "../Game/Yonderwood/Source/Yonderwood/PortableWorld.h"

#include <cassert>
#include <limits>

using namespace Farm::Portable;

namespace
{
const std::string Home = "fixture.home";
const std::string Away = "fixture.neighbor";
const PlacesList Both{Home, Away};

World Start()
{
    World W;
    assert(AddArea(W, Home));
    W.Visitor = {Home, 3};
    W.Bucket = {Home + ".pail.0", "", true};
    W.Areas.at(Home).Rings = 2;
    assert(Valid(W, {Home}));
    return W;
}

void Registrations()
{
    World W;
    assert(!Valid(W, {}));
    assert(!Advance(W, 0));
    for (const auto& Id : PlacesList{"", ".a", "a.", "a..b", "a_b", "a/b", "A", "a b",
                                     "a\xff", std::string("a\0b", 3), std::string(65, 'x')})
    {
        assert(!ValidPlaceId(Id) && !AddArea(W, Id));
    }
    assert(W.Areas.empty());
    const std::string Long(64, 'a');
    assert(AddArea(W, Long));
    assert(!AddArea(W, Long));
    assert(!AddArea(W, Long + ".child"));
    assert(AddArea(W, "s7.red-oak"));
    W.Visitor = {Long, 99};
    W.Bucket = {"s7.red-oak.pail.0", Long + ".yard.well", false};
    assert(Valid(W, {"s7.red-oak", Long}));

    W = Start();
    assert(!AddArea(W, "fixture") && !AddArea(W, Home + ".child"));
    assert(!Valid(W, Both) && !Valid(W, {Away}));
    assert(AddArea(W, Home + "stead"));
    assert(!AddArea(W, Away));
    assert(Valid(W, {Home + "stead", Home}));
    assert(!Valid(W, {Home, Home}) && !Valid(W, Both));
    assert(!Valid(W, {Home}) && !Valid(W, {Home, Away, Home + "stead"}));

    W.Areas.erase(Home + "stead");
    W.Areas.emplace("fixture", Area{0, 0, "", "fixture.yard.bell/dawn/25200"});
    assert(!Valid(W, Ids(W)));
}

void DawnBoundaries()
{
    World W = Start();
    assert(Advance(W, 25199));
    const Area& A = W.Areas.at(Home);
    assert(A.Dawns == 0 && A.Last.empty() && A.Next == "fixture.home.yard.bell/dawn/25200");
    assert(Advance(W, 25200) && Advance(W, 25200));
    assert(A.Dawns == 1 && A.Last == "fixture.home.yard.bell/dawn/25200");
    assert(AddArea(W, Away) && Advance(W, 25200));
    const Area& B = W.Areas.at(Away);
    assert(B.Dawns == 0 && B.Last.empty() && B.Next == "fixture.neighbor.yard.bell/dawn/111600");
    assert(Advance(W, 60120) && Advance(W, 111599));
    assert(A.Dawns == 1 && B.Dawns == 0);
    assert(Advance(W, 111600) && Advance(W, 111601));
    assert(A.Dawns == 2 && B.Dawns == 1);
    assert(A.Last == "fixture.home.yard.bell/dawn/111600");
    assert(B.Last == "fixture.neighbor.yard.bell/dawn/111600");
    assert(A.Next == "fixture.home.yard.bell/dawn/198000");
    assert(B.Next == "fixture.neighbor.yard.bell/dawn/198000");
    assert(!Advance(W, 111600) && W.Second == 111601);
    assert(Advance(W, 284400));
    assert(A.Dawns == 4 && B.Dawns == 3 && A.Rings == 2 && B.Rings == 0);
    assert(Valid(W, {Away, Home}) && Ids(W) == Both);

    World Reverse;
    assert(AddArea(Reverse, Away) && AddArea(Reverse, Home));
    Reverse.Visitor = W.Visitor;
    Reverse.Bucket = W.Bucket;
    assert(Advance(Reverse, 284400));
    assert(Reverse.Areas.at(Home).Last == A.Last && Reverse.Areas.at(Away).Next == B.Next);
    assert(Reverse.Areas.at(Away).Dawns == 4);
    assert(Advance(W, 315360000));
    assert(A.Dawns == 3650 && B.Dawns == 3649);
    assert(A.Last == "fixture.home.yard.bell/dawn/315298800");
    assert(B.Next == "fixture.neighbor.yard.bell/dawn/315385200");
    assert(!Advance(W, 315360001) && !Advance(W, std::numeric_limits<std::int64_t>::max()));
    assert(!Advance(W, std::numeric_limits<std::int64_t>::min()));
    assert(W.Second == 315360000 && Valid(W, Both));
}

void Malformed()
{
    World W = Start();
    assert(Advance(W, 60120));
    assert(AddArea(W, Away));
    W.Bucket.Rest = Away + ".yard.well";
    W.Visitor.Berries = 99;
    W.Areas.at(Home).Rings = 1000000;
    assert(Valid(W, Both));
    const auto Reject = [&](auto Change)
    {
        World Bad = W;
        Change(Bad);
        const auto Second = Bad.Second;
        assert(!Valid(Bad, Both) && !Advance(Bad, 111600));
        assert(Bad.Second == Second && Bad.Areas.at(Home).Dawns == 1);
    };
    Reject([](World& V){ V.Second = -1; });
    Reject([](World& V){ V.Second = std::numeric_limits<std::int64_t>::max(); });
    Reject([](World& V){ V.Visitor.Place = "fixture.unknown"; });
    Reject([](World& V){ V.Visitor.Berries = -1; });
    Reject([](World& V){ V.Visitor.Berries = 100; });
    Reject([](World& V){ V.Bucket.Id = "fixture.home.pail.1"; });
    Reject([](World& V){ V.Bucket.Id = "unknown.pail.0"; });
    Reject([](World& V){ V.Bucket.Rest = "fixture.home.yard.bell"; });
    Reject([](World& V){ V.Bucket.Rest = "unknown.yard.well"; });
    Reject([](World& V){ V.Areas.at(Away).Rings = -1; });
    Reject([](World& V){ V.Areas.at(Away).Rings = 1000001; });
    Reject([](World& V){ V.Areas.at(Away).Dawns = -1; });
    Reject([](World& V){ V.Areas.at(Away).Dawns = std::numeric_limits<int>::max(); });
    Reject([](World& V){ V.Areas.at(Away).Last = "fixture.neighbor.yard.bell/dawn/25200"; });
    Reject([](World& V){ V.Areas.at(Home).Last.clear(); });
    Reject([](World& V){ V.Areas.at(Away).Next = V.Areas.at(Home).Next; });
    Reject([](World& V){ V.Areas.at(Home).Next = V.Areas.at(Home).Last; });
}
}

int main()
{
    Registrations();
    DawnBoundaries();
    Malformed();
}
