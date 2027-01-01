#pragma once

#include "../Game/Yonderwood/Source/Yonderwood/NearbyIndex.h"
#include <algorithm>
#include <random>
#include <vector>

namespace NearbyFixtures
{
using Farm::Nearby::Box;
struct Point { double X, Y; };

// Geometric oracle independent of the cell mapping and Index::Contact.
inline bool Scan(const std::vector<Box>& walls, Point p, double radius)
{
    for (const Box& b : walls)
    {
        const double x = p.X - std::clamp(p.X, b.MinX, b.MaxX);
        const double y = p.Y - std::clamp(p.Y, b.MinY, b.MaxY);
        if (x*x + y*y < radius*radius) return true;
    }
    return false;
}

// Centimeters. Two door jambs, a pasture fence and a pair of deck rails.
// The home road runs east onto the deck to meet the neighbor's rotated road.
inline void AddTown(std::vector<Box>& walls, Point origin, bool quarterTurn)
{
    constexpr Box layout[] = {
        {-256, -12, -40, 12}, {40, -12, 256, 12},
        {-512, -512, -500, 512},
        {256, 160, 768, 172}, {256, 340, 768, 352}
    };
    for (Box b : layout)
    {
        if (quarterTurn) b = {-b.MaxY, b.MinX, -b.MinY, b.MaxX};
        walls.push_back({origin.X + b.MinX, origin.Y + b.MinY,
                         origin.X + b.MaxX, origin.Y + b.MaxY});
    }
}

inline std::vector<Box> Towns(int dormant)
{
    std::vector<Box> walls;
    AddTown(walls, {0, 0}, false);
    AddTown(walls, {1024, 250}, true);
    for (int i = 0; i < dormant; ++i)
        AddTown(walls, {4096. * (1 + i%32), -4096. * (1 + i/32)}, i%2 != 0);
    return walls;
}

inline std::vector<Point> Route(double radius)
{
    std::vector<Point> points{
        {0, 0}, {40-radius, 0}, {41-radius, 0},  // door, tangency, overlap
        {512, 172+radius}, {512, 171+radius},    // deck rail
        {1024, 250}, {1024, 300}                 // rotated doorway
    };
    for (int i = 0; i <= 64; ++i)
    {
        points.push_back({-500. + i%40, -512. + 16*i}); // grazing along the fence
        points.push_back({16. * i, 250});                // outbound crossing
    }
    constexpr double cell = Farm::Nearby::Index::CellSize;
    for (int i = -2; i <= 2; ++i)
        for (double delta : {-0.01, 0., 0.01})
        {
            points.push_back({i*cell + delta, 0});
            points.push_back({-500, i*cell + delta});
        }
    std::mt19937 random(7007);
    for (int i = 0; i < 256; ++i)
        points.push_back({double(random()%2048) - 640., double(random()%1280) - 640.});
    return points;
}
}
