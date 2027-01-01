#include "PortableRehearsal.h"

#include "Evening.h"
#include "Clay.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NearbyQueries.h"
#include "PortableFixture.h"
#include "Stock.h"

// Everything here is discarded by Restart evening. There is no file path,
// normal input binding, serialized animation, actor or cached offer.
struct FPortableTrial
{
    Farm::Portable::Trial Journey;
    int FirstRings = 0;
    bool Accepted = false;
    FVector HomePivot;
    Farm::Nearby::Target Bell;
    TWeakObjectPtr<UProceduralMeshComponent> Bracket;
};

namespace Farm::Portable
{
namespace
{
Places::Region Content(bool expanded)
{
    // Two rehearsal sockets in existing scenery. The neighbor is a quarter
    // turn around a point 225 cm south of the village well's center.
    const auto home = Valley::At({408, -995});
    const auto neighbor = Valley::At({-13880, -299});
    return TrialPlaces(expanded, {{home.X, home.Y, home.Z}, 0}, {{neighbor.X, neighbor.Y, neighbor.Z}, 90});
}

FVector PositionOf(Places::Vec v) { return {v.X, v.Y, v.Z}; }

// The portable ledger owns these stepped mornings. Seed the ordinary
// cursor at the restored endpoint without replaying any household effects.
void BindClock(Life& day, std::int64_t second)
{
    day.Hour = second / 3600.;
    day.WorldDelta = {};
    day.Dawns = Distant::DawnSchedule(day.Hour);
    day.Dawns.Add(Places::Join("farm.home", "homestead"));
}

Activity CurrentActivity(const AWalker& w, const AHands& h)
{
    const auto& d = w.Day;
    return {d.Bucket.Active(d.Time) || d.Bucket.ReturnQueued || d.Bucket.Home >= 0,
            d.Moving || d.Feet.Airborne || d.Jump > 0 || d.Loft.Active() || d.Inside,
            w.Menu >= 0 || w.Sketch || d.KitchenOpen || d.PackOpen || d.Gesture.Busy() ||
            d.Doing != Aim::None || d.Choice != Aim::None || d.Touch > 0 || d.Pour > 0 ||
            d.Inspect > 0 || d.Yard.Gesture < .9 || d.Yard.BellAge < 2.8 ||
            d.Ewe.Holding != Supply::None || d.Meal.InHands() || d.Find(1) >= 0 ||
            d.Lift > 0 || d.CanDip > 0 || d.Home.Resting() || d.Dinner.Seated ||
            h.Click || h.Drag || !h.Held.IsEmpty() || !h.Pressed.IsEmpty()};
}

// The same presentation serves the active yard. The inactive yard retains
// only its facts. Restore the original attachment before every reset.
void Unmount(AWalker& w)
{
    auto& trial = *w.PortableTrial;
    if (auto* bracket = trial.Bracket.Get())
    {
        auto* bell = w.Parts.FindChecked(TEXT("YardBell")).Get();
        bell->AttachToComponent(w.Land, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        bell->SetRelativeLocation(trial.HomePivot);
        bracket->DestroyComponent();
        trial.Bracket.Reset();
    }
}

void Mount(AWalker& w)
{
    // The timber projects from the west upright. Bell, cord, clapper,
    // hand, sound and settle all keep their existing farm behavior.
    auto& trial = *w.PortableTrial;
    const auto* bell = trial.Journey.NeighborObject("yard.bell");
    check(bell); // Trial::Load validated it before the crossing.
    trial.Bell = Nearby::BellTarget(trial.Journey.Pose(), *bell);
    const FRotator turn(0, trial.Bell.Pose.Yaw, 0);
    const FVector pivot = PositionOf(trial.Bell.Pose.Origin) + turn.RotateVector({0, 30, 92});
    Clay wood;
    wood.Box({35, 0, 6}, {80, 12, 12}, Dye(0x734125));
    wood.Rod({68, 0, -34}, {26, 0, 0}, 4, 4, Dye(0x995a33));
    wood.Box({4, 0, 6}, {5, 13, 13}, Dye(0x443934));
    auto* bracket = wood.Mount(w.Land->GetOwner(), w.Lit, w.Land);
    bracket->SetRelativeLocationAndRotation(pivot, turn);
    w.Parts.FindChecked(TEXT("YardBell"))->AttachToComponent(
        bracket, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
    w.PortableTrial->Bracket = bracket;
}

void Arrive(AWalker& w, AHands& hands)
{
    // Rebuild transients through the very same restart used by the menu.
    // Detach just this test session so the regular reset cannot retain it.
    Unmount(w);
    auto trial = MoveTemp(w.PortableTrial);
    w.ResetEvening();
    w.PortableTrial = MoveTemp(trial);
    hands.Held.Reset();
    hands.Pressed.Reset();
    hands.ClearPointer();
    const auto& trip = w.PortableTrial->Journey;
    const auto& state = trip.State();
    BindClock(w.Day, state.Second);
    w.Day.Pails.Full[0] = state.Bucket.Full;
    if (state.Bucket.Rest.empty()) w.Day.PailHome = 0;
    else w.Day.Pails.RestAtWell(0);
    w.Position = PositionOf(trip.Pose().Origin);
    w.Day.SetFooting(XY(w.Position));
    w.Position.Z = w.Day.Feet.Z;
    w.Heading = trip.Pose().Yaw;
    w.Tilt = -8;
    if (trip.Away()) Mount(w);
}

bool Execute(AWalker& w, AHands& hands, const FString& op)
{
    const auto activity = CurrentActivity(w, hands);
    if (!Safe(activity)) return false;
    auto& trial = *w.PortableTrial;
    auto& trip = trial.Journey;
    if (op == TEXT("record"))
        return trip.RecordFirst(Content(false), activity, trial.FirstRings, w.Day.PailHome, w.Day.Pails);
    if (trip.Saved().empty() || !SoleSupport(w.Day.PailHome, w.Day.Pails)) return false;
    if (op == TEXT("restore") || op == TEXT("corrupt"))
    {
        auto bytes = trip.Saved();
        if (op == TEXT("corrupt")) bytes.pop_back();
        if (!trip.Load(Content(true), activity, bytes)) return false;
        Arrive(w, hands);
        return true;
    }
    if (!trip.Expanded()) return false;
    if (op == TEXT("sync")) return trip.Observe(activity, w.Day.PailHome, w.Day.Pails);

    // Reject unsampled or unsupported hand changes. A command that fails
    // must never change what was already recorded.
    const auto& bucket = trip.State().Bucket;
    if (w.Day.Pails.Full[0] != bucket.Full || bucket.Rest.empty() != (w.Day.PailHome == 0))
        return false;
    if (op == TEXT("keep")) return trip.Record(activity);
    if (op == TEXT("cross"))
    {
        if (FVector::Dist2D(w.Position, PositionOf(trip.Pose().Origin)) > 40 || !trip.Travel(activity))
            return false;
        Arrive(w, hands);
        return true;
    }

    // This clock is deliberately stepped. Day.Time still drives animation.
    if (op != TEXT("before") && op != TEXT("dawn") && op != TEXT("tomorrow")) return false;
    const auto second = op == TEXT("before") ? 111599 : op == TEXT("dawn") ? 111600 : 198000;
    if (!trip.AdvanceTo(activity, second)) return false;
    BindClock(w.Day, trip.State().Second);
    return true;
}
}

void Command(AWalker& w, AHands& hands, const FString& op)
{
    if (w.TestDir.IsEmpty()) return;
    if (!w.PortableTrial)
    {
        if (op != TEXT("begin") || !Safe(CurrentActivity(w, hands))) return;
        w.PortableTrial = MakeShared<FPortableTrial>();
        w.PortableTrial->HomePivot = w.Parts.FindChecked(TEXT("YardBell"))->GetRelativeLocation();
        w.PortableTrial->Accepted = true;
        BindClock(w.Day, 60120);
        return;
    }
    const bool accepted = Execute(w, hands, op);
    w.PortableTrial->Accepted = accepted;
}

void Clear(AWalker& w)
{
    if (w.PortableTrial) Unmount(w);
    w.PortableTrial.Reset();
}

void Rang(AWalker& w)
{
    auto& trial = *w.PortableTrial;
    if (trial.Journey.Saved().empty()) ++trial.FirstRings;
    else trial.Journey.Ring();
}

const Nearby::Target* VisitingBell(const AWalker& w)
{
    return w.PortableTrial && w.PortableTrial->Journey.Away() ? &w.PortableTrial->Bell : nullptr;
}

FVector RestPoint(const AWalker& w)
{
    if (w.PortableTrial)
    {
        const auto& trip = w.PortableTrial->Journey;
        const auto& rest = trip.State().Bucket.Rest;
        if (rest.empty() ? trip.Away() : rest == "fixture.neighbor.yard.well")
            return PositionOf(trip.NeighborSocket("yard.well"));
    }
    return Valley::At(WellRestSpot(), WellRestHeight);
}

void Describe(const AWalker& w, FJsonObject& out)
{
    out.SetBoolField(TEXT("portable"), w.PortableTrial.IsValid());
    if (!w.PortableTrial) return;
    const auto& trip = w.PortableTrial->Journey;
    out.SetBoolField(TEXT("accepted"), w.PortableTrial->Accepted);
    const auto& feet = w.Day.Feet;
    out.SetNumberField(TEXT("ground_z"), Valley::Height(XY(w.Position)));
    out.SetNumberField(TEXT("feet_x"), feet.At.X);
    out.SetNumberField(TEXT("feet_y"), feet.At.Y);
    out.SetNumberField(TEXT("base_z"), feet.ViewZ);
    out.SetStringField(TEXT("checkpoint"), UTF8_TO_TCHAR(trip.Saved().c_str()));
    if (trip.Saved().empty()) return;
    const auto& state = trip.State();
    out.SetStringField(TEXT("visitor"), UTF8_TO_TCHAR(state.Visitor.Place.c_str()));
    out.SetNumberField(TEXT("quantity"), state.Visitor.Berries);
    out.SetNumberField(TEXT("world_second"), state.Second);
    out.SetStringField(TEXT("item_id"), UTF8_TO_TCHAR(state.Bucket.Id.c_str()));
    out.SetStringField(TEXT("support"), UTF8_TO_TCHAR(state.Bucket.Rest.c_str()));
    out.SetBoolField(TEXT("item_full"), state.Bucket.Full);
    for (const auto& pair : state.Areas)
    {
        const FString key = UTF8_TO_TCHAR(pair.first.c_str());
        out.SetNumberField(key + TEXT(".rings"), pair.second.Rings);
        out.SetNumberField(key + TEXT(".dawns"), pair.second.Dawns);
        out.SetStringField(key + TEXT(".last"), UTF8_TO_TCHAR(pair.second.Last.c_str()));
        out.SetStringField(key + TEXT(".next"), UTF8_TO_TCHAR(pair.second.Next.c_str()));
    }
}
}
