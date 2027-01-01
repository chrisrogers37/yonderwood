#pragma once

#include "PailPlacement.h"
#include "PlaceExamples.h"
#include "PlaceRegistry.h"
#include "PortableRecovery.h"

namespace Farm::Portable
{
// Test content only. Use the original two definitions and reciprocal road.
// The trial stages the home exit by the barn and the arrival in the square.
// Both destinations are authored in local cm, never serialized.
inline constexpr char HomeId[] = "fixture.home";
inline constexpr char NeighborId[] = "fixture.neighbor";
inline constexpr char RoadId[] = "fixture.crossing.road";

inline Places::Region TrialPlaces(bool expanded, Places::Frame home, Places::Frame neighbor)
{
    auto region = Places::Example(true, expanded, expanded);
    for (auto& place : region.Places)
    {
        const bool away = place.Id == NeighborId;
        place.Pose = away ? neighbor : home;
        for (auto& object : place.Objects)
        {
            // The well socket is the center of its worn stone lip. Keep the
            // neighboring windlass decorative, even with a full pail on it.
            if (away && object.Id == "yard.well") object.At = {135, 0, 90.4};
            if (away && object.Id == "yard.bell")
            {
                object.At = {155, 62, 142};
                object.Yaw = 180; // The visitor stands on the entrance side.
            }
        }
    }
    return region;
}

// The normal outing has two pails. Only pail 0 participates in this trial.
// Occupant() alone returns the first match even if both slots claim the well.
inline bool SoleSupport(int held, const PailPlacement& pails)
{
    return pails.At[1].Yard != PailPlacement::Well &&
           (held == 0 || (held == -1 && pails.At[0].Yard == PailPlacement::Well));
}

// Resolve content after decoding, before replacing either the active world
// or its last good snapshot. A well-formed ID need not exist in this build.
class Trial
{
    Places::Registry Content;
    World Live;
    Checkpoint Slot;

    static bool Matches(const Places::Registry& registry, const World& state)
    {
        if (!state.Areas.count(HomeId) || (state.Areas.size() == 2 && !state.Areas.count(NeighborId)) ||
            state.Bucket.Id != Places::Join(HomeId, "pail.0")) return false;
        const auto* pail = registry.FindObject(state.Bucket.Id);
        if (!pail || pail->Type != Places::Kind::Pail) return false;
        for (const auto& pair : state.Areas)
        {
            const auto* place = registry.FindPlace(pair.first);
            if (!place) return false;
            for (const auto& item : place->Objects)
                if (item.Type == Places::Kind::Pail && Places::Join(place->Id, item.Id) != state.Bucket.Id)
                    return false;
            const auto* bell = registry.FindObject(Places::Join(pair.first, "yard.bell"));
            const auto* well = registry.FindObject(Places::Join(pair.first, "yard.well"));
            const auto expected = pair.first == HomeId ? Places::Kind::GardenWell : Places::Kind::DecorativeWell;
            if (!bell || bell->Type != Places::Kind::Bell || !well || well->Type != expected) return false;
        }
        return true;
    }

public:
    const World& State() const { return Live; }
    const std::string& Saved() const { return Slot.LastGood(); }
    bool Away() const { return Live.Visitor.Place == NeighborId; }
    bool Expanded() const { return Live.Areas.size() == 2; }

    // A test clock and inventory, with the actual water level and bell uses
    // from play. This moment is also checked against the historical v1 bytes.
    bool RecordFirst(const Places::Region& region, const Activity& activity,
                     int rings, int held, const PailPlacement& pails)
    {
        if (!Safe(activity) || held != 0 || !SoleSupport(held, pails) || !Saved().empty() || region.Places.size() != 1)
            return false;
        World first;
        first.Visitor = {HomeId, 3};
        first.Bucket = {Places::Join(HomeId, "pail.0"), {}, pails.Full[held]};
        if (!AddArea(first, HomeId) || !Advance(first, 60120)) return false;
        first.Areas.begin()->second.Rings = rings;
        return Load(region, activity, Encode(first, 1));
    }

    bool Load(const Places::Region& region, const Activity& activity, const std::string& bytes)
    {
        if (!Safe(activity)) return false;
        Places::Registry registry;
        if (!registry.Load(region)) return false;
        PlacesList ids;
        for (const auto& place : region.Places) ids.push_back(place.Id);
        World state;
        Checkpoint slot;
        if (!slot.Restore(bytes, state, activity, ids) || !Matches(registry, state)) return false;
        if (ids.size() == 2)
        {
            const auto* road = registry.FindCrossing(RoadId);
            if (!road || road->A.PlaceId != HomeId || road->B.PlaceId != NeighborId ||
                road->A.RouteId != "road" || road->B.RouteId != "road" ||
                !road->A.AtEnd || road->B.AtEnd) return false;
        }
        Content = std::move(registry);
        Live = std::move(state);
        Slot = std::move(slot);
        return true;
    }

    bool Record(const Activity& activity)
    {
        return Expanded() && Matches(Content, Live) && Slot.Record(Live, activity, Ids(Live));
    }

    // A single synchronous transfer. A moving or uncommitted hand cannot
    // cross or create a checkpoint. Do not cache an endpoint across reloads.
    bool Travel(const Activity& activity)
    {
        const auto* road = Content.FindCrossing(RoadId);
        if (!road) return false;
        const auto& from = road->A.PlaceId == Live.Visitor.Place ? road->A : road->B;
        const auto* to = Content.Across(from);
        return to && Content.Across(*to) == &from &&
               Cross(Live, activity, from.PlaceId, to->PlaceId);
    }

    bool Ring()
    {
        auto area = Live.Areas.find(Live.Visitor.Place);
        if (area == Live.Areas.end() || area->second.Rings >= 1000000) return false;
        ++area->second.Rings;
        return true;
    }

    // Sample committed support only. A remembered return spot on a held
    // pail never counts as a second owner.
    bool Observe(const Activity& activity, int held, const PailPlacement& pails)
    {
        if (!Safe(activity) || Live.Areas.empty() || !SoleSupport(held, pails)) return false;
        if (held == 0)
        {
            if (!Live.Bucket.Rest.empty() && !Lift(Live, activity, Live.Bucket.Id)) return false;
        }
        else
        {
            if (Live.Bucket.Rest.empty() &&
                !Rest(Live, activity, Places::Join(Live.Visitor.Place, "yard.well"))) return false;
        }
        Live.Bucket.Full = pails.Full[0];
        return true;
    }

    bool AdvanceTo(const Activity& activity, std::int64_t second)
    {
        return Safe(activity) && Advance(Live, second);
    }

    // Callers cannot dereference an absent registration before the first load.
    Places::Frame Pose() const
    {
        const auto* place = Content.FindPlace(Live.Visitor.Place);
        return place ? place->Pose : Places::Frame{};
    }

    const Places::Instance* NeighborObject(const std::string& local) const
    {
        return Content.FindObject(Places::Join(NeighborId, local));
    }

    Places::Vec NeighborSocket(const std::string& local) const
    {
        const auto* object = NeighborObject(local);
        const auto* place = Content.FindPlace(NeighborId);
        return place && object ? place->Pose.World(object->At) : Places::Vec{};
    }
};
}
