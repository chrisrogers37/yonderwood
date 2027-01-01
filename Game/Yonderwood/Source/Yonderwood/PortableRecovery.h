#pragma once

#include "PortableCodec.h"
#include "PortableTransfer.h"
#include <utility>

namespace Farm::Portable
{
// One in-memory slot for the opt-in rehearsal. Only commit at rest, after
// the same reader used for restoration has validated the complete snapshot.
class Checkpoint
{
public:
    bool Record(const World& world, const Activity& activity, const PlacesList& registered,
                int version = 2)
    {
        if (!Safe(activity) || !Valid(world, registered)) return false;
        auto bytes = Encode(world, version);
        World verified;
        if (!Decode(bytes, registered, verified)) return false;
        Saved.swap(bytes);
        return true;
    }

    bool Restore(const std::string& bytes, World& world, const Activity& activity,
                 const PlacesList& registered)
    {
        World candidate;
        if (!Safe(activity) || !Decode(bytes, registered, candidate)) return false;

        // Keep the exact source even after migration. Stage it before replacing
        // either value because the input may be LastGood() or owned by world.
        std::string accepted = bytes;
        world = std::move(candidate);
        Saved.swap(accepted);
        return true;
    }

    const std::string& LastGood() const { return Saved; }

private:
    std::string Saved;
};
}
