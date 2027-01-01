#pragma once

#include "PortableWorld.h"
#include <cstdint>
#include <locale>
#include <sstream>
#include <utility>

namespace Farm::Portable
{
namespace Codec
{
    // Two 64-byte place IDs plus all qualified references and decimal fields fit.
    constexpr std::size_t MaxBytes = 1024;

    // FNV-1a for accidental corruption of a test fixture.
    inline std::uint32_t Checksum(const std::string& body)
    {
        std::uint32_t value = 2166136261u;
        for (unsigned char byte : body)
            value = (value ^ byte) * 16777619u;
        return value;
    }
}

inline std::string Encode(const World& world, int version = 2)
{
    if ((version != 1 && version != 2) || (version == 1 && world.Areas.size() != 1) ||
        world.Areas.size() > 2 || !Valid(world, Ids(world)))
        return {};

    // A bare slash cannot be a qualified reference or a dawn key.
    const auto& pail = world.Bucket;
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << "world " << version << "\nsecond " << world.Second
           << "\nplayer " << world.Visitor.Place << ' ' << world.Visitor.Berries
           << "\npail " << pail.Id << ' ' << (pail.Rest.empty() ? "/" : pail.Rest)
           << ' ' << pail.Full << '\n';
    for (const auto& [id, area] : world.Areas)
        output << "area " << id << ' ' << area.Rings << ' ' << area.Dawns << ' '
               << (area.Last.empty() ? "/" : area.Last) << ' ' << area.Next << '\n';
    const auto checksum = Codec::Checksum(output.str());
    output << "check " << checksum << '\n';
    return output.str();
}

inline bool Decode(const std::string& bytes, const PlacesList& registered, World& out)
{
    if (bytes.empty() || bytes.size() > Codec::MaxBytes || registered.empty() || registered.size() > 2)
        return false;

    World candidate;
    std::istringstream input(bytes);
    input.imbue(std::locale::classic());
    int version = 0;
    std::string tag;
    if (!(input >> tag >> version) || tag != "world" || (version != 1 && version != 2) ||
        !(input >> tag >> candidate.Second) || tag != "second" ||
        !(input >> tag >> candidate.Visitor.Place >> candidate.Visitor.Berries) || tag != "player" ||
        !(input >> tag >> candidate.Bucket.Id >> candidate.Bucket.Rest >> candidate.Bucket.Full) ||
        tag != "pail")
        return false;
    if (candidate.Bucket.Rest == "/")
        candidate.Bucket.Rest.clear();

    while (input >> tag && tag == "area")
    {
        std::string id;
        Area area;
        if (candidate.Areas.size() == 2 || !(input >> id >> area.Rings >> area.Dawns >> area.Last >> area.Next))
            return false;
        if (area.Last == "/")
            area.Last.clear();
        if (!candidate.Areas.emplace(id, std::move(area)).second)
            return false;
    }

    // Verify the exact original version before migration. Re-encoding checks
    // semantic validity, order, delimiters, checksum and end of input together.
    if (tag != "check" || Encode(candidate, version) != bytes)
        return false;
    if (version == 1 && registered.size() == 2)
    {
        for (const auto& id : registered)
            if (!candidate.Areas.count(id) && !AddArea(candidate, id))
                return false;
    }
    if (!Valid(candidate, registered))
        return false;
    out = std::move(candidate);
    return true;
}
}
