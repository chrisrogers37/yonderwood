#include "../Game/Yonderwood/Source/Yonderwood/SoundScreen.h"
#include <cassert>
#include <cmath>
#include <limits>

using Farm::PlaceAudio::Screen;
using Farm::PlaceAudio::Transmission;
using Farm::Places::Vec;

static void CheckWall(const Screen& wall)
{
    auto check = [&](Vec a, Vec b, bool expected)
    {
        const Vec from = wall.Pose.World(a), to = wall.Pose.World(b);
        assert(wall.Blocks(from, to) == expected);
        assert(wall.Blocks(to, from) == expected);
    };

    check({-5, 2, 1}, {5, 2, 1}, true);
    check({1, -5, 1}, {1, 5, 1}, true);
    check({1, 2, -5}, {1, 2, 5}, true);
    check({-5, 2, 1}, {-1, 2, 1}, false); // extension alone hits
    check({-5, 2, 4}, {5, 2, 4}, false);
    check({-5, 2, -1}, {5, 2, -1}, false);
    check({-5, 2, 5}, {5, 2, -1}, true);
    check({-5, 2, 16}, {5, 2, 0}, false); // clears the top before descending
    check({-5, 4, 1}, {5, 4, 1}, true); // stone includes its boundary
    check({-5, 4.001, 1}, {5, 4.001, 1}, false);
    check({-1, 1, 1}, {1, -1, 1}, true); // exactly one corner
    check({-1, .99, 1}, {1, -1, 1}, false);
    check({-1, 1, 1}, {0, 1, 1}, true);
    check({1, 2, 1}, {1, 2, 1}, true);
    check({3, 2, 1}, {3, 2, 1}, false);
    auto extent = [&](Vec a, Vec b)
    {
        return wall.Overlap(wall.Pose.World(a), wall.Pose.World(b));
    };
    assert(std::abs(extent({-5,2,1}, {5,2,1}) - .2) < 1e-7);
    assert(std::abs(extent({5,2,1}, {-5,2,1}) - .2) < 1e-7);
    assert(extent({-5,2,4}, {5,2,4}) == 0.);
    assert(extent({1,2,1}, {1,3,1}) == 1.);
}

int main()
{
    CheckWall({{}, {0, 0, 0}, {2, 4, 3}});
    CheckWall({{{-27430, 7451, -300}, 39}, {0, 0, 0}, {2, 4, 3}});
    CheckWall({{{1234, -4930, 750}, 90}, {0, 0, 0}, {2, 4, 3}});

    // Historical mill ground floor and two standing probes on its level yard.
    const Screen mill{{{-4930, 1300, -365}, 0}, {0, 0, -36}, {1000, 780, 300}};
    const Vec axle = mill.Pose.World({1190, 260, 171});
    const Vec open{-4090, 760, -194}, behind{-4540, 1210, -194};
    auto distance = [axle](Vec p)
    {
        return std::hypot(p.X - axle.X, p.Y - axle.Y, p.Z - axle.Z);
    };
    assert(std::abs(distance(open) - distance(behind)) < 1e-9);
    assert(!mill.Blocks(open, axle));
    assert(mill.Blocks(behind, axle));
    const Vec fork{-5910,-1016,-354};
    const double edge = mill.Overlap(fork,axle)*distance(fork);
    assert(edge > 40. && edge < 50.);
    assert(mill.Overlap(behind,axle)*distance(behind) > 400.);
    assert(mill.Blocks({-4630, 740, -194}, axle)); // sack

    const double nan = std::numeric_limits<double>::quiet_NaN();
    assert(!mill.Blocks({nan, 0, 0}, behind));
    Screen invalid = mill;
    invalid.Min.X = invalid.Max.X;
    assert(!invalid.Blocks(behind, axle));
    invalid = mill;
    invalid.Pose.Yaw = nan;
    assert(!invalid.Blocks(behind, axle));

    assert(Transmission(false, 0) == 1.);
    assert(Transmission(true, -1) == .30);
    assert(Transmission(true, 0) == .30);
    assert(std::abs(Transmission(true, .25) - .409375) < 1e-12);
    assert(std::abs(Transmission(true, .5) - .65) < 1e-12);
    assert(Transmission(true, 1) == 1.);
    assert(Transmission(true, 2) == 1.);
    assert(Transmission(true, nan) == .30);
}
