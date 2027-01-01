#pragma once

#include "BendDetail.h"
#include "BendMeshes.h"
#include "SettlementTrial.h"
#include "Evening.h"
#include "HandContact.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Farm::Bend
{
// Snapshot the live view at each stop. Allocate JSON only after timing finishes.
struct Stop
{
    std::string Name,Place,Pail,Rest;
    int Home=0,Neighbor=0,Vertices=0,Pool=0,Voices=0,Playing=0,Plays=0;
    int HomeRings=0,NeighborRings=0,Pails=0,Stale=0,Duplicates=0,Gaps=0;
    bool Raised=false,Full=false;
    double SupportError=0;

    void Write(FJsonObject& out) const
    {
        out.SetStringField(TEXT("name"),UTF8_TO_TCHAR(Name.c_str()));
        out.SetStringField(TEXT("place"),UTF8_TO_TCHAR(Place.c_str()));
        out.SetStringField(TEXT("pail"),UTF8_TO_TCHAR(Pail.c_str()));
        out.SetStringField(TEXT("rest"),UTF8_TO_TCHAR(Rest.c_str()));
        out.SetNumberField(TEXT("home"),Home);
        out.SetNumberField(TEXT("neighbor"),Neighbor);
        out.SetNumberField(TEXT("vertices"),Vertices);
        out.SetNumberField(TEXT("pool"),Pool);
        out.SetNumberField(TEXT("voices"),Voices);
        out.SetNumberField(TEXT("playing"),Playing);
        out.SetNumberField(TEXT("plays"),Plays);
        out.SetNumberField(TEXT("home_rings"),HomeRings);
        out.SetNumberField(TEXT("neighbor_rings"),NeighborRings);
        out.SetNumberField(TEXT("pails"),Pails);
        out.SetNumberField(TEXT("stale"),Stale);
        out.SetNumberField(TEXT("duplicates"),Duplicates);
        out.SetNumberField(TEXT("gaps"),Gaps);
        out.SetBoolField(TEXT("raised"),Raised);
        out.SetBoolField(TEXT("full"),Full);
        out.SetNumberField(TEXT("support_error_cm"),SupportError);
    }
};

struct Window
{
    Meshes Pool;
    TWeakObjectPtr<UProceduralMeshComponent> Pail;
    Detail View;
    TArray<Stop> Legs;
    FVector Well[2]{};
    std::string Socket[2];
    bool Paused=false;

    static FVector Vector(Places::Vec p){return {p.X,p.Y,p.Z};}

    bool Reset(const Settlement::Trial& walk)
    {
        Pool.Clear();
        View={};
        Legs.Reset(40);
        const auto& registry=walk.Street.Registry;
        const auto* home=registry.FindPlace(Portable::HomeId);
        const auto* other=registry.FindPlace(Portable::NeighborId);
        if(!home || !other || !Pail.IsValid() || !View.Bind(*home,*other))return false;
        for(int i=0;i<2;++i)
        {
            Socket[i]=Places::Join(View.Parts.Id(i),"yard.well");
            const auto* item=registry.FindObject(Socket[i]);
            if(!item)return false;
            Well[i]=Vector((i?other:home)->Pose.World(item->At));
        }
        return true;
    }

    // Restrict the rehearsal's full bucket to the two physical well stands.
    // A held bucket has no second owner and takes the hand away from the bell.
    bool Handle(Settlement::Trial& walk,FVector head,FVector ray,bool activate,bool moving)
    {
        const auto& state=walk.State();
        const bool held=state.Bucket.Rest.empty();
        const int side=state.Visitor.Place==View.Parts.Id(0)?0:1;
        if(!held && state.Bucket.Rest!=Socket[side])return false;
        const FVector to=Well[side]+FVector(0,0,held?70:95)-head;
        if(to.Size()>185 || (to.GetSafeNormal()|ray)<.965)return held;
        if(activate && !moving)walk.UsePail(false);
        return true;
    }

    bool PosePail(AWalker& walker,const std::string& rest)
    {
        if(!Pail.IsValid() || !Pail->IsRegistered() || !Pail->IsVisible())return false;
        // The original vertices were authored in world space on the first well.
        if(!rest.empty())
        {
            if(rest!=Socket[0] && rest!=Socket[1])return false;
            const FVector offset=Well[rest==Socket[0]?0:1]-Well[0];
            if(!Pail->GetRelativeLocation().Equals(offset) || !Pail->GetRelativeRotation().IsNearlyZero())
                Pail->SetRelativeLocationAndRotation(offset,FRotator::ZeroRotator);
            return true;
        }
        const auto eye=walker.Eye->GetComponentTransform();
        const FRotator level(0,walker.Heading,0);
        const FVector target=eye.GetLocation()+level.RotateVector({46,29,-32});
        const FRotator rotation(0,walker.Heading+90,0);
        Pail->SetRelativeLocationAndRotation(target-rotation.RotateVector(Well[0]+FVector(0,0,118)),rotation);
        const auto handle=HandleGrip::Pail(eye.InverseTransformPosition(target),
            eye.InverseTransformVectorNoScale(rotation.Vector()),0.);
        walker.Poses[1]=OnHandle(handle,1.,.7);
        return true;
    }

    template<class Painter>
    bool Present(AWalker& walker,const Settlement::Trial& walk,bool paused)
    {
        Paused=paused;
        const FVector pos=walker.Position;
        auto render=[&](int owner,int part,bool acquire) {
            if(!acquire)return Pool.Drop(owner,part);
            const auto* place=walk.Street.Registry.FindPlace(View.Parts.Id(owner));
            if(!place)return false;
            Painter painter(place->Pose);
            if(place->Id==Portable::HomeId)Flowers(painter,part);
            else Settlement::PaintMarketDetail(painter,part);
            return Pool.Put(owner,part,walker.Land->GetOwner(),walker.Land,walker.Grain,painter.Art);
        };
        if(!View.Tick({pos.X,pos.Y,pos.Z},paused,[]{return FPlatformTime::Seconds();},render))
            return false;
        const auto live=Pool.Audit();
        View.Stale+=live.Stale;
        View.Duplicates+=live.Duplicates;
        for(int i=0;i<2;++i)
            if(live.Live[i]!=View.Parts.Count(i) || live.Live[i]!=View.Plan.Count(i))++View.Stale;
        return !View.Stale && !View.Duplicates && PosePail(walker,walk.State().Bucket.Rest);
    }

    template<class Rigs>
    Stop Read(const Settlement::Trial& walk,const Rigs& displays,int pails,int fine) const
    {
        Stop s;
        const auto& world=walk.State();
        const auto live=Pool.Audit();
        s.Place=world.Visitor.Place;
        s.Pail=world.Bucket.Id;
        s.Rest=world.Bucket.Rest;
        s.Full=world.Bucket.Full;
        s.Pails=pails;
        s.Home=live.Live[0];
        s.Neighbor=live.Live[1];
        s.Vertices=live.Vertices[0]+live.Vertices[1];
        s.Pool=live.Pool[0]+live.Pool[1];
        s.Stale=View.Stale+live.Stale+(fine!=s.Home+s.Neighbor);
        s.Duplicates=View.Duplicates+live.Duplicates;
        s.Gaps=View.Gaps;
        if(!Pail.IsValid())++s.Stale;
        else if(!s.Rest.empty())
        {
            const FVector base=Pail->GetComponentTransform().TransformPosition(Well[0]);
            s.SupportError=FVector::Distance(base,Well[s.Rest==Socket[0]?0:1]);
            if(s.SupportError>.1 || (s.Rest!=Socket[0] && s.Rest!=Socket[1]))++s.Stale;
        }
        const UAudioComponent* prior=nullptr;
        bool seen[2]{};
        for(const auto& d:displays)
        {
            const int side=d.Area==View.Parts.Id(0)?0:1;
            if(seen[side])++s.Duplicates;
            seen[side]=true;
            const auto it=world.Areas.find(d.Area);
            if(d.Area!=View.Parts.Id(side) || it==world.Areas.end() ||
               !d.Flag.IsValid() || !d.Flag->IsRegistered()){++s.Stale;continue;}
            const int rings=it->second.Rings;
            (side?s.NeighborRings:s.HomeRings)=rings;
            if(!side)s.Raised=d.Flag->IsVisible();
            if(d.Flag->IsVisible()!=(rings%2!=0))++s.Stale;
            if(!d.Rig.Voice.IsValid() || !d.Rig.Voice->IsRegistered()){++s.Stale;continue;}
            if(prior==d.Rig.Voice.Get())++s.Duplicates;
            prior=d.Rig.Voice.Get();
            ++s.Voices;
            s.Playing+=prior->IsPlaying();
            s.Plays+=d.Rig.Plays;
        }
        if(!seen[0] || !seen[1])++s.Stale;
        return s;
    }

    template<class Rigs>
    void Record(const Settlement::Trial& walk,const Rigs& displays,int pails,int fine,const std::string& name)
    {
        auto stop=Read(walk,displays,pails,fine);
        stop.Name=name;
        Legs.Add(MoveTemp(stop));
    }

    template<class Rigs>
    void Write(FJsonObject& trial,const Settlement::Trial& walk,const Rigs& displays,int pails,int fine) const
    {
        auto data=MakeShared<FJsonObject>();
        Read(walk,displays,pails,fine).Write(*data);
        data->SetBoolField(TEXT("paused"),Paused);
        data->SetNumberField(TEXT("operations"),View.Plan.Operations);
        data->SetNumberField(TEXT("max_ms"),View.Plan.MaxMs);
        data->SetNumberField(TEXT("overruns"),View.Plan.Overruns);
        data->SetNumberField(TEXT("cancellations"),View.Plan.Cancellations);
        TArray<TSharedPtr<FJsonValue>> stops;
        for(const auto& stop:Legs)
        {
            auto row=MakeShared<FJsonObject>();
            stop.Write(*row);
            stops.Add(MakeShared<FJsonValueObject>(row));
        }
        data->SetArrayField(TEXT("legs"),stops);
        trial.SetObjectField(TEXT("bend"),data);
    }
};
}
