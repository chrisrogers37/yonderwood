#include "SettlementTrial.h"
#include "ClimateCrossing.h"
#include "Components/AudioComponent.h"
#include "ClimateFile.h"
#include "BendTrial.h"
#include "FixtureBell.h"
#include "SettlementTiming.h"
#include "HandContact.h"
#include "Camera/CameraComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "CoreGlobals.h"
#include "EngineUtils.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"

namespace RoadView
{
using namespace Farm;
using Places::Vec;
using Places::Frame;
inline V World(Vec p){return {p.X,p.Y,p.Z};}
inline Vec Read(V p){return {p.X,p.Y,p.Z};}
inline FString Text(const std::string& value){return UTF8_TO_TCHAR(value.c_str());}
inline constexpr Frame WestRoad{{-14900,-650,-560},0};
const FName TrialTag(TEXT("SettlementRehearsal"));
const FName ObjectTag(TEXT("SettlementObject"));
const FName PailTag(TEXT("SettlementPail"));

struct Counts
{
    int All=0,Trial=0,Objects=0,Pails=0,Fine=0;
    int Fields=0,Impacts=0,Beds=0,Voices=0,Playing=0;
    explicit Counts(UWorld* world)
    {
        for(TActorIterator<AActor> it(world);it;++it)
            for(UActorComponent* component:it->GetComponents())
            {
                if(!component || !component->IsRegistered())continue;
                ++All;
                if(component->ComponentHasTag(TEXT("RainField")))++Fields;
                if(component->ComponentHasTag(TEXT("RainImpacts")))++Impacts;
                if(component->ComponentHasTag(TEXT("RainBed")))
                {
                    ++Beds;
                    auto* bed=CastChecked<UAudioComponent>(component);
                    if(bed->Sound)
                    {
                        ++Voices;
                        if(bed->IsPlaying() && bed->GetPlayState()!=EAudioComponentPlayState::Paused)++Playing;
                    }
                }
                if(component->ComponentHasTag(TEXT("BendDetail")))++Fine;
                if(!component->ComponentHasTag(TrialTag))continue;
                ++Trial;
                if(component->ComponentHasTag(ObjectTag))++Objects;
                if(component->ComponentHasTag(PailTag))++Pails;
            }
    }
};

struct Painter
{
    Clay Art;
    Frame Pose;
    explicit Painter(Frame pose):Pose(pose){Art.Joinery=true;}
    V At(Vec p)const{return World(Pose.World(p));}
    void Box(Vec center,Vec size,unsigned rgb,double yaw=0,double pitch=0,double roll=0)
    {
        Art.Box(At(center),World(size),Dye(rgb),FRotator(pitch,Pose.Heading(yaw),roll));
    }
    void Rod(Vec a,Vec b,double ra,double rb,unsigned rgb)
    {
        Art.Rod(At(a),At(b),ra,rb,Dye(rgb),10);
    }
    void Egg(Vec center,Vec radii,unsigned rgb)
    {
        Art.Egg(At(center),World(radii),Dye(rgb),10,6,FRotator(0,Pose.Yaw,0));
    }
    void Block(Vec,Vec){} // Registered once by Scene::Build.
    UProceduralMeshComponent* Mount(AWalker& w,bool object=false)
    {
        auto* part=Art.Mount(w.Land->GetOwner(),w.Grain,w.Land);
        part->ComponentTags.Add(TrialTag);
        if(object)part->ComponentTags.Add(ObjectTag);
        return part;
    }
};

void WaterStand(AWalker& w,const Places::Place& place,const Places::Instance& item,Farm::Bend::Window* window)
{
    Painter p({place.Pose.World(item.At),place.Pose.Heading(item.Yaw)});
    if(item.Type==Places::Kind::Pail)
    {
        p.Rod({0,0,70},{0,0,100},14,17,0x96582f);
        for(double z:{75.,96.})p.Rod({0,0,z},{0,0,z+3},17,17,0x443932);
        p.Rod({0,0,100},{0,0,101},15,15,0x537986);
        for(double x:{-16.,16.})p.Rod({x,0,95},{x,0,118},1.2,1.2,0x473c31);
        p.Rod({-16,0,118},{16,0,118},2,2,0x643c23);
        auto* pail=p.Mount(w,true);
        pail->ComponentTags.Add(PailTag);
        if(window)window->Pail=pail;
        return;
    }
    for(int j=0;j<4;++j)
        for(int i=0;i<10;++i)
        {
            const double a=36.*i+18.*(j%2), r=FMath::DegreesToRadians(a);
            p.Box({34.*FMath::Cos(r),34.*FMath::Sin(r),8.+17*j},{21,23,17},
                  (i+j)%2?0x94856e:0x796e61,a);
        }
    p.Rod({0,0,43},{0,0,46},28,28,0x405d68);
    if(window || item.Type==Places::Kind::GardenWell)
        p.Box({0,0,68},{78,38,4},0x76472b);
    p.Mount(w,true);
}

// Independent detail sweep. The extra components are real flower clumps,
// not extra settlements or additional interaction targets.
void Flowers(AWalker& w,Frame pose,int detail)
{
    for(int i=0;i<detail;++i)
    {
        Painter p(pose);
        Farm::Bend::Flowers(p,i);
        p.Mount(w);
    }
}
}

struct FSettlementTrial
{
    Farm::Settlement::Trial Walk;
    std::optional<Farm::Climate::Catalog> Scaled;
    std::optional<Farm::Climate::CrossingWeather> Pair;
    int Extra=0,RejectedRestores=0;
    bool Last=false;
    struct Leg
    {
        std::string Name,Region;
        int Effects,Voices,Playing;
    };
    struct Trace
    {
        std::vector<Leg> Legs;
        int Reads=0,Samples=0,Presentations=0,Voices=0,Duplicates=0;
        void Measure(int samples,int presentations,int voices)
        {
            Samples=FMath::Max(Samples,samples);
            Presentations=FMath::Max(Presentations,presentations);
            Voices=FMath::Max(Voices,voices);
            if(presentations>1 || voices>1)++Duplicates;
        }
    } WeatherTrace;

    const Farm::Climate::Catalog& ClimateData()const
    {
        return Scaled ? *Scaled : Farm::Climate::PackagedCatalog();
    }
    TUniquePtr<Farm::Bend::Window> Stream;
    Farm::Settlement::Timing Timer;
    Farm::Nearby::Hit Focus;
    struct Display
    {
        Farm::FixtureBell Rig;
        std::string Area;
        TWeakObjectPtr<UProceduralMeshComponent> Flag;
    };
    TArray<Display> Displays;
    FString Order;
    int Count=0,Detail=0,Images=0,ExpectedComponents=0;
    bool Ok=false;
    double Hour=0;

    void Mount(AWalker& w)
    {
        using namespace RoadView;
        for(const auto& area:Walk.Street.Visible.Places)
        {
            Painter p(area.Pose);
            if(area.Id==Farm::Portable::HomeId)
            {
                Farm::Settlement::PaintHome(p);
                if(!Stream)Flowers(w,area.Pose,Detail);
            }
            else Farm::Settlement::PaintNeighbor(p,!Stream);
            p.Mount(w);
            for(const auto& item:area.Objects)
                if(item.Type!=Farm::Places::Kind::Bell)WaterStand(w,area,item,Stream.Get());
        }
        for(const auto& bell:Walk.Street.Bells)
        {
            auto& display=Displays.AddDefaulted_GetRef();
            display.Area=bell.Area;
            auto& rig=display.Rig;
            const auto pose=bell.Target.Pose;
            rig.Mount(w,pose,bell.Post(),bell.PostSize,bell.Area!=Farm::Portable::HomeId);
            for(auto mesh:{rig.Body,rig.Cord,rig.Clapper,rig.Frame})mesh->ComponentTags.Add(TrialTag);
            rig.Body->ComponentTags.Add(ObjectTag);
            if(rig.Voice.IsValid())rig.Voice->ComponentTags.Add(TrialTag);
            Painter flag(pose);
            flag.Box({44,30,29},{3,24,38},0xc55232);
            flag.Box({42,30,31},{2,13,13},0xf6cb73,0,0,45);
            display.Flag=flag.Mount(w);
            display.Flag->SetVisibility(false);
        }
        ExpectedComponents=Counts(w.GetWorld()).Trial;
    }
};

void AWalker::EndPlay(const EEndPlayReason::Type reason)
{
    if(RoadTrial && RoadTrial->Stream)RoadTrial->Stream->Pool.Clear();
    Super::EndPlay(reason);
}

void AWalker::RefreshForecast()
{
    if(RoadTrial && !RoadTrial->Ok)return;
    if(HasCrossingWeather())return;
    if(!OutingWeather.Update(Farm::Climate::PackagedCatalog(),Map.Seed,ClimatePlace(),ForecastHour()))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid weather binding or clock at %.12g hours"),ForecastHour());
}

double AWalker::ForecastHour() const
{
    // The optional two-place rehearsal keeps its committed 09 endpoint.
    return RoadTrial ? RoadTrial->Walk.State().Second/3600. : Day.Hour;
}

std::string_view AWalker::ClimatePlace() const
{
    if(RoadTrial)return RoadTrial->Walk.State().Visitor.Place;
    return Farm::Valley::PlaceId(Farm::XY(Position));
}

bool AWalker::HasCrossingWeather() const
{
    return RoadTrial && RoadTrial->Pair.has_value();
}

const Farm::Weather::Sample& AWalker::Forecast() const
{
    if(!HasCrossingWeather())return OutingWeather.Read();
    const auto* sample=RoadTrial->Pair->ForPlace(ClimatePlace());
    check(sample);
    return *sample;
}

const Farm::Climate::Region& AWalker::ForecastRegion() const
{
    if(!HasCrossingWeather())return OutingWeather.Area();
    const auto* region=RoadTrial->Pair->RegionFor(ClimatePlace());
    check(region);
    return *region;
}

Farm::Climate::Environment AWalker::WeatherChannels() const
{
    if(!HasCrossingWeather())return Farm::ValleyWeather::Channels(Forecast());
    if(RoadTrial->Extra && RoadTrial->Timer.Running)++RoadTrial->WeatherTrace.Reads;
    return RoadTrial->Pair->At(RoadView::Read(Position));
}

void AWalker::ResetSettlement()
{
    using namespace RoadView;
    auto& s=*RoadTrial;
    s.Pair.reset();
    s.Scaled.reset();
    s.WeatherTrace={};
    s.RejectedRestores=0;
    s.Walk={};
    s.Focus={};
    s.Timer={};
    s.Ok=s.Walk.Start(WestRoad,s.Count,s.Order==TEXT("neighbor-first"),Map.Seed,[&](Vec foot){
        const Point at(foot.X,foot.Y);
        return Map.CanStand(at) && FMath::Abs(Valley::Height(at)-foot.Z)<1.;
    });
    if(!s.Ok)return;
    if(s.Count)
    {
        const auto& link=s.Walk.Street.Visible.Crossings.front();
        if(s.Extra)
        {
            s.Scaled=Climate::ScaleTrial(Climate::PackagedCatalog(),link.B.PlaceId,s.Extra,s.Last);
            if(!s.Scaled){s.Ok=false;return;}
            s.WeatherTrace.Legs.reserve(40);
        }
        s.Pair=Climate::CrossingWeather::Open(s.Walk.Street.Registry,link.Id,s.ClimateData(),Map.Seed,ForecastHour());
        if(!s.Pair){s.Ok=false;return;}
        InvalidateWeather();
    }
    if(s.Displays.IsEmpty())s.Mount(*this);
    if(s.Stream)s.Ok=s.Stream->Reset(s.Walk);
    for(auto& display:s.Displays)
    {
        display.Rig.Strikes=display.Rig.Plays=0;
        if(display.Rig.Voice.IsValid())display.Rig.Voice->Stop();
        display.Flag->SetVisibility(false);
    }
    Day.Hour=s.Hour=StartHour;
    Day.WorldDelta={};
    Day.Dawns=Distant::DawnSchedule(StartHour);
    Day.Dawns.Add(Places::Join("farm.home","homestead"));
}

void AWalker::SettlementCommand(const TArray<FString>& words,double now)
{
    using namespace RoadView;
    if(TestDir.IsEmpty() || !FParse::Param(FCommandLine::Get(),TEXT("Rehearsal")))return;
    // The script may record before the next Play and camera update.
    // Project the committed endpoint without advancing active time.
    auto project=[this]{
        RefreshForecast();
        Weather();
        ShowRain();
        // Reconcile just the weather bed. A zero-duration UpdateAudio would
        // pause the other sources and a full tick would advance them twice.
        UpdateWeatherSound(Sketch || Menu>=0 || Day.PackOpen || Day.KitchenOpen);
    };
    const auto& arg=words[1];
    if(words[0]==TEXT("settlement"))
    {
        const bool scale=words.Num()==7;
        const bool bend=(words.Num()==5 || scale) && words[4]==TEXT("bend");
        if(scale && ((words[5]!=TEXT("1") && words[5]!=TEXT("10") && words[5]!=TEXT("100")) ||
            (words[6]!=TEXT("first") && words[6]!=TEXT("last"))))return;
        if(RoadTrial || PlaceTrial || NearScene || (words.Num()!=4 && !bend))return;
        const int count=FCString::Atoi(*words[2]);
        const int detail=FCString::Atoi(*words[3]);
        if(detail!=1 && detail!=4)return;
        if(count!=0 && count!=1 && count!=10 && count!=100)return;
        if(bend && (count!=1 || detail!=4))return;
        if(count==0 ? arg!=TEXT("host") : (arg!=TEXT("home-first") && arg!=TEXT("neighbor-first")))return;
        RoadTrial=MakeShared<FSettlementTrial>();
        if(bend)RoadTrial->Stream=MakeUnique<Farm::Bend::Window>();
        RoadTrial->Order=arg;
        if(scale)
        {
            RoadTrial->Extra=FCString::Atoi(*words[5]);
            RoadTrial->Last=words[6]==TEXT("last");
        }
        RoadTrial->Count=count;
        RoadTrial->Detail=detail;
        ResetSettlement();
        if(RoadTrial->Ok)project();
        return;
    }
    if(!RoadTrial || !RoadTrial->Ok)return;
    auto& s=*RoadTrial;
    if(s.Pair && !s.Pair->Matches(s.ClimateData(),Map.Seed))
    {
        if(arg==TEXT("restore"))++s.RejectedRestores;
        return;
    }
    if(words[0]==TEXT("phase"))
    {
        const Counts counts(GetWorld());
        s.Ok &= counts.Objects==s.Walk.Street.Instances && counts.Pails==1 &&
                counts.Trial==s.ExpectedComponents;
        if(s.Extra && s.Timer.Running)
        {
            const auto& name=s.Timer.Phases.back().Name;
            auto& trace=s.WeatherTrace;
            trace.Measure(s.Pair->SampleCount(),counts.Fields,counts.Voices);
            if(counts.Beds!=1 || counts.Impacts>1 || counts.Fields!=1 ||
               counts.Voices!=RainStarts-RainStops)++trace.Duplicates;
            trace.Legs.push_back({name,ForecastRegion().Id,counts.Fields+counts.Impacts,counts.Voices,counts.Playing});
        }
        if(s.Stream && s.Timer.Running)
            s.Stream->Record(s.Walk,s.Displays,counts.Pails,counts.Fine,s.Timer.Phases.back().Name);
        s.Timer.Boundary(TCHAR_TO_UTF8(*arg),now,FPlatformMemory::GetStats().UsedPhysical,
                         counts.All,counts.Trial+counts.Fine,counts.Objects,s.Walk.Crossings(),GFrameCounter);
    }
    else if(arg==TEXT("tomorrow") || arg==TEXT("later"))
        s.Ok=s.Walk.AdvanceTo(s.Walk.State().Second+(arg==TEXT("later")?4:24)*3600);
    else if(arg==TEXT("dawn"))
    {
        const auto current=s.Walk.State().Second;
        const auto dawn=static_cast<std::int64_t>(Garden::NextHour(current/3600.,Garden::Morning))*3600;
        s.Ok=s.Walk.AdvanceTo(dawn-1) && s.Walk.AdvanceTo(dawn);
    }
    else if(arg==TEXT("save"))s.Ok=s.Walk.Save(Day.Moving);
    else if(arg==TEXT("restore"))
    {
        // A refused in-place load is not a broken rehearsal. Keep the
        // committed world, its cache and the original checkpoint playable.
        if(!s.Walk.Restore(Day.Moving)){++s.RejectedRestores;return;}
        s.Ok=s.Walk.AdvanceTo(s.Walk.State().Second);
    }
    else s.Ok=false;
    if(s.Ok && (arg==TEXT("dawn") || arg==TEXT("tomorrow") || arg==TEXT("later") || arg==TEXT("restore")))
    {
        if(s.Pair)s.Ok=s.Pair->Update(s.ClimateData(),Map.Seed,ForecastHour());
        if(s.Ok)
        {
            InvalidateWeather();
            project();
        }
    }
}

bool AWalker::ClearSettlement(Farm::Point from,Farm::Point to)const
{
    const auto& trial=RoadTrial->Walk;
    return RoadTrial->Ok && trial.Allows({from.X,from.Y,0},{to.X,to.Y,0}) &&
           trial.Street.Queries.Clear({from.X,from.Y},{to.X,to.Y},26.);
}

void AWalker::StepSettlement(Farm::Point from,Farm::Point to)
{
    auto& s=*RoadTrial;
    if(s.Ok)s.Ok=s.Walk.Move({from.X,from.Y,0},{to.X,to.Y,0});
}

void AWalker::SettlementInput(ERoadEvent event,double now)
{
    auto& s=*RoadTrial;
    switch(event)
    {
        case ERoadEvent::Frame:
            s.Timer.Frame(now);
            if(s.Extra && s.Timer.Running)
                s.WeatherTrace.Measure(s.Pair->SampleCount(),RainMesh && RainMesh->IsRegistered(),
                                       RainStarts-RainStops);
            break;
        case ERoadEvent::Moved:
            s.Timer.Moved(now,Walked);
            if(s.Count)Day.Notice=false;
            break;
        case ERoadEvent::Press:s.Timer.Press(now,Walked);break;
        case ERoadEvent::Release:s.Timer.Release(RoadView::Read(Position),Walked,Heading,Tilt,Prefs.HUD);break;
        case ERoadEvent::Shot:++s.Images;break;
    }
}

bool AWalker::AimSettlement(FVector head,FVector view,FVector pointer,bool click,bool activate)
{
    using namespace RoadView;
    auto& s=*RoadTrial;
    s.Focus={};
    if(!s.Ok || Day.Jump>0 || Day.Inspect>0)return false;
    if(s.Stream && s.Stream->Handle(s.Walk,head,click?pointer:view,activate,Day.Moving))return true;
    const auto& q=s.Walk.Street.Queries;
    s.Focus=q.Pick({Read(head),Read(view),Read(pointer),click});
    if(!s.Focus)return false;
    Day.Looking=Aim::Bell;
    Day.Target=World(s.Focus.Spot);
    Day.NearBellBlocked=!q.Ready(s.Focus,Day.Yard);
    return false;
}

bool AWalker::PullSettlement()
{
    auto& s=*RoadTrial;
    if(!s.Ok || !s.Walk.Use(s.Focus,Day.Yard))return false;
    Day.NearBellBlocked=true;
    return true;
}

void AWalker::AdvanceSettlement(double dt)
{
    auto& s=*RoadTrial;
    if(!s.Ok)return;
    std::string strike;
    s.Ok=s.Walk.Tick(dt,&strike);
    const auto& bells=s.Walk.Street.Queries.Instances();
    for(int i=0;i<s.Displays.Num();++i)
    {
        const auto& bell=s.Walk.Street.Bells[i];
        auto& display=s.Displays[i];
        auto& rig=display.Rig;
        const auto motion=bells.Motion(bell.Id);
        rig.Body->SetRelativeRotation(FRotator(0,bell.Target.Pose.Yaw,motion.Swing));
        rig.Cord->SetRelativeRotation(FRotator(0,0,motion.Cord));
        rig.Clapper->SetRelativeRotation(FRotator(0,0,motion.Clapper));
        const auto area=s.Walk.State().Areas.find(bell.Area);
        const bool raised=area!=s.Walk.State().Areas.end() && area->second.Rings%2!=0;
        if(display.Flag->IsVisible()!=raised)display.Flag->SetVisibility(raised);
        if(strike==bell.Id && rig.Voice.IsValid() && PlayNearStrike(rig.Voice.Get()))++rig.Plays;
        if(s.Stream && rig.Voice.IsValid() && rig.Voice->IsPlaying() &&
           (bells.Age(bell.Id)>=2.8 || Prefs.Volume<=0))rig.Voice->Stop();
    }
}

void AWalker::PoseSettlement()
{
    using namespace Farm;
    auto& s=*RoadTrial;
    if(s.Stream && s.Ok)
        s.Ok=s.Stream->Present<RoadView::Painter>(*this,s.Walk,Menu>=0 || Sketch || Day.PackOpen || Day.KitchenOpen);
    for(int i=0;i<s.Displays.Num();++i)
    {
        const auto& id=s.Walk.Street.Bells[i].Id;
        const auto& rig=s.Displays[i].Rig;
        if(rig.Voice.IsValid())
        {
            rig.Voice->SetVolumeMultiplier(Prefs.Volume);
            rig.Voice->SetPaused(Menu>=0 || Sketch || Day.PackOpen || Day.KitchenOpen);
        }
        if(id!=s.Walk.ActiveBell())continue;
        const auto cord=rig.Cord->GetComponentTransform();
        const auto cam=Eye->GetComponentTransform();
        const auto target=cam.InverseTransformPosition(cord.TransformPosition({0,0,-92}));
        if(target.X<5 || target.Size()>116.)continue;
        const auto axis=cam.InverseTransformVectorNoScale(cord.GetUnitAxis(EAxis::Z));
        const double age=s.Walk.Street.Queries.Instances().Age(id);
        const double reach=Ease(0,.26,age)*(1.-Ease(.54,.85,age));
        const auto grasp=HandleGrip::Align(target,axis,FVector::UpVector,1.,0.,false,true);
        auto& right=Poses[1];
        right=OnHandle(grasp,reach,.45*reach,HandleFingers::Profile::Upright);
        right.At=FMath::Lerp(V(34,26,-42),grasp.Palm,reach);
    }
}

namespace RoadView
{
void Samples(FJsonObject& parent,const TCHAR* key,const std::vector<double>& values)
{
    TArray<TSharedPtr<FJsonValue>> result;
    result.Reserve(static_cast<int32>(values.size()));
    for(double value:values)result.Add(MakeShared<FJsonValueNumber>(value));
    parent.SetArrayField(key,result);
}

void ClimateTimings(FJsonObject& trial,const FSettlementTrial& s,int fields)
{
    auto data=MakeShared<FJsonObject>();
    const auto& trace=s.WeatherTrace;
    data->SetNumberField(TEXT("extra"),s.Extra);
    data->SetStringField(TEXT("order"),s.Last?TEXT("last"):TEXT("first"));
    data->SetStringField(TEXT("revision"),Text(s.ClimateData().Revision));
    data->SetNumberField(TEXT("reads"),trace.Reads);
    data->SetNumberField(TEXT("samples"),s.Pair->SampleCount());
    data->SetNumberField(TEXT("presentations"),fields);
    data->SetNumberField(TEXT("peak_samples"),trace.Samples);
    data->SetNumberField(TEXT("peak_presentations"),trace.Presentations);
    data->SetNumberField(TEXT("peak_voices"),trace.Voices);
    data->SetNumberField(TEXT("duplicates"),trace.Duplicates);
    TArray<TSharedPtr<FJsonValue>> legs;
    for(const auto& leg:trace.Legs)
    {
        auto entry=MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("name"),Text(leg.Name));
        entry->SetStringField(TEXT("region"),Text(leg.Region));
        entry->SetNumberField(TEXT("effects"),leg.Effects);
        entry->SetNumberField(TEXT("voices"),leg.Voices);
        entry->SetNumberField(TEXT("playing"),leg.Playing);
        legs.Add(MakeShared<FJsonValueObject>(entry));
    }
    data->SetArrayField(TEXT("legs"),legs);
    trial.SetObjectField(TEXT("climate"),data);
}

void Timings(FJsonObject& state,const FSettlementTrial& s)
{
    state.SetNumberField(TEXT("count"),s.Count);
    state.SetNumberField(TEXT("detail"),s.Detail);
    state.SetNumberField(TEXT("initial_hour"),s.Hour);
    state.SetNumberField(TEXT("objects"),s.Walk.Street.Objects);
    state.SetNumberField(TEXT("definitions"),s.Walk.Street.Definitions);
    state.SetNumberField(TEXT("screenshots"),s.Images);
    state.SetBoolField(TEXT("realtime"),!FApp::UseFixedTimeStep());
    TArray<TSharedPtr<FJsonValue>> phases;
    for(const auto& p:s.Timer.Phases)
    {
        auto phase=MakeShared<FJsonObject>();
        phase->SetStringField(TEXT("name"),Text(p.Name));
        phase->SetNumberField(TEXT("frames"),p.Frames);
        phase->SetNumberField(TEXT("elapsed_ms"),p.ElapsedMs);
        phase->SetNumberField(TEXT("rss_bytes"),p.Bytes);
        phase->SetNumberField(TEXT("components"),p.Components);
        phase->SetNumberField(TEXT("fixture_components"),p.Fixture);
        phase->SetNumberField(TEXT("instances"),p.Instances);
        phase->SetNumberField(TEXT("crossings"),p.Crossings);
        phase->SetBoolField(TEXT("reached"),p.Reached);
        Samples(*phase,TEXT("ms"),p.Intervals);
        Samples(*phase,TEXT("latency_ms"),p.Latencies);
        TArray<TSharedPtr<FJsonValue>> stops;
        for(const auto& stop:p.Stops)
        {
            auto at=MakeShared<FJsonObject>();
            at->SetNumberField(TEXT("x"),stop.At.X);
            at->SetNumberField(TEXT("y"),stop.At.Y);
            at->SetNumberField(TEXT("z"),stop.At.Z);
            at->SetNumberField(TEXT("distance"),stop.Distance);
            at->SetNumberField(TEXT("heading"),stop.Heading);
            at->SetNumberField(TEXT("pitch"),stop.Pitch);
            at->SetBoolField(TEXT("hud"),stop.Hud);
            stops.Add(MakeShared<FJsonValueObject>(at));
        }
        phase->SetArrayField(TEXT("stops"),stops);
        phases.Add(MakeShared<FJsonValueObject>(phase));
    }
    state.SetArrayField(TEXT("phases"),phases);
}
}

void AWalker::RecordSettlement(FJsonObject& state)const
{
    using namespace RoadView;
    const auto& s=*RoadTrial;
    const Counts counts(GetWorld());
    const auto& world=s.Walk.State();
    auto trial=MakeShared<FJsonObject>();
    state.SetObjectField(TEXT("settlement"),trial);
    if(s.Pair)
    {
        auto crossing=MakeShared<FJsonObject>();
        static const TCHAR* const names[]={TEXT("clear"),TEXT("overcast"),TEXT("rain"),TEXT("mist")};
        crossing->SetStringField(TEXT("a"),names[int(s.Pair->A().Current)]);
        crossing->SetStringField(TEXT("b"),names[int(s.Pair->B().Current)]);
        crossing->SetNumberField(TEXT("weight"),s.Pair->Weight(Read(Position)));
        crossing->SetNumberField(TEXT("samples"),s.Pair->SampleCount());
        const auto& air=ValleyConditions;
        RoadView::Samples(*crossing,TEXT("channels"),{air.Cloud,air.Precipitation,air.Mist,air.Wind});
        state.SetObjectField(TEXT("crossing"),crossing);
        // Keep the settlement history record identical across rehearsal modes.
        state.SetNumberField(TEXT("restore_refusals"),s.RejectedRestores);
        if(s.Extra)ClimateTimings(*trial,s,counts.Fields);
    }
    trial->SetStringField(TEXT("order"),s.Order);
    trial->SetBoolField(TEXT("ok"),s.Ok && s.Timer.Ok && !s.Timer.Running &&
        counts.Trial==s.ExpectedComponents && counts.Objects==s.Walk.Street.Instances);
    trial->SetStringField(TEXT("place"),Text(world.Visitor.Place));
    trial->SetNumberField(TEXT("crossings"),s.Walk.Crossings());
    trial->SetNumberField(TEXT("second"),world.Second);
    trial->SetStringField(TEXT("pail"),Text(world.Bucket.Id));
    trial->SetStringField(TEXT("rest"),Text(world.Bucket.Rest));
    trial->SetBoolField(TEXT("full"),world.Bucket.Full);
    trial->SetNumberField(TEXT("copies"),counts.Pails);
    trial->SetNumberField(TEXT("instances"),counts.Objects);
    trial->SetNumberField(TEXT("components"),counts.Trial+counts.Fine);
    if(s.Stream)s.Stream->Write(*trial,s.Walk,s.Displays,counts.Pails,counts.Fine);
    trial->SetBoolField(TEXT("saved"),s.Walk.HasSave());
    auto areas=MakeShared<FJsonObject>();
    for(const auto& entry:world.Areas)
    {
        auto area=MakeShared<FJsonObject>();
        area->SetNumberField(TEXT("rings"),entry.second.Rings);
        area->SetNumberField(TEXT("dawns"),entry.second.Dawns);
        area->SetStringField(TEXT("last"),Text(entry.second.Last));
        area->SetStringField(TEXT("next"),Text(entry.second.Next));
        areas->SetObjectField(Text(entry.first),area);
    }
    trial->SetObjectField(TEXT("areas"),areas);
    trial->SetStringField(TEXT("contact"),Text(s.Walk.ActiveBell()));
    double gap=-1;
    const auto* palm=ArmMeshes[int(Grip::Count)+int(Grip::Handle)].Get();
    if(palm && palm->IsVisible())
        for(int i=0;i<s.Displays.Num();++i)
            if(s.Walk.Street.Bells[i].Id==s.Walk.ActiveBell())
            {
                const auto hand=palm->GetComponentTransform().TransformPosition(HandleGrip::Anchor<V>());
                const auto cord=s.Displays[i].Rig.Cord->GetComponentTransform().TransformPosition({0,0,-92});
                gap=V::Distance(hand,cord);
            }
    trial->SetNumberField(TEXT("gap_cm"),gap);
    if(!s.Timer.Phases.empty())Timings(*trial,s);
}
