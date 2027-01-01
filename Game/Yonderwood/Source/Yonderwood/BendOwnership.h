#pragma once

#include "PlaceDefinition.h"
#include <cstdint>

namespace Farm::Bend
{
// Fine scenery only. Supports, query registrations, sounds and durable state
// remain with their original owners even while every slot here is empty.
class Ownership
{
    static constexpr int Owners = 2, Parts = 4;
    std::string Names[Owners];
    std::uint64_t Slots[Owners][Parts]{};

    static bool Qualified(const std::string& id)
    {
        return Places::ValidId(id) && id.find('.') != std::string::npos;
    }

    static bool Valid(int owner, int part)
    {
        return owner >= 0 && owner < Owners && part >= 0 && part < Parts;
    }

public:
    struct Handle
    {
        int Owner = -1, Part = -1;
        std::uint64_t Generation = 0;
    };

    bool Bind(const std::string& first, const std::string& second)
    {
        if (!Names[0].empty() || first == second || !Qualified(first) || !Qualified(second))
            return false;
        Names[0] = first;
        Names[1] = second;
        return true;
    }

    const std::string& Id(int owner) const
    {
        static const std::string Empty;
        return Valid(owner, 0) ? Names[owner] : Empty;
    }

    bool Has(int owner, int part) const
    {
        return Valid(owner, part) && Slots[owner][part] != 0;
    }

    bool Acquire(int owner, int part)
    {
        if (!Valid(owner, part) || Names[owner].empty() || Slots[owner][part]) return false;
        // Game thread only. Never reuse a ticket across a reset or a different slot.
        static std::uint64_t Next = 1;
        if (!Next) return false;
        Slots[owner][part] = Next++;
        return true;
    }

    bool Retire(int owner, int part)
    {
        if (!Has(owner, part)) return false;
        Slots[owner][part] = 0;
        return true;
    }

    Handle Ticket(int owner, int part) const
    {
        return Has(owner, part) ? Handle{owner, part, Slots[owner][part]} : Handle{};
    }

    bool Live(Handle h) const
    {
        return Has(h.Owner, h.Part) && Slots[h.Owner][h.Part] == h.Generation;
    }

    int Count(int owner) const
    {
        int count = 0;
        for (int part = 0; part < Parts; ++part)
            if (Has(owner, part)) ++count;
        return count;
    }
};
}
