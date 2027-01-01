#pragma once

#include "NearbyIndex.h"
#include "PlaceDefinition.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace Farm::PlaceAudio
{
inline constexpr std::size_t MaxVoices = 2;

enum class Kind { Wheel, River };

struct Emitter
{
    std::string Id;
    Kind Type;
    Places::Vec Anchor; // owner-local centimeters
    double Inner, Outer;
};

struct Signal
{
    std::string_view Id; // qualified, valid until owner retirement or registry destruction
    Kind Type{};
    Places::Vec Anchor{}; // world centimeters
    double Distance = 0, Gain = 0;
};

struct Selection
{
    std::size_t Count = 0, Candidates = 0;
    std::array<Signal, MaxVoices> Signals{};
};

class Emitters
{
public:
    bool Bind(std::string_view owner, const Places::Frame& frame, const Emitter& source)
    {
        if (!frame.Valid() || !source.Anchor.Valid() ||
            (source.Type != Kind::Wheel && source.Type != Kind::River) ||
            !(source.Inner >= 0 && source.Inner < source.Outer) || !std::isfinite(source.Outer))
            return false;

        auto id = Places::Join(owner, source.Id);
        const auto p = frame.World(source.Anchor);
        if (id.empty() || Ids.count(id) || !p.Valid()) return false;

        const double r = source.Outer;
        const auto handle = Index.Insert({p.X-r, p.Y-r, p.X+r, p.Y+r});
        if (!handle) return false;
        Ids.insert(id);
        Entries.emplace(handle, Binding{std::string(owner), {std::move(id), source.Type, p, source.Inner, r}});
        return true;
    }

    // Only for unloading an owner. Walking out of earshot needs no mutation.
    std::size_t Retire(std::string_view owner)
    {
        const std::string retiring(owner); // owner may be a slice of a selected Id
        const auto before = Entries.size();
        for (auto it = Entries.begin(); it != Entries.end(); )
        {
            if (it->second.Owner != retiring)
            {
                ++it;
                continue;
            }
            Index.Erase(it->first);
            Ids.erase(it->second.World.Id);
            it = Entries.erase(it);
        }
        return before - Entries.size();
    }

    Selection Select(Places::Vec eye) const
    {
        return Select(eye, [](const Signal& s) { return s.Gain; });
    }

    // Resolve the site's wall or shoreline before spending a voice on a source.
    template<class Attenuation>
    Selection Select(Places::Vec eye, Attenuation attenuate) const
    {
        Selection result;
        if (!eye.Valid()) return result;
        // Count every entry in the listener's cell, including misses in height.
        Index.Visit({eye.X, eye.Y, eye.X, eye.Y}, [&](Nearby::Handle handle, const Nearby::Box&)
        {
            ++result.Candidates;
            const auto& source = Entries.find(handle)->second.World;
            const auto p = source.Anchor;
            const double x = eye.X-p.X, y = eye.Y-p.Y, z = eye.Z-p.Z;
            const double distance = std::sqrt(x*x + y*y + z*z);
            if (distance >= source.Outer) return;
            const double t = std::min(1., (source.Outer-distance)/(source.Outer-source.Inner));
            Signal next{source.Id, source.Type, p, distance, t*t*(3.-2.*t)};

            next.Gain = attenuate(next);
            if (!(next.Gain > 0. && next.Gain <= 1.)) return;

            // Insertion into a fixed shortlist avoids sorting or allocating per tick.
            for (auto& slot : result.Signals)
            {
                if (slot.Id.empty())
                {
                    slot = next;
                    ++result.Count;
                    break;
                }
                if (next.Gain > slot.Gain || (next.Gain == slot.Gain && next.Id < slot.Id))
                    std::swap(next, slot);
            }
        });
        return result;
    }

private:
    struct Binding { std::string Owner; Emitter World; };
    Nearby::Index Index;
    std::unordered_map<Nearby::Handle, Binding> Entries;
    std::unordered_set<std::string> Ids;
};
}
