#include "nearby_fixtures.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

using namespace NearbyFixtures;
using Farm::Nearby::Handle;
using Farm::Nearby::Index;

static void Require(bool valid, const char* what)
{
    if (!valid)
    {
        std::cerr << "Nearby scale failure: " << what << '\n';
        std::exit(1);
    }
}

using Counts = std::vector<std::size_t>;

static Counts Check(const Index& index, const std::vector<Box>& walls,
                    const std::vector<Point>& route, double r)
{
    Counts counts;
    std::vector<Handle> visited;
    for (Point p : route)
    {
        const bool expected = Scan(walls, p, r);
        std::size_t count = 0;
        const bool full = index.FullScan(p.X, p.Y, r);
        const bool indexed = index.Blocked(p.X, p.Y, r, &count);
        const bool fast = index.Blocked(p.X, p.Y, r);
        if (full != expected || indexed != expected || fast != expected)
        {
            std::cerr << "point " << p.X << ',' << p.Y << " radius " << r
                      << " walls " << walls.size() << '\n';
            Require(false, "reference mismatch");
        }
        visited.clear();
        index.Visit({p.X-r, p.Y-r, p.X+r, p.Y+r}, [&](Handle id, const Box&)
        {
            Require(std::find(visited.begin(), visited.end(), id) == visited.end(),
                    "duplicate handle");
            visited.push_back(id);
        });
        Require(visited.size() == count, "candidate count mismatch");
        counts.push_back(count);
    }
    return counts;
}

static void Regression(double r)
{
    Index index;
    const auto route = Route(r);
    std::size_t inserted = 0;
    Counts baseline, closed;
    for (int dormant : {0, 1, 10, 100, 1000})
    {
        auto walls = Towns(dormant);
        while (inserted < walls.size())
            Require(index.Insert(walls[inserted++]) != 0, "town insertion");

        const Counts counts = Check(index, walls, route, r);
        if (!dormant) baseline = counts;
        Require(counts == baseline, "distant towns changed nearby counts");
        Require(!index.Blocked(40-r, 0, r) && index.Blocked(41-r, 0, r), "door");
        Require(!index.Blocked(512, 172+r, r) && index.Blocked(512, 171+r, r), "deck");
        Require(!index.Blocked(1024, 250, r) && index.Blocked(1024, 300, r), "neighbor");

        // Close the gap temporarily. After removal the whole route must recover.
        Require(!index.Blocked(0, 0, r), "open gap");
        walls.push_back({-40, -12, 40, 12});
        const Handle gate = index.Insert(walls.back());
        Require(gate && index.Blocked(0, 0, r), "closed gap");
        const Counts gated = Check(index, walls, route, r);
        if (!dormant) closed = gated;
        Require(gated == closed && gated.front() == baseline.front()+1, "gate count");
        Require(index.Erase(gate), "gate removal");
        walls.pop_back();
        Require(Check(index, walls, route, r) == baseline, "counts after removal");
        if (dormant)
        {
            const Box& last = walls.back();
            const Point probe{(last.MinX+last.MaxX)/2, (last.MinY+last.MaxY)/2};
            Require(Check(index, walls, {probe}, r).front() > 0, "missing distant rail");
        }
        std::size_t total = 0;
        for (auto count : counts) total += count;
        std::cout << "radius_cm=" << r << " dormant=" << dormant << " walls=" << walls.size()
                  << " points=" << route.size() << " candidates=" << total
                  << " peak=" << *std::max_element(counts.begin(), counts.end()) << '\n';
    }
}

// Opt in with --timing on an idle machine. Keep all clocks out of regression checks.
using Clock = std::chrono::steady_clock;
static volatile std::size_t Sink = 0;

template<class Query>
static double QueryNs(const std::vector<Point>& route, int passes, Query query)
{
    std::size_t hits = 0;
    const auto start = Clock::now();
    for (int i = 0; i < passes; ++i)
        for (Point p : route)
            hits += query(p);
    const auto elapsed = Clock::now() - start;
    Sink = hits;
    return std::chrono::duration<double, std::nano>(elapsed).count() / (route.size()*passes);
}

static double Median(std::vector<double> samples)
{
    std::sort(samples.begin(), samples.end());
    return samples[samples.size()/2];
}

static void Timing(double r)
{
    const auto route = Route(r);
    for (int dormant : {1, 10, 100, 1000})
    {
        const auto walls = Towns(dormant);
        std::vector<double> insert, indexed, scan;
        for (int sample = 0; sample < 5; ++sample)
        {
            Index index;
            const auto start = Clock::now();
            for (Box b : walls) index.Insert(b);
            const auto elapsed = Clock::now() - start;
            insert.push_back(std::chrono::duration<double, std::micro>(elapsed).count());
            indexed.push_back(QueryNs(route, 100, [&](Point p) { return index.Blocked(p.X, p.Y, r); }));
            scan.push_back(QueryNs(route, 3, [&](Point p) { return Scan(walls, p, r); }));
        }
        std::cout << "median5 radius_cm=" << r << " dormant=" << dormant
                  << " walls=" << walls.size() << " insert_total_us=" << Median(insert)
                  << " indexed_ns_per_query=" << Median(indexed)
                  << " linear_ns_per_query=" << Median(scan) << '\n';
    }
}

int main(int argc, char** argv)
{
    Require(argc == 1 || (argc == 2 && std::string(argv[1]) == "--timing"),
            "expected no arguments or --timing");
    for (double r : {26., 18.})
    {
        if (argc == 2) Timing(r);
        else Regression(r);
    }
}
