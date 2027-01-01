#include "../Game/Yonderwood/Source/Yonderwood/NearbyTarget.h"
#include <initializer_list>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <random>

using Farm::Places::Frame;
using Farm::Places::Vec;
using namespace Farm::Nearby;

static Vec Unit(Vec v)
{
    const double size = std::hypot(v.X, v.Y, v.Z);
    return {v.X / size, v.Y / size, v.Z / size};
}

// Independent yard rule, in unrotated centimeters relative to the hand spot.
static double Reference(Vec eye, Vec aim, bool click)
{
    if (eye.X >= 7 || eye.Y <= -139 || eye.Y >= 154 || std::hypot(eye.X, eye.Y) > 178)
        return 0;
    const Vec fromSpot = Unit(eye);
    const double dot = -(fromSpot.X * aim.X + fromSpot.Y * aim.Y + fromSpot.Z * aim.Z);
    return dot >= .936 ? dot + (click ? 1 : 0) : 0;
}

static void CheckYard(bool rotated)
{
    const Target bell{{{-2310, 1170, 210}, rotated ? 90. : 0.}};
    const auto turn = [rotated](Vec v) { return rotated ? Vec{-v.Y, v.X, v.Z} : v; };
    std::mt19937 random(3419);
    std::uniform_real_distribution<double> offset(-200, 200);
    for (int i = 0; i < 5000; ++i)
    {
        const Vec local{offset(random), offset(random), offset(random)};
        Vec eye = turn(local);
        eye.X += bell.Pose.Origin.X;
        eye.Y += bell.Pose.Origin.Y;
        eye.Z += bell.Pose.Origin.Z;
        const Vec view = Unit({-local.X, -local.Y, -local.Z});
        const Vec pointer = Unit({-local.X, -local.Y + offset(random), -local.Z});
        for (bool click : {false, true})
        {
            const double expected = Reference(local, click ? pointer : view, click);
            const double actual = Rank(bell, {eye, turn(view), turn(pointer), click});
            assert(std::abs(actual - expected) < 1e-12);
        }
    }
}

int main()
{
    CheckYard(false);
    CheckYard(true);
    const Target bell{};
    for (Vec eye : {Vec{7, 0, 0}, Vec{-8, -139, 0}, Vec{-8, 154, 0}, Vec{-178.01, 0, 0}})
        assert(Rank(bell, {eye, Unit({-eye.X, -eye.Y, 0}), {}, false}) == 0);
    const Target turned{{{0, 0, 0}, 90}};
    for (Vec edge : {Vec{100, 7, 0}, Vec{139, -8, 0}, Vec{-154, -8, 0}})
        assert(Rank(turned, {edge, Unit({-edge.X, -edge.Y, 0}), {}, false}) == 0);
    const Vec forward{1, 0, 0}, miss{0, 1, 0};
    assert(Rank(bell, {{-178, 0, 101}, Unit({178, 0, -101}), {}, false}) > .999);
    assert(Rank(bell, {{}, forward, {}, false}) == 0);
    const Vec eye{-100, 0, 0};
    assert(Rank(bell, {eye, forward, miss, true}) == 0);
    assert(Rank(bell, {eye, forward, {}, true}) == 0);
    assert(Rank(bell, {eye, miss, forward, true}) == 2);
    assert(Rank(bell, {eye, miss, forward, false}) == 0);
    for (double x : {.93599, .936})
        assert(Rank(bell, {eye, {x, std::sqrt(1 - x*x), 0}, {}, false}) == (x < .936 ? 0 : x));

    // Equal scores leave foreground selection to the caller, even during recovery.
    const Target behind{{{50, 0, 0}, 0}};
    for (bool click : {false, true})
    {
        const Sight sight{eye, forward, forward, click};
        assert(Rank(bell, sight) == Rank(behind, sight));
        const Frame front{{0, 0, 0}, 0};
        assert(Occludes(eye, behind.Pose.Origin, front, {2, 2, 2}));
        assert(!Occludes(eye, bell.Pose.Origin, behind.Pose, {2, 2, 2}));
    }

    const Frame wall{{-30, -10, 15}, 90};
    const Vec half{20, 2, 5};
    assert(Occludes({-28, -29, 0}, {-28, -29, 30}, wall, half));
    assert(Occludes({-70, 9, 15}, {10, 9, 15}, wall, half));
    assert(!Occludes({-70, 11, 15}, {10, 11, 15}, wall, half));
    assert(!Occludes({-70, 9, 21}, {10, 9, 21}, wall, half));
    assert(Occludes({-70, 9, 20}, {10, 9, 20}, wall, half));
    assert(Occludes({-70, 9, 0}, {10, 9, 30}, wall, half));
    assert(!Occludes({-70, 9, 0}, {10, 9, 10}, wall, half));
    assert(Occludes({-30, -10, 0}, {-30, -10, 10}, wall, half));
    assert(Occludes(wall.Origin, wall.Origin, wall, half));
    assert(!Occludes(eye, eye, wall, half));
    const Frame diagonal{{10, 30, -8}, 37};
    assert(Occludes(diagonal.World({19, -5, 0}), diagonal.World({19, 5, 0}), diagonal, half));
    assert(!Occludes(diagonal.World({21, -5, 0}), diagonal.World({21, 5, 0}), diagonal, half));
    std::puts("Nearby targeting passed 20,000 reference comparisons and boundary/visibility cases.");
}
