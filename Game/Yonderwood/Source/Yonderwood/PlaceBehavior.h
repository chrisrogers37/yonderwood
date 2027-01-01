#pragma once
#include "PlaceDefinition.h"
#include "BucketMotion.h"
#include "PailOffer.h"
#include "RoadObjects.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace Farm::Places
{
// One outing. Bind after registry validation. Only matching IDs and kinds
// survive a reload, and no references to the definitions are retained.
struct Behavior
{
private:
    struct State
    {
        std::string PlaceId;
        Kind Type;
        double Age = 10;
        bool Filled = false;
    };
    std::map<std::string, State> Objects;
    FarmObjects& Hand;
    BucketMotion Bucket{};

    // Allow accumulated frame rounding only at comparison time. Keep the
    // recorded ages exact for querying, rebinding and subsequent advances.
    static constexpr double Tolerance = 1e-10;
    bool Busy() const
    {
        // Both existing gesture rules reserve the hand for .9 seconds.
        return Hand.Gesture + Tolerance < .9 || Bucket.Active(Hand.Gesture + Tolerance);
    }

public:
    // The caller advances its single player hand once per active tick.
    explicit Behavior(FarmObjects& Player) : Hand(Player) {}

    bool Bind(const Region& Data)
    {
        decltype(Objects) Next;
        for (const auto& Area : Data.Places)
        {
            for (const auto& Object : Area.Objects)
            {
                const auto Id = Join(Area.Id, Object.Id);
                if (Id.empty()) return false;
                State Value{Area.Id, Object.Type};
                const auto Old = Objects.find(Id);
                if (Old != Objects.end() && Old->second.Type == Object.Type)
                {
                    Value = Old->second;
                    Value.PlaceId = Area.Id;
                }
                if (!Next.emplace(Id, Value).second) return false;
            }
        }
        Objects.swap(Next);
        return true;
    }

    // Rehydrate the existing rules from one shared hand and one object age.
    bool Use(const std::string& Id, bool HoldingPail = false)
    {
        const auto It = Objects.find(Id);
        if (It == Objects.end() || HoldingPail || Busy()) return false;
        State& Object = It->second;
        if (Object.Type == Kind::Bell)
        {
            FarmObjects Yard;
            Yard.Gesture = Hand.Gesture + Tolerance;
            Yard.BellAge = Object.Age + Tolerance;
            if (!Yard.Use(Aim::Bell)) return false;
            Object.Age = Yard.BellAge;
        }
        else if (Object.Type == Kind::DecorativeWell)
        {
            RoadObjects Road;
            Road.Gesture = Hand.Gesture + Tolerance;
            Road.WellAge = Object.Age + Tolerance;
            if (!Road.Use(Aim::Well)) return false;
            Object.Age = Road.WellAge;
        }
        else return false;
        Hand.Gesture = 0;
        Hand.Last = Object.Type==Kind::Bell ? Aim::Bell : Aim::Well;
        Bucket = {};
        return true;
    }

    // The caller supplies the held pail. Adapt it to a single occupied hand
    // slot in the existing offer rule without deriving a slot from its ID.
    bool Draw(const std::string& Well, const std::string& Pail)
    {
        const auto Source = Objects.find(Well), Held = Objects.find(Pail);
        if (Source == Objects.end() || Held == Objects.end() ||
            Source->second.Type != Kind::GardenWell || Held->second.Type != Kind::Pail ||
            Source->second.PlaceId != Held->second.PlaceId) return false;
        bool& Filled = Held->second.Filled;
        if (!DecidePailOffer(Aim::DrawWater, -1, 0, Filled, false, -1, Busy()).Available) return false;
        Filled = true;
        Hand.Gesture = 0;
        Hand.Last = Aim::DrawWater;
        Bucket.Draw(0);
        return true;
    }

    void Advance(double Dt)
    {
        if (!std::isfinite(Dt) || Dt <= 0) return;
        for (auto& Pair : Objects)
        {
            State& Object = Pair.second;
            if (Object.Type == Kind::Bell || Object.Type == Kind::DecorativeWell)
                Object.Age = std::min(10., Object.Age + Dt);
        }
    }

    bool Full(const std::string& Pail) const
    {
        const auto It = Objects.find(Pail);
        return It != Objects.end() && It->second.Type == Kind::Pail && It->second.Filled;
    }

    double BellAge(const std::string& Id) const
    {
        const auto It = Objects.find(Id);
        return It != Objects.end() && It->second.Type == Kind::Bell ? It->second.Age : -1.;
    }
};
}
