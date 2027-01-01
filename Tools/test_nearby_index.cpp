#include "../Game/Yonderwood/Source/Yonderwood/NearbyIndex.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include <random>
#include <vector>

using namespace Farm::Nearby;

static void Edges()
{
    Index walls;
    const Handle fence = walls.Insert({-12000., -265., 12000., -256.});
    const Handle post = walls.Insert({-256., -256., -256., -256.});
    const Handle corner = walls.Insert({-240., -240., -100., -100.});
    assert(fence && post && corner);
    std::vector<Handle> visits;
    auto record = [&](Handle id, const Box&) { visits.push_back(id); };
    walls.Visit({-12000., -265., 12000., 0.}, record);
    assert((visits == std::vector<Handle>{fence, post, corner}));
    visits.clear();
    walls.Visit({-256., -256., -256., -256.}, record);
    assert((visits == std::vector<Handle>{fence, post, corner}));
    visits.clear();
    walls.Visit({-256.1, -256.1, -256.1, -256.1}, record);
    assert((visits == std::vector<Handle>{fence}));
    std::size_t count = 0;
    assert(walls.Blocked(-256., -256., 26., &count) && count == 3);
    assert(!walls.Blocked(-11999., -230., 26.));
    assert(walls.Blocked(-11999., -230.01, 26.));
    assert(walls.Blocked(12000., -273., 18.));
    assert(walls.Erase(fence) && walls.Erase(post));
    assert(!walls.Blocked(12000., -273., 18., &count) && count == 0);
    assert(!walls.Blocked(-243., -244., 5.));
    assert(walls.Blocked(-243., -244., 5.01));
    const Handle next = walls.Insert({-256., -256., -256., -256.});
    assert(next && next != post && !walls.Erase(post));
    assert(walls.Blocked(-256., -256., 1.));
    assert(walls.Erase(next) && walls.Erase(corner));
    walls.Visit({-12000., -265., 12000., 0.}, [](Handle, const Box&) { assert(false); });
}

static void Limits()
{
    Index walls;
    assert(!walls.Insert({0., 1., 1., 0.}));
#ifndef __FAST_MATH__
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    assert(!walls.Insert({nan, 1., 1., 1.}));
    assert(!walls.Insert({0., 0., inf, 0.}));
    assert(!walls.Blocked(nan, 0., 26.));
    assert(!walls.Blocked(0., -inf, 18.));
    assert(!walls.Blocked(0., 0., nan));
    assert(!walls.Blocked(0., 0., inf));
#endif
    assert(!walls.Insert({0., 0., 1.e10, 1.e10}));
    assert(!walls.Insert({1.e20, 0., 1.e20, 0.}));
    assert(!walls.Erase(0));
    assert(walls.Insert({0., 0., 1., 1.}));
    std::size_t count = 999;
    for (double radius : {1.e10, -1., 0.})
    {
        assert(!walls.Blocked(0., 0., radius, &count) && !count);
        assert(!walls.FullScan(0., 0., radius));
    }
    assert(walls.Insert({-9.e10, 9.e10, -9.e10, 9.e10}));
    assert(walls.Blocked(-9.e10, 9.e10, 18.));
}

static void Grove()
{
    Index walls;
    std::vector<Box> trunks;
    std::vector<Handle> ids;
    std::mt19937 random(701);
    auto coordinate = [&] { return double(random() % 8193) - 4096.; };
    int probes = 0;
    auto checkPoint = [&](double x, double y, double radius)
    {
        ++probes;
        // Independent cell envelope. Its upper edges lie just outside the last cell.
        const double left = std::floor((x-radius)/Index::CellSize)*Index::CellSize;
        const double right = (1.+std::floor((x+radius)/Index::CellSize))*Index::CellSize;
        const double bottom = std::floor((y-radius)/Index::CellSize)*Index::CellSize;
        const double top = (1.+std::floor((y+radius)/Index::CellSize))*Index::CellSize;
        std::size_t nearby = 0;
        bool expected = false;
        for (const Box& b : trunks)
        {
            if (b.MaxX >= left && b.MinX < right && b.MaxY >= bottom && b.MinY < top)
                ++nearby;
            const double dx = x - std::clamp(x, b.MinX, b.MaxX);
            const double dy = y - std::clamp(y, b.MinY, b.MaxY);
            if (dx*dx + dy*dy < radius*radius) expected = true;
        }
        assert(walls.Blocked(x, y, radius) == expected);
        std::size_t count = 0;
        assert(walls.Blocked(x, y, radius, &count) == expected && count == nearby);
        assert(walls.FullScan(x, y, radius) == expected);
        return expected;
    };
    for (int i = 0; i < 500; ++i)
    {
        const double x = coordinate(), y = coordinate();
        if (checkPoint(x, y, 36.)) continue;
        trunks.push_back({x - 15., y - 15., x + 15., y + 15.});
        ids.push_back(walls.Insert(trunks.back()));
        assert(ids.back() && checkPoint(x, y, 18.));
    }
    for (int pass = 0; pass < 2; ++pass)
    {
        for (int i = 0; i < 5000; ++i)
        {
            const double x = coordinate(), y = coordinate();
            checkPoint(x, y, 26.);
            checkPoint(x, y, 18.);
        }
        while (ids.size() > trunks.size()/2)
        {
            assert(walls.Erase(ids.back()));
            ids.pop_back();
        }
        trunks.resize(ids.size());
    }
    std::printf("Nearby index passed %d seeded comparisons\n", probes);
}

int main()
{
    Edges();
    Limits();
    Grove();
}
