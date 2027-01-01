#pragma once

#include "DawnSchedule.h"
#include "PlaceDefinition.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace Farm::Portable
{
struct Area
{
    int Rings = 0;
    int Dawns = 0;
    std::string Last, Next;
};

struct Player
{
    std::string Place;
    int Berries = 0;
};

struct Pail
{
    std::string Id, Rest; // An empty Rest assigns sole support to the visitor.
    bool Full = false;
};

struct World
{
    std::int64_t Second = 0;
    Player Visitor;
    Pail Bucket;
    std::map<std::string, Area> Areas;
};

using PlacesList = std::vector<std::string>;

inline bool ValidPlaceId(const std::string& Id)
{
    return Id.size() <= 64 && Places::ValidId(Id);
}

inline PlacesList Ids(const World& State)
{
    PlacesList Result;
    for (const auto& Entry : State.Areas) Result.push_back(Entry.first);
    return Result;
}

namespace Detail
{
inline constexpr std::int64_t Limit = 315360000;
inline constexpr std::int64_t Dawn = Garden::Morning * 3600;
inline constexpr std::int64_t Day = 86400;

inline bool Separate(const std::string& A, const std::string& B)
{
    return A != B && A.find(B + ".") != 0 && B.find(A + ".") != 0;
}

// Only called with bounded nonnegative seconds. Count includes an exact endpoint.
inline int Elapsed(std::int64_t Second)
{
    return Second < Dawn ? 0 : static_cast<int>(1 + (Second - Dawn) / Day);
}

inline std::string Key(const std::string& Place, int Index)
{
    return Distant::EventKey({Places::Join(Place, "yard.bell"), Dawn + Index * Day});
}

inline bool Consistent(const std::string& Place, const Area& Local, int Count)
{
    return Local.Rings >= 0 && Local.Rings <= 1000000
        && Local.Dawns >= 0 && Local.Dawns <= Count
        && (Local.Dawns == 0 ? Local.Last.empty() : Local.Last == Key(Place, Count - 1))
        && Local.Next == Key(Place, Count);
}
}

inline bool Valid(const World& State, const PlacesList& Registered)
{
    if (State.Second < 0 || State.Second > Detail::Limit
        || State.Visitor.Berries < 0 || State.Visitor.Berries > 99
        || Registered.empty() || Registered.size() > 2 || Registered.size() != State.Areas.size())
        return false;

    bool VisitorFound = false;
    bool PailFound = false;
    bool Supported = State.Bucket.Rest.empty();
    for (const auto& Place : Registered)
    {
        if (!ValidPlaceId(Place)) return false;
        const auto Entry = State.Areas.find(Place);
        if (Entry == State.Areas.end()
            || !Detail::Consistent(Place, Entry->second, Detail::Elapsed(State.Second))) return false;

        // The fixture additionally resolves the instance against its content registry.
        VisitorFound |= State.Visitor.Place == Place;
        PailFound |= State.Bucket.Id == Places::Join(Place, "pail.0");
        Supported |= State.Bucket.Rest == Places::Join(Place, "yard.well");
    }
    return VisitorFound && PailFound && Supported
        && (Registered.size() == 1 || Detail::Separate(Registered[0], Registered[1]));
}

// Construction may precede assignment of the visitor and pail. Seed only future
// events, even if this place is registered exactly at dawn.
inline bool AddArea(World& State, const std::string& Place)
{
    if (State.Second < 0 || State.Second > Detail::Limit
        || !ValidPlaceId(Place) || State.Areas.size() >= 2) return false;
    const int Count = Detail::Elapsed(State.Second);
    for (const auto& Existing : State.Areas)
    {
        if (!ValidPlaceId(Existing.first) || !Detail::Separate(Existing.first, Place)
            || !Detail::Consistent(Existing.first, Existing.second, Count)) return false;
    }
    return State.Areas.emplace(Place, Area{0, 0, {}, Detail::Key(Place, Count)}).second;
}

inline bool Advance(World& State, std::int64_t ToSecond)
{
    if (ToSecond < State.Second || ToSecond > Detail::Limit || State.Areas.size() > 2
        || !Valid(State, Ids(State))) return false;

    Distant::DawnSchedule Jobs(State.Second / 3600.);
    std::map<std::string, Area*> Recipients;
    for (auto& Entry : State.Areas)
    {
        const auto Bell = Places::Join(Entry.first, "yard.bell");
        if (!Jobs.Add(Bell)) return false;
        Recipients.emplace(Bell, &Entry.second);
    }

    // Only registered bells can be dispatched. The schedule rejects a bad
    // endpoint before invoking any callback and orders ties by stable ID.
    if (!Jobs.AdvanceTo(ToSecond / 3600., [&](Distant::DawnEvent Event)
    {
        Area& Local = *Recipients.find(std::string(Event.Instance))->second;
        ++Local.Dawns;
        Local.Last = Distant::EventKey(Event);
    })) return false;
    for (const auto& Entry : Recipients)
        Entry.second->Next = Distant::EventKey({Entry.first, Jobs.NextSecond()});
    State.Second = ToSecond;
    return true;
}
}
