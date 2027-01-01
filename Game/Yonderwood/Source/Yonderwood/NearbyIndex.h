#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace Farm::Nearby
{
struct Box
{
    double MinX, MinY, MaxX, MaxY;
};

using Handle = std::size_t;

// Centimeters. Handles belong to one index lifetime and are never reused.
// Reject reversed boxes, coordinates outside +/-1e11 and spans over 65536
// cells. Invalid inserts return zero and invalid queries yield no candidates.
class Index
{
public:
    static constexpr double CellSize = 256.;

    Handle Insert(Box bounds)
    {
        Span span;
        if (!Next || !CellsFor(bounds, span)) return 0;
        const Handle id = Next++;
        Entries.emplace(id, Entry{bounds, span});
        for (int y = span.Y0; y <= span.Y1; ++y)
            for (int x = span.X0; x <= span.X1; ++x)
                Cells[Key(x, y)].push_back(id);
        return id;
    }

    bool Erase(Handle id)
    {
        auto entry = Entries.find(id);
        if (entry == Entries.end()) return false;
        const Span span = entry->second.Coverage;
        for (int y = span.Y0; y <= span.Y1; ++y)
        {
            for (int x = span.X0; x <= span.X1; ++x)
            {
                auto cell = Cells.find(Key(x, y));
                auto& ids = cell->second;
                ids.erase(std::find(ids.begin(), ids.end(), id));
                if (ids.empty()) Cells.erase(cell);
            }
        }
        Entries.erase(entry);
        return true;
    }

    // Row then column, insertion order within a cell. Do not edit this
    // index during a visit. Nested read-only queries are safe.
    template<typename Visitor>
    bool Visit(Box bounds, Visitor&& visit) const
    {
        Span span;
        if (!CellsFor(bounds, span)) return false;
        Search(span, [&](Handle id, const Box& box)
        {
            visit(id, box);
            return false;
        });
        return true;
    }

    bool Blocked(double x, double y, double radius, std::size_t* candidates = nullptr) const
    {
        if (candidates) *candidates = 0;
        Span span;
        if (!CircleCells(x, y, radius, span)) return false;
        bool hit = false;
        Search(span, [&](Handle, const Box& box)
        {
            if (candidates) ++*candidates;
            if (Contact(box, x, y, radius)) hit = true;
            return hit && !candidates;
        });
        return hit;
    }

    bool FullScan(double x, double y, double radius) const
    {
        Span span;
        if (!CircleCells(x, y, radius, span)) return false;
        for (const auto& item : Entries)
            if (Contact(item.second.Bounds, x, y, radius)) return true;
        return false;
    }

private:
    struct Span { int X0, Y0, X1, Y1; };
    struct Entry { Box Bounds; Span Coverage; };

    static int Cell(double value)
    {
        return static_cast<int>(std::floor(value / CellSize));
    }

    static bool CellsFor(Box box, Span& span)
    {
        constexpr double limit = 1.e11;
        if (!(box.MinX >= -limit && box.MinX <= box.MaxX && box.MaxX <= limit &&
              box.MinY >= -limit && box.MinY <= box.MaxY && box.MaxY <= limit)) return false;
        span = {Cell(box.MinX), Cell(box.MinY), Cell(box.MaxX), Cell(box.MaxY)};
        return std::int64_t(span.X1 - span.X0 + 1) * (span.Y1 - span.Y0 + 1) <= 65536;
    }

    static bool CircleCells(double x, double y, double radius, Span& span)
    {
        return radius > 0. && CellsFor({x-radius, y-radius, x+radius, y+radius}, span);
    }

    static bool Contact(const Box& box, double x, double y, double radius)
    {
        const double dx = x < box.MinX ? box.MinX-x : x > box.MaxX ? x-box.MaxX : 0.;
        const double dy = y < box.MinY ? box.MinY-y : y > box.MaxY ? y-box.MaxY : 0.;
        return dx*dx + dy*dy < radius*radius;
    }

    static std::uint64_t Key(int x, int y)
    {
        // Mix both axes into the low bits for power-of-two bucket counts.
        const auto row = static_cast<std::uint32_t>(y);
        const auto column = static_cast<std::uint32_t>(x);
        return (std::uint64_t(row) << 32) | (column ^ (row * 2654435761u));
    }

    template<typename Predicate>
    void Search(Span span, Predicate stop) const
    {
        for (int y = span.Y0; y <= span.Y1; ++y)
        {
            for (int x = span.X0; x <= span.X1; ++x)
            {
                auto cell = Cells.find(Key(x, y));
                if (cell == Cells.end()) continue;
                for (Handle id : cell->second)
                {
                    const Entry& entry = Entries.find(id)->second;
                    // Emit only at the first shared cell of the two ranges.
                    // No per-query visited set or mutable stamps required.
                    if (x != span.X0 && x != entry.Coverage.X0) continue;
                    if (y != span.Y0 && y != entry.Coverage.Y0) continue;
                    if (stop(id, entry.Bounds)) return;
                }
            }
        }
    }

    Handle Next = 1;
    std::unordered_map<Handle, Entry> Entries;
    std::unordered_map<std::uint64_t, std::vector<Handle>> Cells;
};
}
