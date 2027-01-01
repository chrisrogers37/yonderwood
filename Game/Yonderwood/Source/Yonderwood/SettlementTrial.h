#pragma once
#include "SettlementRoute.h"
#include "SettlementScene.h"
#include "PortableFixture.h"

namespace Farm::Settlement
{
// Lives only in an explicitly requested rehearsal. The rendered foreground is
// a two-area 09 pilot, the population experiment is the larger 06/07 registry.
class Trial
{
    Portable::Trial Journey;
    std::string Gesture;
    int Visits=0;
    bool Saved=false;

public:
    Scene Street;
    const Portable::World& State() const {return Journey.State();}
    int Crossings() const {return Visits;}
    bool HasSave() const {return Saved;}
    const std::string& ActiveBell() const {return Gesture;}

    template<class Ground>
    bool Start(Places::Frame origin,int count,bool reverse,unsigned seed, Ground stand)
    {
        if (!Street.Build(origin,count,reverse,seed)) return false;
        const auto pass=[&](Places::Vec foot) {
            const auto floor=Street.Queries.Ground(foot.X,foot.Y);
            return floor && std::abs(floor->Floor.Z-foot.Z)<.01 &&
                   !Street.Queries.Blocked(foot.X,foot.Y,26) && stand(foot);
        };
        if (count)
        {
            const auto* link=Street.Registry.FindCrossing(Portable::RoadId);
            if (!link || !Passable(Street.Registry,*link,pass)) return false;
        }
        // Start after the first calendar dawn with no historical deliveries.
        // A migrated outing may already have a delivery and must retain it.
        Portable::World world;
        world.Second=60120;
        world.Visitor.Place=Portable::HomeId;
        world.Bucket={"fixture.home.pail.0","fixture.home.yard.well",true};
        for (const auto& area : Street.Visible.Places)
            if (!Portable::AddArea(world,area.Id)) return false;
        return Journey.Load(Street.Visible,{},Portable::Encode(world));
    }

private:
    Passage Segment(Places::Vec from,Places::Vec to) const
    {
        // Reject a lost or aggregated Footing::TryMove sample explicitly.
        if (!Road::bounded(from) || !Road::bounded(to) ||
            Road::length(Road::delta(from,to))>7.+Road::epsilon) return Passage::Denied;
        if (!Journey.Expanded()) return Passage::Inside;
        const auto* link=Street.Registry.FindCrossing(Portable::RoadId);
        if (!link) return Passage::Denied;
        const auto& end=Journey.Away()?link->A:link->B;
        const auto* dest=Street.Registry.FindPlace(end.PlaceId);
        const auto& road=dest->Routes.front().Points;
        const auto seam=dest->Pose.World(end.AtEnd?road.back():road.front());
        const auto next=dest->Pose.World(end.AtEnd?road[road.size()-2]:road[1]);
        return Classify(from,to,seam,next);
    }

    bool Unstruck() const
    {
        return !Gesture.empty() && Street.Queries.Instances().Age(Gesture)<Nearby::Bells::Contact;
    }

    bool Settled() const
    {
        // 09 stores persistent effects only. Never rewind a live interaction
        // or let a discarded ring's cooldown survive a checkpoint restore.
        for (const auto& bell:Street.Bells)
            if (!Street.Queries.Instances().CanRing(bell.Id,FarmObjects{})) return false;
        return Gesture.empty();
    }

public:
    // Reject attempts to walk around the opening before footing commits.
    // A pending strike needs its original side. The hand can finish its
    // gesture while crossing once the strike is recorded.
    bool Allows(Places::Vec from,Places::Vec to) const
    {
        const auto step=Segment(from,to);
        return step==Passage::Inside || (step==Passage::Across && !Unstruck());
    }

    // Commit only after the engine accepted the segment. Never reposition.
    bool Move(Places::Vec from, Places::Vec to)
    {
        const auto step=Segment(from,to);
        if (step!=Passage::Across) return step==Passage::Inside;
        if (!Journey.Travel({false,false,Unstruck()})) return false;
        ++Visits;
        return true;
    }

    bool Use(const Nearby::Hit& hit,FarmObjects& hand)
    {
        if (!hit || hit.Id!=Places::Join(State().Visitor.Place,"yard.bell") ||
            !Street.Queries.Ring(hit,hand)) return false;
        Gesture=hit.Id;
        return true;
    }

    // Advance the common hand exactly once in the caller, alongside this step.
    bool Tick(double dt,std::string* strike=nullptr)
    {
        const auto struck=Street.Queries.Advance(dt);
        if (strike) *strike=struck;
        if (!struck.empty() && (struck!=Gesture || !Journey.Ring())) return false;
        if (!Gesture.empty() && Street.Queries.Instances().Age(Gesture)>=.85) Gesture.clear();
        return true;
    }

    bool AdvanceTo(std::int64_t second)
    {
        return Journey.AdvanceTo({false,false,!Gesture.empty()},second);
    }

    // The road rehearsal owns one full pail. The portable ledger remains
    // authoritative even when the supporting place has no detail resident.
    bool UsePail(bool moving)
    {
        if(!Settled() || !Journey.Expanded()) return false;
        PailPlacement pails;
        pails.Full[0]=State().Bucket.Full;
        const bool held=State().Bucket.Rest.empty();
        if(held && !pails.RestAtWell(0)) return false;
        return Journey.Observe({moving,false,false},held?-1:0,pails);
    }

    bool Save(bool moving)
    {
        if (!Settled() || !Journey.Record({moving,false,false})) return false;
        Saved=true;
        return true;
    }

    bool Restore(bool moving)
    {
        if (!Saved || moving || !Settled()) return false;
        // An in-place restore must not relocate the player to another area.
        auto candidate=Journey;
        if (!candidate.Load(Street.Visible,{},Journey.Saved()) ||
            candidate.State().Visitor.Place!=State().Visitor.Place) return false;
        Journey=std::move(candidate);
        return true;
    }
};
}
