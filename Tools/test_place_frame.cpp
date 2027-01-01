#include "../Game/Yonderwood/Source/Yonderwood/PlaceFrame.h"
#include <cassert>
#include <initializer_list>
#include <limits>

using namespace Farm::Places;

static void Near(double actual, double expected)
{
    assert(std::abs(actual - expected) < 1e-8);
}

static void Near(Vec actual, Vec expected)
{
    Near(actual.X, expected.X);
    Near(actual.Y, expected.Y);
    Near(actual.Z, expected.Z);
}

static void CheckPlacement()
{
    const Frame identity;
    const Vec bell{120, 20, 5};
    const Vec hand{10, 4, 95};
    const Vec approach{-100, 0, -5};
    Near(identity.World(bell), bell);
    Near(identity.Heading(37), 37);

    const Frame neighbor{{1000, 2000, 40}, 90};
    Near(neighbor.World(bell), {980, 2120, 45});
    Near(neighbor.Heading(-90), 0);
    Near(neighbor.Heading(300), 390);
    Near(neighbor.ObjectPoint(bell, -90, hand), {990, 2124, 140});
    Near(neighbor.ObjectPoint(bell, -90, approach), {880, 2120, 40});

    for (double yaw : {0., 90., -37.5, 180., -360.})
    {
        const Frame place{{-3000, 700, -50}, yaw};
        assert(place.Valid());
        Near(place.Local(place.World(bell)), bell);
        Near(place.World(place.Local(bell)), bell);
        Near(place.Local(place.ObjectPoint(bell, -90, hand)), {124, 10, 100});
        Near(place.Local(place.ObjectPoint(bell, -90, approach)), {120, 120, 0});

        Vec probe = place.World(bell);
        probe.Z = 900;
        Near(place.TerrainZ(probe, [](double x, double y) {
            return x * .25 - y * .5;
        }), -30);
    }
}

static void CheckBounds()
{
    const Frame edge{{1'000'000, -1'000'000, 0}, 360};
    assert(edge.Valid());
    assert(!edge.World({1, 0, 0}).Valid());

    for (double bad : {std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity(), -1'000'001., 1'000'001.})
    {
        for (Vec point : {Vec{bad, 0, 0}, Vec{0, bad, 0}, Vec{0, 0, bad}})
        {
            assert(!point.Valid());
            assert(!Frame{point}.Valid());
        }
        assert(!(Frame{{}, bad}.Valid()));
    }
    assert(!(Frame{{}, 360.01}.Valid()));
    assert(!(Frame{{}, -360.01}.Valid()));
}

int main()
{
    CheckPlacement();
    CheckBounds();
}
