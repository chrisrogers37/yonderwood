#include "Stock.h"
#include "NearbyTarget.h"
#include "FootingPath.h"
#include <limits>
#include "LoftWindow.h"
#include "StormCloth.h"
#include "ShutterContact.h"
#include "FarmWell.h"
#include "Evening.h"
#include "PortableRehearsal.h"
#include "PlaceRehearsal.h"
#include "BakerFrame.h"
#include "BakerSight.h"
#include "PlaceDefinition.h"
#include "Glenoran.h"
#include "Wayfinding.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"

using namespace Farm;
FVector AWalker::BoatSpot()
{
    return {-13870,Glenoran::Bank(-13870)+32,Glenoran::WaterZ+27};
}

void Controls::Read(const FJsonObject& Data)
{
    for(const auto& Pair:Data.GetObjectField(TEXT("keys"))->Values)
        for(const auto& Key:Pair.Value->AsArray())Keys.FindOrAdd(FString(*Pair.Key)).Emplace(FName(*Key->AsString()));
    Walk=Data.GetNumberField(TEXT("walk")); Run=Data.GetNumberField(TEXT("run")); Sprint=Data.GetNumberField(TEXT("sprint"));
    Rate=Data.GetNumberField(TEXT("clock")); Drain=Data.GetNumberField(TEXT("drain")); Recovery=Data.GetNumberField(TEXT("recovery"));
    Pick=Data.GetNumberField(TEXT("pick")); Fill=Data.GetNumberField(TEXT("fill"));
}
bool AWalker::Action(AHands* H,const TCHAR* Bind,bool Tap) const
{
    for(const FKey& K:Prefs.Keys.FindChecked(Bind))if(Tap?H->Tap(K):H->Down(K))return true;
    return false;
}
FString AWalker::Binding(const TCHAR* Bind) const
{
    return Prefs.Keys.FindChecked(Bind)[0].GetDisplayName().ToString();
}
void AWalker::SetUp()
{
    Lit=UMaterialInstanceDynamic::Create(Earth,this);
    auto* Timber=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Craft.M_Craft"));
    if(!Timber)UE_LOG(LogTemp,Fatal,TEXT("Missing weathered timber material"));
    Grain=UMaterialInstanceDynamic::Create(Timber,this);
    auto* Fine=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Detail.M_Detail"));
    if(!Fine)UE_LOG(LogTemp,Fatal,TEXT("Missing cloth and food material"));
    Handwork=UMaterialInstanceDynamic::Create(Fine,this);
    Wind=UMaterialInstanceDynamic::Create(Leaves,this);
    Flow=UMaterialInstanceDynamic::Create(Leaves,this);
    FlowerBanks={{1778,2984},{-3220,-5030},Map.Berry+Point(142,130),{-1146,-1830}};
    Landscape();
    MakeRain();
    StockFarm();
    Cottage();
    Doorway();
    HomeDetails();
    PrepareWorkbox();
    GardenBench();
    GardenSpinner();
    HerbBorder();
    PaddockBadge();
    OakHollow();
    BridgeStones();
    CastAndProps();
    PrepareLunch();
    PrepareShelf();
    LayTable();
    BuildCooking();
    DressPaddock();
    Woodland();
    FlowerBanks.Add({-1110,-6070}); // Daytime butterflies in the herb meadow.
    KilnHouse();
    Village();
    Riverside();
    MouseLog();
    RoadChimes();
    FruitScales();
    ReedBoat();
    MarketCart();
    WaysideDetails();
    ForestLife();
    PrepareBaker(BakerSpot());
    PrepareKingfisher();
    BankLife();
    MarketBreeze();
    Farm::BuildWayfinding(Map, Land, Grain);
    PreparePotter();
    Watermill();
    PrepareMillWheel();
    PrepareFergus();
    PrepareErrand();
    ChamomileClearing();
    HerbWorkshop();
    PrepareHerbBunch();
    WaterMist();
    SetupAudio();
    ResetEvening();
}
void AWalker::ResetEvening()
{
    if(PlaceTrial)Places::ClearTrial(*this);
    ClearNearby();
    if(PortableTrial)Portable::Clear(*this);
    Day=Life{};
    Storm.History.Reset();
    StormRippleTime=-1.;
    StopRainSound();
    RainLevels={};
    Day.Hour=StartHour;
    Day.Dawns=Distant::DawnSchedule(StartHour);
    Day.Dawns.Add(Places::Join("farm.home","homestead"));
    BakerAway={};
    // Restart can come from anywhere, outside the nearby hinge update.
    for(int W=0;W<UE_ARRAY_COUNT(LoftWindow::Windows);++W)
        for(int Side:{-1,1})
            Parts.FindChecked(LoftWindow::Leaf(W,Side))->SetRelativeRotation(
                FRotator(0,LoftWindow::Windows[W].Yaw+90.*Side,0));
    CanPoseTime=-1.;
    ShowChamomile();
    ShowMouseLog();
    ShowChimes();
    ShowScales();
    ShowWell();
    ShowBoat();
    CottageVoiceLeft=0;
    CookingVoice=false;
    Position=Valley::At(Map.Step);
    Day.SetFooting(Map.Step);
    PotterAttention=ResidentVisit{};
    BakerState=BakerBehavior{};
    PoolVisit=PassingVisit{};
    FlockAge=BirdFlight=-1;
    if(RoadTrial)ResetSettlement();
    RefreshForecast();
    StreetLife(0);
    Day.Animal=Map.Stray; Day.Woman=Map.Mending;
    Day.SongIn=FMath::Min(22.,Prefs.Interval*60.);
    Heading=180; Tilt=-9; Walked=0; InvalidateWeather(); Menu=-1; Sketch=false; BindingKey=false;
    Eye->SetRelativeLocation(FVector(0,0,Day.Stance));
    UpdateDoor(0);
    Weather();
}
void AWalker::StreetLife(float Dt)
{
    const auto Stall=BakerSpot();
    const double Counter=FVector::Dist2D(Position,Stall);
    const double Before=Day.Time-Dt;
    if(Counter<3400.){
        BakerAway.Resume(BakerState.Attention,Before);
        const auto View=BakerView({Stall.X,Stall.Y,Stall.Z},{Position.X,Position.Y,Position.Z+Day.Stance});
        BakerState.Attention.Advance(Dt,View);
        BakerState.Work=Distant::WorkSeconds(StartHour,Day.Hour);
        ++Day.BakerUpdates;
    }else{
        BakerAway.Leave(Before);
    }
    const double PoolDistance=FVector::Dist2D(Position,PerchSpot());
    BirdFlight=PoolVisit.Advance(Dt,PoolDistance,230.,320.,12.);

    // Components are prepared once. Visibility from a distance is preserved
    // while avoiding per-frame skeletal work back on the farm.
    if(Counter<3400.||Dt==0){
        const auto Cue=BakerState.Pose();
        ShowBaker({Day.Time,BakerState.Work,Cue.Look,{Cue.Target.X,Cue.Target.Y,Cue.Target.Z},Cue.Dip});
    }
    if(PoolDistance<3400.||Dt==0){
        ShowKingfisher();
        ShowBankLife();
    }
    ShowForestLife(Dt);
}
void AWalker::ShowStormLinen()
{
    const auto& Win=LoftWindow::Windows[0];
    const double Range=FVector::DistSquared(Position,Win.Center);
    if(Range>=2500.*2500.)return;
    const auto Inward=FRotator(0.,Win.Yaw+90.,0.).Vector();
    const bool ByGable=!Day.Inside&&((Position-Win.Center)|Inward)<0.&&Range<1400.*1400.;
    const auto* Panel=Parts.FindChecked(LoftWindow::Leaf(0,-1)).Get();
    const double HingeAngle=FMath::Abs(FRotator::NormalizeAxis(Panel->GetRelativeRotation().Yaw-Win.Yaw));
    if(Position.Z<=330.&&!ByGable&&Day.Time>0.&&Day.Time-Day.ShutterStart>1.)return;
    // Start with the existing closed folds. Their rest shape never depends
    // on the current time. Apply the measured hinge and the sampled wind.
    static const auto Rest=LoftWindow::LinenPanels(0.,0.).Points;
    const auto Pair=BreezeResponse::Curtain(Storm.Breeze,HingeAngle/90.,Win.Yaw);
    auto Points=Rest;
    for(auto& P:Points){
        const auto Shift=Farm::Storm::LinenOffset(Pair,P.X,P.Z);
        P+=FVector(Shift.X,Shift.Y,Shift.Z);
    }
    TArray<FVector> Normals;
    Normals.SetNumUninitialized(Points.Num());
    for(int I=0;I<Points.Num();I+=4){
        const auto Normal=((Points[I+1]-Points[I])^(Points[I+3]-Points[I])).GetSafeNormal();
        for(int J=0;J<4;++J)Normals[I+J]=Normal;
    }
    auto* Drapes=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("LoftLinen")).Get());
    Drapes->UpdateMeshSection(0,Points,Normals,{},{},{});
}

void AWalker::BeginLadder(bool Up)
{
    LadderOrigin=Position;
    LadderHeading=Heading;
    LadderTilt=Tilt;
    LadderStance=Eye->GetRelativeLocation().Z;
    Day.Inspect=Day.ParcelLift=0.;
    Day.Preview=Pocket::None;
    Day.Loft.Begin(Day.Time,Up);
    Day.Moving=Day.Sprinting=false;
    Day.Looking=Aim::None;
    Day.HintTime=0.;
    Day.Hint.Reset();
    Day.SheepInput.Cancel();
    Day.ShutterIndex=-1;
}

void AWalker::FollowLadder()
{
    const auto& Ride=Day.Loft;
    const auto F=Ride.Sample(Day.Time);
    // Enter the hatch between the ladder and the joist. Rise to full
    // height only as the head crosses from the eaves towards the ridge.
    const FVector Base=Ride.Up?LadderOrigin:Valley::At({-338,-2765});
    const FVector Top=Ride.Up?FVector(-104,-2748,344):LadderOrigin;
    const FVector Foot=FMath::Lerp(Base,FVector(-355,-2662,22),F.Approach);
    Position=FMath::Lerp(Foot,Top,F.Across);
    // Feet clear the last rung first. Keep the head low until the
    // player has room to straighten under the roof.
    Position.Z=22.+(322.-66.)*Ease(.15,.61,Ride.Path(Day.Time))+66.*F.Across;
    const double Stand=Life::StandingEyeHeight;
    const double Enter=Ride.Up?F.Approach:F.Across;
    const double Blend=Ride.Up?1.-Enter:Enter;
    const double EyeZ=22.+Stand+322.*F.Height+Blend*(LadderStance-Stand);
    // The middle of the climb faces the rails. Turn towards the rug
    // before stepping off, and unwind the same turn on the way down.
    const double Facing=90.+FRotator::NormalizeAxis(LadderHeading-90.)*Blend;
    Heading=Facing-(Ride.Up?178.*F.Turn:0.);
    Tilt=FMath::Lerp(-9.-10.*F.Turn,LadderTilt,Blend);
    Day.Stance=LoftMotion::ClearEye(Position.X,EyeZ)-Position.Z;
    Eye->SetRelativeLocation({0.,0.,Day.Stance});
    if(Ride.Finished(Day.Time)){
        Day.SetFooting(XY(Position),Ride.Up);
        Day.Loft={};
    }
}

void AWalker::Play(float Dt,AHands* H)
{
    if(Day.KitchenOpen){KitchenInput(H);return;}
    if(Day.PackOpen&&SatchelInput(H))return;
    if(Menu>=0||Action(H,TEXT("Menu"),true))
    {
        if(Sketch){Sketch=false;return;}
        Options(H);
        return;
    }
    if(Action(H,TEXT("Map"),true)&&Prefs.Map&&Prefs.HUD)Sketch=!Sketch;
    if(Sketch)return;
    if(Action(H,TEXT("Hide"),true)){
        Prefs.HUD=!Prefs.HUD;
        if(Day.Choice!=Aim::None&&!H->Drag)H->ClearPointer();
    }
    if(!Day.Loft.Active()&&Action(H,TEXT("Inspect"),true)&&Prefs.HUD&&Day.Choice==Aim::None&&
        Day.PailHome<0&&!Day.Bucket.Busy(Day.Time)&&!Day.Meal.InHands()&&!Day.Dinner.Seated&&Day.Dinner.Blend<=0&&!Day.Home.Resting()&&
        Day.Doing==Aim::None&&!Day.Gesture.Busy()&&Day.Pour<=0&&Day.Jump<=0){
        Day.Inspect=Day.ParcelLift=0;
        Day.Cooking.Cancel();
        Day.Preview=Pocket::None;
        Day.PackOpen=true;
        const auto List=Day.Contents();
        if(List.Find(Day.Selected)<0)Day.Selected=List.Count?List.Items[0]:Pocket::None;
        return;
    }
    // Every pausing overlay returns before this point. Waiting bypasses active time.
    const auto StepTime=Distant::Step(Dt,Prefs.Rate,Day.Choice!=Aim::None||Day.SpeechTime>0,false);
    Day.Time+=StepTime.ActiveSeconds;
    Day.PresentationStep=StepTime.PresentationSeconds;
    // The hinges remember their position while moving between rooms.
    if(FVector::DistSquared(Position,LoftWindow::Windows[0].Center)<2500.*2500.){
        for(int W=0;W<UE_ARRAY_COUNT(LoftWindow::Windows);++W){
            const auto& Win=LoftWindow::Windows[W];
            auto* LeftPanel=Parts.FindChecked(LoftWindow::Leaf(W,-1)).Get();
            double HingeAngle=FMath::Abs(FRotator::NormalizeAxis(LeftPanel->GetRelativeRotation().Yaw-Win.Yaw));
            // Give the hand time to find the catch before the leaves move.
            double Goal=Day.ClosedShutters.Contains(W)?0.:90.;
            if(Day.ShutterIndex==W&&Day.Time-Day.ShutterStart<ShutterContact::LatchDelay)Goal=HingeAngle;
            const bool MovingLeaf=HingeAngle!=Goal;
            if(MovingLeaf){
                HingeAngle=FMath::FInterpConstantTo(HingeAngle,Goal,double(Dt),ShutterContact::TravelRate);
                for(int S:{-1,1})Parts.FindChecked(LoftWindow::Leaf(W,S))->SetRelativeRotation(FRotator(0,Win.Yaw+S*HingeAngle,0));
            }
        }
    }
    if(!PortableTrial && !RoadTrial)Day.AdvanceBy(StepTime.WorldHours);
    const bool Climbing=Day.Loft.Active();
    UpdateDoor(Dt);
    if(Climbing){
        H->ClearPointer();
        FollowLadder();
    }
    else{
        Heading+=H->Delta.X*Prefs.Sensitivity;
        Tilt=FMath::Clamp(Tilt+H->Delta.Y*Prefs.Sensitivity*(Prefs.Invert?-1:1),-82.,82.);
        MovePlayer(Dt,H);
    }
    RefreshForecast();
    StreetLife(Dt);
    Day.Inspect=FMath::Max(0.,Day.Inspect-Dt);
    if(!Day.Inspect)Day.Preview=Pocket::None;
    Interact(H,Dt,!Climbing&&Action(H,TEXT("Use"),true),!Climbing&&Action(H,TEXT("Use")));
    AdvancePotterAttention(Dt);
    // Keep the return independent of the spoon. A step or a glance away
    // cancels cooking immediately, but the player still eases back down.
    const bool LeanIn=Day.Cooking.Remaining()>.46;
    Day.HearthLean=FMath::FInterpConstantTo(Day.HearthLean,LeanIn?1.:0.,double(Dt),1./(LeanIn?.86:.70));
    SeatPlayer(H,Dt);
    RestOutside(H,Dt);
    Day.Yard.Advance(Dt);
    if(NearScene)AdvanceNearby(Dt);
    if(RoadTrial)AdvanceSettlement(Dt);
    Day.Road.Advance(Dt);
    // Write a final settled pose, then leave idle components untouched.
    if(Day.Road.MouseAge<3.5)ShowMouseLog();
    if(Day.Road.ChimeAge<3.9)ShowChimes();
    if(Day.Road.ScaleAge<3.4)ShowScales();
    if(Day.Road.WellAge<4.5)ShowWell();
    if(Day.Road.BoatAge<5.8)ShowBoat();
    double LastStride=Day.SheepStride;
    Company(Dt);
    const double Gait=Day.Pet==Sheep::Roaming?Day.Roam.Speed/60.:(Day.SheepStride>LastStride?1.:0.);
    Day.Gait=FMath::FInterpTo(Day.Gait,Gait,Dt,10.);
    Day.Tuck=FMath::Max(0.,Day.Tuck-Dt);
    Day.Chew=FMath::Max(0.,Day.Chew-Dt);
    Day.Welcome=FMath::Max(0.,Day.Welcome-Dt);
    if(Day.Pet==Sheep::Settled)
    {
        Day.SheepHeading+=FMath::FindDeltaAngleDegrees(Day.SheepHeading,194.)*FMath::Min(1.,Dt*3.4);
        if((XY(Position)-Day.Animal).Size()<325&&Day.Ewe.Visit())
        {
            Day.Welcome=3.4;
            if(Day.HintTime<=0){Day.Hint=TEXT("She knows my step.");Day.HintTime=2.4;}
        }
    }
    Weather();
}
void AWalker::RestOutside(AHands* H,float Dt)
{
    auto& Rest=Day.Home;
    const double Before=Ease(0,1,Rest.Seat);
    Rest.Advance(Dt);
    if(!Rest.Resting())return;
    // As at supper the player's feet stay on safe ground. Only the camera
    // crosses the physical seat, so standing never needs a teleport.
    const double Blend=Ease(0,1,Rest.Seat);
    if(!H->Delta.IsNearlyZero())Day.SeatYaw=Day.SeatPitch=0;
    if(Rest.Sitting){
        Heading+=Day.SeatYaw*(Blend-Before);
        Tilt=FMath::Clamp(Tilt+Day.SeatPitch*(Blend-Before),-82.,82.);
    }
    const FVector Seat=BenchSpot()+FVector(0,7,78);
    Eye->SetRelativeLocation(FMath::Lerp(Eye->GetRelativeLocation(),Seat-Position,Blend));
}

namespace
{
struct CreekReach
{
    const Valley& Terrain;
    Footing::Support Ground(Footing::XY At)const { return Valley::Ground(At); }
    double Depth(Footing::XY At)const { return Terrain.Depth({At.X,At.Y}); }
    bool Gap(Footing::XY At)const { return River::InGap(At.X,At.Y); }
    // Open sky only. All solid obstructions here occupy their entire footprint.
    double Roof(Footing::XY)const { return std::numeric_limits<double>::infinity(); }
    River::Reject Clear(Footing::XY From,Footing::XY To)const
    {
        const Point A(From.X,From.Y),B(To.X,To.Y);
        if(!Valley::InBounds(B))return River::Reject::Boundary;
        return Terrain.ClearWalls(B,26.,&A)?River::Reject::None:River::Reject::Wall;
    }
};
}

void AWalker::MovePlayer(float Dt,AHands* H)
{
    if(Action(H,TEXT("Run"),true))Day.Jog=!Day.Jog;
    Day.Crouched=Action(H,TEXT("Crouch"));
    Day.Stance=FMath::FInterpTo(Day.Stance,Day.Crouched?106.:Life::StandingEyeHeight,Dt,12.);
    // The loft overlaps the kitchen in XY. Keep its floor and furniture separate.
    const bool Upstairs=Day.Inside && Position.Z>=340 && Valley::Indoors(XY(Position));
    const bool Pressed=Action(H,TEXT("Jump"),true);
    const bool JumpDown=Pressed||Action(H,TEXT("Jump"));
    // Pressed includes a release and another press between two updates.
    // Re-arm once per frame. Every committed substep still sees JumpDown.
    if(Pressed)Day.Feet.JumpHeld=false;
    bool CanJump=Pressed&&!Upstairs&&!Day.Crouched;
    const auto Ground=[this,Upstairs](Footing::XY At){
        if(NearScene)return NearbyFloor(At);
        return Upstairs?Footing::Support{344.,-1,1}:Valley::Ground(At);
    };
    Point P=XY(Position);
    const bool AtStream=!NearScene&&!RoadTrial&&!Upstairs&&River::NearCrossings(P.X,P.Y);
    const bool Wade=!(Day.Stream.Plan.Active&&Day.Stream.Plan.Deep)&&(NearScene?NearbyDepth(P):Map.Depth(P))>3;
    auto Axis=[&](const TCHAR* Pos,const TCHAR* Neg){return int(Action(H,Pos))-int(Action(H,Neg));};
    FVector Dir(Axis(TEXT("Forward"),TEXT("Back")),Axis(TEXT("Right"),TEXT("Left")),0);
    Dir=FRotator(0,Heading,0).RotateVector(Dir.GetSafeNormal());
    bool Fast=Action(H,TEXT("Sprint"))&&!Wade&&!Day.Crouched;
    bool Sprint=Fast&&(!Prefs.Stamina||!Day.Exhausted);
    float Speed=Day.Crouched?88:(Wade?104:(Sprint?Prefs.Sprint:((Day.Jog||Fast)?Prefs.Run:Prefs.Walk)));
    const Point Old=P;
    const CreekReach Reach{Map};
    auto Receive=[&](const Footing::Event& Event){Day.StepsTaken.Receive(Event,Prefs.Volume>0);};
    double Remaining=Dt;
    if(AtStream||Day.Stream.Plan.Active){
        Remaining=Day.Stream.Begin(Day.Feet,{Dir.X*Speed,Dir.Y*Speed},Speed,Dt,
                                   JumpDown,CanJump,Reach,Receive);
        P=Point(Day.Feet.At.X,Day.Feet.At.Y);
    }
    const Point Delta=XY(Dir)*Remaining*Speed;
    const int Steps=Remaining>0?FMath::Max(1,FMath::CeilToInt(Delta.Size()/7.)):0;
    // Push through the doorway just by walking. Wait for the leaf to clear.
    if(!Day.DoorOpen&&Day.Gesture.Kind!=Handling::Latch&&FMath::Abs(P.Y+2984)<61&&
       ((P.X<=-430&&P.X>-502&&Dir.X>.4)||(P.X>-430&&P.X<-252&&Dir.X<-.4)))
        Day.DoorOpen=true;
    auto CanMove=[&](Point To){
        if(NearScene)return NearbyStep(P,To);
        if(RoadTrial && !ClearSettlement(P,To))return false;
        if(Upstairs){
            if(To.Y < -3300 || To.Y > -2600 || To.X < -208 || To.X > 36)return false;
            if(To.X < -159 && To.Y < -2950)return false;
            if(To.X > -25 && To.Y > -2935)return false;
            return true;
        }
        const Footing::XY From{P.X,P.Y}, End{To.X,To.Y}, Woman{Day.Woman.X,Day.Woman.Y};
        if(FMath::Abs(To.X+410)<193&&FMath::Abs(To.Y+2984)<140){
            if(Day.DoorAngle<.80&&!FootingPath::ClearsGate(From,End,{-465,-3065},{-375,-2903}))return false;
            if(!ClearsDoor(P,To,Day.DoorAngle))return false;
        }
        return Map.CanStand(To,26.,&P)
          && ((To-Day.Woman).Size()>42||(To-Day.Woman).Size()>(P-Day.Woman).Size())
          && FootingPath::ClearsSegment(From,End,Woman,Woman,42.);
    };
    // A rejected attempt spends no time and produces no cue. When blocked,
    // advance in place so the same jump can end even against a closed door.
    auto Advance=[&](Point To){
        if(AtStream){
            const auto Part=River::Advance(Day.Feet,{To.X,To.Y},Remaining/Steps,Speed,
                                           JumpDown,CanJump,false,Reach);
            Day.Stream.Record(Part,Reach,Receive);
            if(!Part.Motion.Accepted)return false;
            P=To;
            return true;
        }
        const auto Result=Footing::TryMove(Day.Feet,{To.X,To.Y},Remaining/Steps,Speed,
                                           JumpDown,CanJump,Ground);
        if(!Result.Accepted)return false;
        if(RoadTrial && P!=To)StepSettlement(P,To);
        for(int J=0;J<Result.Count;++J)
            Receive(Result.Events[J]);
        P=To;
        return true;
    };
    auto Try=[&](Point To){return (AtStream||CanMove(To))&&Advance(To);};
    for(int I=0;I<Steps;++I)
    {
        const Point To=P+Delta/Steps;
        if(To==P || !(Try(To)||Try({To.X,P.Y})||Try({P.X,To.Y})))Advance(P);
    }
    Day.VZ=Day.Feet.VZ;
    Day.Jump=Day.Feet.Airborne?FMath::Max(0.,Day.Feet.Z-Day.Feet.Floor.Z):0.;
    double Dist=(P-Old).Size();
    Day.Moving=Dist>.01;
    Day.Sprinting=Sprint&&Day.Moving;
    Walked+=Dist;
    // Keep legacy load and cloth motions on the same, supported stride clock.
    Day.Travel=Day.Feet.Phase*Footing::Turn/.065;
    if(Prefs.Stamina&&Day.Sprinting)
    {
        Day.Breath=FMath::Max(0.,Day.Breath-Dt*Prefs.Drain);
        if(Day.Breath<=0)Day.Exhausted=true;
    }
    else if(Prefs.Stamina)
    {
        Day.Breath=FMath::Min(1.,Day.Breath+Dt*Prefs.Recovery);
        if(Day.Breath>=.42)Day.Exhausted=false;
    }
    Day.StaminaFade=Day.Breath<1?1:FMath::Max(0.,Day.StaminaFade-1.5*Dt);
    Position=FVector(P,Day.Feet.Z);
    bool Indoors=Valley::Indoors(P);
    if(Indoors!=Day.Inside)
    {
        ++Day.Crossings;
        Day.Inside=Indoors;
        if(!Indoors&&Day.Find(1)>=0){Day.Bowls[Day.Find(1)]=0;Day.Gesture={};}
        if(Indoors&&Day.Pet==Sheep::Following)
        {
            Day.Pet=Sheep::Waiting; Day.Hoofprints.Reset();
        }
    }
    Day.Notice=P.X< -14800&&FMath::Abs(P.Y+610)<380;
    if(RoadTrial)SettlementInput(ERoadEvent::Moved,FPlatformTime::Seconds());
    const double Bob=Day.Feet.ViewZ-Day.Feet.Z+Day.StepsTaken.Eye(Day.Feet);
    if(Upstairs)Day.Stance=LoftMotion::ClearEye(P.X,Position.Z+Day.Stance)-Position.Z;
    Eye->SetRelativeLocation(FVector(0,0,Day.Stance+Bob));
}
void AWalker::AdvanceHands(double Dt,const FVector& Head,const FVector& View)
{
    auto& D=Day;
    auto& ActionInHand=D.Gesture;
    if(!ActionInHand.Busy())return;
    const bool Turned=(View|(D.HandTarget-Head).GetSafeNormal())<.32;
    const bool Interrupted=Turned||D.Moving||D.Jump>0;
    // Follow through while leaving the shelf. A turn after contact must
    // neither drop the bowl nor snap it across the view.
    if(Interrupted&&ActionInHand.Committed&&ActionInHand.Bowl())Dt*=2.;
    const bool Harvesting=ActionInHand.Kind==Handling::Harvest;
    if(!ActionInHand.Advance(Dt,Interrupted)){
        if(Harvesting&&!ActionInHand.Busy())D.HarvestEndedAt=D.Time;
        return;
    }
    if(ActionInHand.Kind==Handling::Harvest){
        FinishHarvest(ActionInHand.Index);
    }else if(ActionInHand.Kind==Handling::Latch){
        D.DoorOpen=!D.DoorOpen;
        ++D.DoorUses;
    }else if(ActionInHand.Bowl()){
        D.Bowls[ActionInHand.Index]=ActionInHand.Destination;
        if(D.Find(2)>=0&&D.Find(3)>=0&&D.Invites==0){
            D.Greeting=0;
            D.Invites=1;
            D.InvitationAt=D.Time;
            D.Phase=0;
            D.WomanState=Stitch::Glance;
            D.Acknowledged=0;
        }
    }
}

void AWalker::Interact(AHands* H,float Dt,bool Press,bool Held)
{
    auto& D=Day;
    Point P=XY(Position);
    FVector Head=Position+FVector(0,0,D.Stance);
    FVector View=FRotator(Tilt,Heading,0).Vector(),Origin,Pointer=View;
    bool MouseDown=H->Down(EKeys::LeftMouseButton)&&!H->Drag;
    const bool Click=H->Click;
    // A press on the sheep owns its release even if we have walked away.
    if(H->SheepPointer)H->Click=false;
    const bool PointerPress=H->Tap(EKeys::LeftMouseButton);
    bool PointerAction=(Click||MouseDown)&&(!D.SheepInput.Active()||D.SheepInput.UsingPointer());
    bool HasPointer=PointerAction && H->DownAt.X>=0 &&
        H->DeprojectScreenPositionToWorld(H->DownAt.X,H->DownAt.Y,Origin,Pointer);
    // A shutter offer lasts only for this selection. Timed messages keep their own lifetime.
    D.ShutterHint.Reset();
    D.HintTime=FMath::Max(0.,D.HintTime-Dt);
    if(!D.HintTime)D.Hint.Reset();
    D.Greeting=FMath::Max(0.,D.Greeting-Dt);
    D.Petting=FMath::Max(0.,D.Petting-Dt);
    D.Touch=FMath::Max(0.,D.Touch-Dt);
    D.StrokeLeft=FMath::Max(0.,D.StrokeLeft-Dt);
    if(D.Withdrawing&&D.StrokeLeft<=0)D.Petting=0;
    if(D.StrokeLeft>0){
        const FVector Toward=(Valley::At(D.Animal,72.-22.*D.Rest)-Head).GetSafeNormal();
        if(D.Moving||D.Jump>0||D.Inside||(View|Toward)<.60||(P-D.Animal).Size()>215)
            InterruptStroke();
    }
    AdvanceHands(Dt,Head,View);
    if(D.Cooking.Active()){
        const FVector Toward=(FVector(-6,-3272,120)-Head).GetSafeNormal();
        if(!D.Inside||D.Moving||D.Jump>0||(View|Toward)<.65)D.Cooking.Cancel();
        else D.Cooking.Advance(Dt);
    }
    auto Tell=[&](const TCHAR* Words){D.Hint=Words; D.HintTime=2.1;};
    AdvanceGardenPour(Dt);
    if(PlaceTrial && Places::PlayTrial(*this,Dt,Press)){
        Press=false;
        Held=false;
    }
    if(!Map.InPen(P)&&D.Ewe.Holding!=Supply::None &&
       !(D.Ewe.Holding==Supply::Blanket && P.X> -1530 && P.X<1340 && P.Y> -1650 && P.Y<810))
    {
        D.Ewe.Leave();
        D.WoolReturnedAt=-1.;
        Tell(TEXT("I put it back."));
    }
    D.SpeechTime=FMath::Max(0.,D.SpeechTime-Dt);
    UpdatePotter(P);
    UpdateFergus(P,Dt);
    D.Row=-1;
    D.Looking=Aim::None;
    D.ParcelLift=FMath::Max(0.,D.ParcelLift-Dt);
    const bool WasEating=D.Meal.Eating();
    D.Meal.Advance(Dt);
    if(WasEating&&!D.Meal.Eating())D.Jam.FinishMeal();
    if(D.Dinner.Seated||D.Dinner.Blend>0||D.Home.Resting()||D.Choice!=Aim::None||
       D.Meal.InHands()||Action(H,TEXT("Lunch"),true))D.SheepInput.Cancel();
    if(D.Dinner.Seated||D.Dinner.Blend>0){
        if(D.Dinner.Seated&&(D.Moving||D.Crouched||D.Jump>0||Action(H,TEXT("Jump"),true)||
            Action(H,TEXT("Inspect"),true)||Action(H,TEXT("Lunch"),true)||
            (D.Dinner.Blend==1.&&(Press||H->Click))))D.Dinner.Stand();
        return;
    }
    if(D.Home.Resting()){
        if(D.Home.Sitting && (Press||H->Click||D.Moving||D.Crouched||D.Jump>0||
            Action(H,TEXT("Inspect"),true)||Action(H,TEXT("Lunch"),true))){
            D.Home.Leave();
        }
        return;
    }
    if(D.Loft.Active())return;
    // Each reach chooses its own end. A trip can arrive from the opposite
    // direction, and re-evaluating during the turn would flip the wrist.
    auto ChooseBailEnd=[&](){
        D.PailReversed=FMath::Abs(FRotator::NormalizeAxis(Heading-8.))>90.;
    };
    auto LowerPail=[&](){
        ChooseBailEnd();
        D.Bucket.Return(D.Time,D.PailFull(),D.PailHome);
        D.Looking=Aim::None;
        D.PailHome=-1;
        D.Hint.Reset(); D.HintTime=0.;
    };
    if(D.Bucket.ReturnQueued){
        if(!D.Bucket.Active(D.Time))LowerPail();
        return;
    }
    if(D.Bucket.Busy(D.Time))return;
    // A live pour owns one destination even if the player looks away.
    // Completing it here also lets restart or dawn discard an unfinished trip.
    if(D.Bucket.Home>=0){
        if(D.Bucket.Kind==BucketMotion::Action::Tip){
            D.TroughFull[D.Bucket.Trough]=true;
            Tell(TEXT("Fresh water. I’ll leave the bucket here."));
        }else if(D.Bucket.Kind==BucketMotion::Action::Lower){
            if(D.Pails.At[D.Bucket.Home].Yard!=PailPlacement::Well)Tell(TEXT("Bucket returned."));
        }
        D.Bucket={};
    }
    const bool CarryingPail=D.PailHome>=0;
    if(CarryingPail && (Action(H,TEXT("Inspect"),true)||Action(H,TEXT("Lunch"),true)))
        Tell(TEXT("I'll put the bucket back first."));
    // Use aims through the camera even while the pointer is held. Only a
    // successfully projected click may start a shutter or ladder action.
    const bool MouseAim=!Press&&HasPointer&&H->DownAt.Y>=0;
    auto HandleWindow=[&](int Start,int End){
        if(CarryingPail||!D.Inside||D.Touch>0.||D.Choice!=Aim::None||
           D.Gesture.Busy()||D.Find(1)>=0||D.Meal.InHands()||D.Doing!=Aim::None)return false;
        for(int W=Start;W<End;++W){
            const auto& Win=LoftWindow::Windows[W];
            const FVector Ray=Win.Center-Head;
            const auto Inward=FRotator(0,Win.Yaw,0).RotateVector(FVector(0,1,0));
            const auto Direction=Ray.GetSafeNormal();
            const bool CanUse=ShutterContact::Aligned(Ray.Size(),Direction|View,Ray|Inward);
            if(!(MouseAim?ShutterContact::Aligned(Ray.Size(),Direction|Pointer,Ray|Inward):CanUse))continue;
            const auto Offer=ShutterContact::Decide(D.Time-D.ShutterStart,D.ClosedShutters.Contains(W),Press,H->Click&&MouseAim);
            if(Offer.Activate){
                D.Inspect=D.ParcelLift=0.;
                D.Preview=Pocket::None;
                D.ShutterIndex=W;
                D.ShutterStart=D.Time;
                if(!D.ClosedShutters.Remove(W))D.ClosedShutters.Add(W);
            }
            if(*Offer.Verb){
                const FString Input=CanUse?Binding(TEXT("Use"))+TEXT(" / Click   "):FString(TEXT("Click   "));
                D.ShutterHint=Input+UTF8_TO_TCHAR(Offer.Verb);
            }
            return true;
        }
        return false;
    };
    if(Position.Z>=340){if(HandleWindow(0,1))return;}
    else if(P.Y < -3424){if(HandleWindow(5,6))return;}
    if(D.Inside && Position.Z>=340 && Valley::Indoors(P)){
        const FVector Hatch(-265,-2650,395);
        const FVector Direction=(Hatch-Head).GetSafeNormal();
        const bool CanUse=LoftMotion::AtHatch(P.Y,Direction|View);
        if(MouseAim?LoftMotion::AtHatch(P.Y,Direction|Pointer):CanUse){
            D.Looking=Aim::LeaveLoft;
            D.HatchClickOnly=!CanUse;
            D.Target=Hatch;
            if(Press||(H->Click&&MouseAim))BeginLadder(false);
        }
        return;
    }
    if(D.Inside && P.Y < -3424)return;
    if(AnswerVisit(H,Press))return;
    if(!CarryingPail&&!D.Gesture.Busy()&&LunchAction(H,Press||H->Click)){D.SpeechTime=0;D.Cooking.Cancel();return;}
    auto IsPailTarget=[](Aim Item){
        return Item==Aim::Pail||Item==Aim::Trough||Item==Aim::DrawWater||Item==Aim::PailRest;
    };
    bool MissedWaterTool=false;
    double Best=.65;
    auto Test=[&](Aim Item,FVector Spot,double Reach,int Row=-1)
    {
        if((XY(Spot)-P).Size()>Reach)return;
        FVector Ray=(Spot-Head).GetSafeNormal();
        double Score=Ray|View;
        if(HasPointer && (Ray|Pointer)>.905)Score=1+(Ray|Pointer);
        else if(HasPointer&&(IsPailTarget(Item)||Item==Aim::Lake)){
            // The can and the pail share this well. Neither may fall back
            // to the centre of the view when the pointer missed both.
            if(Score>.65)MissedWaterTool=true;
            return;
        }
        if(Score>Best){D.Looking=Item; D.Row=Row; Best=Score; D.Target=Spot;}
    };
    // Use a narrow cone on the small objects. In particular the lamp must
    // never steal the door, or the workbox a greeting meant for Etta.
    auto Detail=[&](Aim Item,FVector Spot,double Reach,double Cosine){
        if((XY(Spot)-P).Size()>Reach || D.Jump>0 || D.Inspect>0)return;
        const FVector Ray=(Spot-Head).GetSafeNormal();
        const double Score=Ray|(HasPointer?Pointer:View);
        if(Score<Cosine)return;
        const double Rank=HasPointer?1+Score:Score;
        if(Rank>Best){D.Looking=Item; D.Row=-1; Best=Rank; D.Target=Spot;}
    };
    int HeldID=D.Find(1);
    D.NearBell=NearScene.IsValid() || RoadTrial.IsValid();
    D.NearBellBlocked=false;
    if(RoadTrial){
        if(AimSettlement(Head,View,HasPointer?Pointer:FVector::ZeroVector,PointerAction,Press||H->Click))return;
    }else if(NearScene){
        AimNearby(Head,View,HasPointer?Pointer:FVector::ZeroVector,PointerAction);
    }else if(D.Inside)
    {
        if(HeldID>=0||D.Find(0)>=0)Test(Aim::Shelf,FVector(Map.Shelf,Map.ShelfZ+6),192);
        if(HeldID>=0)
        {
            // Score both settings before checking availability. Aiming at
            // the full one must never silently select the empty one behind it.
            for(int Slot=0;Slot<2;++Slot){
                Aim Place=D.Find(2+Slot)>=0?Aim::Occupied:(Slot?Aim::Far:Aim::Near);
                Test(Place,FVector(Map.Places[Slot],Map.TableZ+6),150);
            }
        }
        else
        {
            // Score both neighbors even when one is empty or out of reach.
            // A direct look at the post must never deposit fruit by mistake.
            auto Paired=[&](Aim Item,FVector Spot,double Reach,double Compare){
                Test((XY(Spot)-P).Size()<=Reach?Item:Aim::None,Spot,Compare);
            };
            const bool Lunch=D.Meal.Ready(), Seeds=D.Memory.Ready();
            const bool SeedSpot=Seeds||D.Memory.Kept();
            if(Lunch||SeedSpot){
                Paired(Lunch?Aim::Parcel:Aim::None,WindowParcel(),180,220);
                if(SeedSpot)Paired(Seeds?Aim::Seeds:Aim::None,WindowSeeds(),180,220);
            }
            if(D.WomanState==Stitch::Mending||D.WomanState==Stitch::Seated)
                Test(Aim::Greet,FVector(D.Woman,134),217);
            if(P.Y<-3130 && P.X<-203)Detail(Aim::Workbox,WorkboxSpot(),166,.95);
            if(P.X>46 && P.Y<-3076)Detail(Aim::Lavender,LavenderSpot(),171,.946);
            Paired(Aim::Post,{153,-3070,166},153,252);
            Paired(Aim::Pantry,PantrySpot(),163,252);
            Test(Aim::Pot,{-6,-3272,110},167);
            const bool Join=D.WomanState==Stitch::Seated&&P.X<Map.Places[0].X+36&&
                (Map.HisChair()-P).Size()<165;
            Test(Join?Aim::Join:Aim::Table,{-60,-2750,110},158);
            if(Join){
                Test(Aim::Join,FVector(Map.Places[0],Map.TableZ+6),158);
                Test(Aim::Join,FVector(Map.HisChair(),87),158);
            }
        }
    }
    else
    {
        // The porch stool stays a target after pickup, so a second click
        // never transfers to the door. Keep the yard clear of the road notice.
        Test((P-XY(CrockSpot())).Size()<=164?Aim::Crock:Aim::None,CrockSpot(),228);
        if(P.X<-477)Detail(Aim::Lantern,LanternSpot(),163,.966);
        if(P.Y>BenchSpot().Y+40 && FMath::Abs(P.X-BenchSpot().X)<125)
            Detail(Aim::Bench,BenchSpot(),183,.91);
        Test(Aim::Potter,PotterSpot(),253);
        Test(Aim::Fergus,FergusSpot(),295);
        if(!D.Herbs.Marigold)Test(Aim::Marigold,MarigoldSpot(),176);
        if(!D.Herbs.Yarrow)Test(Aim::Yarrow,YarrowSpot(),176);
        if(D.Herbs.Growing())Test(Aim::Chamomile,ChamomileSpot(),176);
        if(P.X<=HerbBenchSpot().X-32)Test(Aim::HerbBench,HerbBenchSpot(),168);
        if(D.Jam.Ripe())Test(Aim::Berries,Valley::At(Map.Berry,89),182);
        if(D.Pet==Sheep::Settled)
        {
            Test(Aim::Pat,Valley::At(D.Animal,72-22*D.Rest),212);
            if(Map.InPen(P))
            {
                // Each reach starts at the near edge of a real object. Score
                // against its centre so a click across the rack can't swap sides.
                auto SupplySpot=[&](Aim Item,Point Center,double Width,double Depth,double Height)
                {
                    Point Distance=(P-Center).GetAbs();
                    Point NearEdge(FMath::Max(0.,Distance.X-Width),FMath::Max(0.,Distance.Y-Depth));
                    if(NearEdge.Size()<=199.)Test(Item,Valley::At(Center,Height),199.+Point(Width,Depth).Size());
                };
                SupplySpot(Aim::Hay,Valley::HayRack(),60.,25.,90.);

            }
        }
        else if(D.Pet!=Sheep::Lost)Test(Aim::Pat,Valley::At(D.Animal,72),189);
        if(P.X> -1600 && P.X< -500 && P.Y> -2900 && P.Y< -1450)
        {
            for(int J=0;J<Garden::Rows;++J)for(int I=0;I<Garden::Columns;++I)
                Test(Aim::Garden,Valley::At(Valley::Plant(J,I),Day.Plot.Beds[J]==Crop::Ripe?32:19),182,J);
        }
        if(P.X>623 && P.X<1250 && P.Y< -865 && P.Y> -1540 && D.PailHome<0 && D.Pet==Sheep::Settled)
            Test(Aim::Blanket,Valley::At(BlanketShelf(),85),218);
        for(int I=0;I<2;++I){
            if(I==0 && (P.Y< -1540 || P.X<618 || P.X>1250))continue;
            if(I==1 && !Map.InPen(P))continue;
            for(int Id=0;Id<2;++Id){
                const auto Slot=D.Pails.At[Id];
                if(Slot.Yard==I&&(!CarryingPail||D.PailHome==Id))
                    Test(Aim::Pail,Valley::At(PailSpot(Slot),30),190,Id);
            }
            Test(Aim::Trough,Valley::At(TroughSpot(I),46),199,I);
        }
        // Avoid reaching through the oak or interrupting an offer of hay.
        if(D.Ewe.Holding==Supply::None){
            if(P.Y<-2600)Detail(Aim::Spinner,SpinnerSpot(),174,.927);
            if(D.Jump<=0 && D.Inspect<=0){
                const auto* visiting=PortableTrial?Portable::VisitingBell(*this):nullptr;
                const auto contact=visiting?visiting->Pose.Origin:Places::Vec{};
                const FVector spot=visiting?FVector(contact.X,contact.Y,contact.Z):BellSpot();
                const Nearby::Target bell=visiting?*visiting:
                    Nearby::Target{{{spot.X,spot.Y,spot.Z},0}};
                const auto vec=[](FVector v){return Places::Vec{v.X,v.Y,v.Z};};
                const double rank=Nearby::Rank(bell,{vec(Head),vec(View),vec(Pointer),HasPointer});
                if(rank>Best){D.Looking=Aim::Bell;D.Row=-1;Best=rank;D.Target=spot;}
            }
            if(Valley::IsBridge(P)&&P.Y<-904)Detail(Aim::Stone,StoneSpot(),173,.939);

            if(P.Y>-5280&&FMath::Abs(P.X+3460)<128)Detail(Aim::Hollow,HollowSpot(),171,.952);
        }
        if(P.X<-8000&&HeldID<0&&D.Ewe.Holding==Supply::None){
            // Each object faces the approach. Avoid reaching through the
            // well head, past the fruit counter or through the fallen trunk.
            if(P.Y>-831&&P.X>-8700)Detail(Aim::Rustle,MouseSpot(),182,.929);
            if(P.Y<291&&P.X>-10710&&P.X<-10200)Detail(Aim::Chimes,ChimeSpot(),180,.932);
            if(P.Y>-1195)Detail(Aim::Scales,ScaleSpot(),175,.938);
            if(P.X>-13764)Detail(Aim::Well,WellSpot(),177,.923);
            if(P.Y>3500&&P.Y<Glenoran::Bank(P.X)+7)Detail(Aim::Boat,BoatSpot(),191,.923);
        }
        // Rank the stand even when occupied. A blocked attempt must not
        // silently draw well water or operate a garden tool behind the pail.
        const int Resting=D.Pails.Occupant(D.PailHome);
        if(CarryingPail||Resting>=0)
            Test(Aim::PailRest,Portable::RestPoint(*this)+FVector(0,0,Resting>=0?28.:2.),185,Resting);
        if(D.PailHome>=0)Test(Aim::DrawWater,Valley::At(CropWell(),99),CropWellReach);
        else if(D.Plot.Level()<1. && D.Jump<=0)Test(Aim::Lake,Valley::At(CropWell(),99),CropWellReach);
        double Shore=Valley::Lake(P);
        if(!CarryingPail&&Shore<162&&D.Plot.Level()<1.&&D.Jump<=0&&LakeInReach())
        {
            Point Toward=(Point(3020,7690)-P).GetSafeNormal();
            if((Tilt<12 && ((XY(View)|Toward)>.24||Shore<0||Tilt< -54))||
               (HasPointer&&(XY(Pointer)|Toward)>.24&&Pointer.Z<.15)){
                D.Looking=Aim::Lake; D.Target=FVector(P+Toward*FMath::Max(65.,Shore),70);
            }
        }
    }
    // The lever is a generous target on both faces of the moving door.
    const FRotator Swing(0,-98*Ease(0,1,D.DoorAngle),0);
    const FVector Pivot(-411,-3053,0);
    Test(Aim::Door,Pivot+Swing.RotateVector({0,71,143}),179);
    Test(Aim::Door,Pivot+Swing.RotateVector({0,123,133}),176);
    if(FMath::Abs(P.Y+2984)<85 && (D.Inside?View.X<-.82:View.X>.82))
        Test(Aim::Door,{-427,-2984,139},D.Inside?244:179);

    if(D.Inside && P.X < -240 && P.Y > -2840 && !D.Gesture.Busy())
        Test(Aim::ClimbLoft,{-352,-2592,184},224);
    if(D.Looking==Aim::None && HandleWindow(1,5))return;
    if(MissedWaterTool&&D.Looking==Aim::None)H->Click=false;
    // Keep the door usable, but don't let other tools displace a carried bucket.
    if(CarryingPail && D.Looking!=Aim::Door && !IsPailTarget(D.Looking)){
        D.SheepInput.Cancel();
        D.Looking=Aim::None;
        if((Press||H->Click)&&D.SpeechTime<=0&&D.HintTime<=0)
            Tell(TEXT("I can leave the bucket by the well."));
        return;
    }
    const bool Ask=D.Looking==Aim::Pat&&D.CanAskSheep();
    const bool WasAsking=D.SheepInput.Active();
    const bool ByMouse=WasAsking?D.SheepInput.UsingPointer():PointerPress;
    if(PointerPress&&(Ask||WasAsking))H->SheepPointer=true;
    const bool OnSheep=Ask&&(!ByMouse||(HasPointer&&((D.Target-Head).GetSafeNormal()|Pointer)>.905));
    const SheepAction Request=D.SheepInput.Update(Dt,OnSheep,Press,Held,PointerPress,MouseDown,Click,H->Drag);
    if(Request==SheepAction::Toggle){
        InterruptStroke();
        AskSheep();
        Tell(D.Pet==Sheep::Staying?TEXT("She'll graze here a while."):TEXT("She'll follow you through the open gate by the barn pen."));
    }
    bool Activate=(Ask||WasAsking)?Request==SheepAction::Stroke:Press||(H->Click&&D.Looking!=Aim::Lake);
    if(D.Looking==Aim::Lake&&MouseDown&&H->Tap(EKeys::LeftMouseButton))Activate=true;
    // A hidden reply must never use up the only greeting for this visit.
    if(D.Looking==Aim::Fergus&&(!Prefs.HUD||D.Mill.Spoken()))Activate=false;
    if((D.Looking==Aim::Marigold||D.Looking==Aim::Yarrow||D.Looking==Aim::Chamomile||D.Looking==Aim::HerbBench)&&(D.Touch>0||D.Jump>0))Activate=false;
    const bool Reaching=D.Touch>0&&(D.Looking==Aim::Garden||D.Looking==Aim::Pat||D.Looking==Aim::Hay||D.Looking==Aim::Blanket||D.Looking==Aim::Parcel||D.Looking==Aim::Seeds||D.Looking==Aim::Pantry||D.Looking==Aim::Crock||D.Looking==Aim::Potter);
    // Reject a blocked sit or a repeat brush before clearing speech and hints.
    const auto Offer=D.Offer();
    if(Offer.Managed){
        if(!Offer.Available)Activate=false;
    }else{
        if(IsCottageObject(D.Looking)&&(D.Touch>0||!D.Home.Available()))Activate=false;
        if(IsFarmObject(D.Looking)&&(D.Touch>0||!D.Yard.CanUse(D.Looking)))Activate=false;
    }
    if(IsRoadObject(D.Looking)&&(D.Touch>0||!D.Road.CanUse(D.Looking)))Activate=false;
    if(Activate&&!D.Gesture.Busy()&&D.Doing==Aim::None&&D.Pour<=0&&!Reaching)
    {
        if(D.Cooking.Active()&&D.Looking==Aim::Pot)return;
        D.Cooking.Cancel();
        D.HintTime=D.SpeechTime=0; D.Hint.Reset();
        if(D.Preview!=Pocket::None){D.Inspect=0;D.Preview=Pocket::None;}
        auto Touch=[&](){D.TouchPoint=D.Target; D.Touch=.85;};
        switch(D.Looking)
        {
        case Aim::ClimbLoft:
            if(HeldID>=0||D.Meal.InHands())Tell(TEXT("I need both hands for the ladder."));
            else if(D.Jump<=0&&D.Touch<=0)BeginLadder(true);
            break;
        case Aim::Marigold:
        case Aim::Yarrow:{
            const bool Golden=D.Looking==Aim::Marigold;
            bool& Picked=Golden?D.Herbs.Marigold:D.Herbs.Yarrow;
            if(!Picked){
                Picked=true;
                Touch();
                D.Selected=Golden?Pocket::Marigold:Pocket::Yarrow;
                ShowChamomile();
                CottageSound(Aim::Lavender);
                D.Hint=FString(Golden?TEXT("Marigold in my satchel    ·    "):TEXT("Yarrow in my satchel    ·    "))+Binding(TEXT("Inspect"));
                D.HintTime=2.6;
            }
            break;
        }
        case Aim::Chamomile:
            if(D.Herbs.Gather()){
                Touch();
                D.Selected=Pocket::Chamomile;
                ShowChamomile();
                CottageSound(Aim::Lavender);
                D.Hint=TEXT("Chamomile in my satchel    ·    ")+Binding(TEXT("Inspect"));
                D.HintTime=2.6;
            }
            break;
        case Aim::HerbBench:
            if(D.Herbs.PlaceAtBench()){
                Touch();
                CottageSound(Aim::Lavender);
                Tell(TEXT("Out of the sun, with room for the air to move."));
            }else if(D.Herbs.Placed())Tell(TEXT("A little of the scent still clings to my hands."));
            else Tell(TEXT("White petals on the cutting board. She took the woodland path."));
            break;
        case Aim::Rustle:case Aim::Chimes:case Aim::Scales:case Aim::Well:case Aim::Boat:
            if(D.Road.Use(D.Looking)){
                Touch();
                if(D.Looking==Aim::Well)D.Road.FromPositiveY=Position.Y>WellSpot().Y;
                if(D.Looking==Aim::Scales)D.TouchPoint+=FVector(37,15,0);
                if(D.Looking==Aim::Boat)D.TouchPoint+=FVector(0,-14,-19);
                CottageSound(D.Looking);
            }
            break;
        case Aim::Bell:
            if(RoadTrial){if(PullSettlement())Touch();break;}
            if(NearScene){if(PullNearby())Touch();break;}
            [[fallthrough]];
        case Aim::Spinner:case Aim::Stone:case Aim::Badge:case Aim::Hollow:
            if(D.Yard.Use(D.Looking)){
                if(PortableTrial&&D.Looking==Aim::Bell)Portable::Rang(*this);
                Touch(); CottageSound(D.Looking);
            }
            break;
        case Aim::Lantern:
            if(D.Home.Slide()){Touch(); CottageSound(D.Looking);}
            break;
        case Aim::Workbox:
            if(D.Home.OpenTin()){Touch(); CottageSound(D.Looking);}
            break;
        case Aim::Lavender:
            if(D.Home.Brush()){Touch(); CottageSound(D.Looking);}
            break;
        case Aim::Bench:
            if(D.Home.Sit()){
                D.SeatYaw=FMath::FindDeltaAngleDegrees(double(Heading),112.);
                D.SeatPitch=-6.-Tilt;
                CottageSound(D.Looking);
            }
            break;
        case Aim::Door:
            if(D.DoorOpen && P.X> -463 && P.X< -246 && FMath::Abs(P.Y+2984)<102)
            {Tell(TEXT("Step clear of the door to close it.")); break;}
            if(D.DoorAngle>0&&D.DoorAngle<1)break;
            D.Inspect=D.Touch=0;
            D.HandTarget=D.Target; D.HandView=View;
            D.Gesture.Start(Handling::Latch,0);
            break;
        case Aim::Crock:
        case Aim::Potter:
            Talk(D.Looking);
            // A click must begin after the reply buttons are visible.
            if(D.Choice!=Aim::None&&!H->Drag)H->ClearPointer();
            break;
        case Aim::Fergus:
            TalkToFergus();
            break;
        case Aim::Greet:
            GreetEtta();
            break;
        case Aim::Hay:
        case Aim::Blanket:
        {
            const Supply Item=D.Looking==Aim::Hay?Supply::Hay:Supply::Blanket;
            if(!D.Ewe.Available(Item))
            {
                Tell(Item==Supply::Hay?TEXT("She's had her hay."):TEXT("The blanket is keeping her warm."));
                break;
            }
            // Swapping supplies, leaving the yard and tucking the ewe make no shelf contact.
            D.WoolReturnedAt=Item==Supply::Blanket&&D.Ewe.Holding==Item?D.Time+SoftCarry::Landing:-1.;
            // Retain the placed fringe orientation through the next lift.
            if(D.WoolReturnedAt>=0.)D.WoolReturnFlip=(P.Y-BlanketShelf().Y)*D.WoolSide<0.;
            D.Ewe.Take(Item);
            if(D.Ewe.Holding==Supply::Blanket){
                D.WoolTakenAt=D.Time;
                // Keep the same end in each hand, even when looking around.
                D.WoolSide=(Eye->GetRightVector().X<0.?-1.:1.)*(D.WoolReturnFlip?-1.:1.);
            }
            Touch();
            if(D.Ewe.Holding!=Supply::None)Tell(Item==Supply::Hay?TEXT("A handful of sweet hay for her."):TEXT("Just the thing to tuck around her."));
            break;
        }
        case Aim::Pat:
            Touch();
            switch(D.Ewe.Offer())
            {
            case Supply::Hay: D.Chew=5;Tell(TEXT("She picks out the clover first."));break;
            case Supply::Blanket: D.Tuck=.45;Tell(TEXT("There. Tucked in against the wind."));break;
            default:
                D.Petting=2.8;
                D.Touch=D.StrokeLeft=SheepStroke::Duration;
                D.Withdrawing=false;
                SheepLean=FVector::ZeroVector;
                SheepPitch=D.WoolOffset=0.;
                StrokeStartTilt=Tilt;
                ++D.Pats;
                break;
            }
            break;
        case Aim::Garden:
            TendRow();
            break;
        case Aim::Pantry:
            if(D.Jam.TakeJar()){
                Touch();
                D.ParcelLift=0;
                D.Inspect=0;
                Tell(TEXT("A little pot of jam for my next lunch."));
            }else if(D.Jam.Waiting()){
                Tell(TEXT("She'll have these ready by morning."));
            }else if(D.Jam.Packed()){
                Tell(TEXT("I've still got the last pot in my pack."));
            }else if(D.Jam.LeaveFruit()){
                Touch();
                D.ParcelLift=D.Inspect=0;
                if(D.WomanState==Stitch::Mending||D.WomanState==Stitch::Seated)D.Greeting=3.8;
                Tell(TEXT("She'll make jam with these by morning."));
            }else Tell(TEXT("She saves this dish for the berries by the wood."));
            D.HintTime=3.2;
            break;
        case Aim::Seeds:
            if(D.Memory.Take()){
                Touch();
                D.Inspect=D.ParcelLift=0;
                if(D.WomanState==Stitch::Mending||D.WomanState==Stitch::Seated)D.Greeting=3.8;
                Tell(TEXT("She saved me seeds for another row."));
                D.HintTime=3.2;
            }
            break;
        case Aim::Parcel:
            if(D.Meal.Take()){
                Touch();
                D.ParcelLift=3.55;
                D.Inspect=0;
                if(D.WomanState==Stitch::Mending)D.Greeting=3.8;
                Tell(TEXT("She packed my lunch. Bread and hard cheese."));
            }
            break;
        case Aim::Join:
            if(D.Moving||D.Crouched||D.Jump>0){
                Tell(TEXT("I'll stop by my chair."));
            }else if(D.Dinner.Join(D.WomanState==Stitch::Seated)){
                if(!H->Drag)H->ClearPointer();
                D.SeatYaw=FMath::FindDeltaAngleDegrees(Heading,0.);
                D.SeatPitch=-14.-Tilt;
                D.Inspect=D.ParcelLift=D.Touch=D.Reach=D.Greeting=0;
            }
            break;
        case Aim::Post: Tell(TEXT("She had to stand on the stool for the last few marks."));break;
        case Aim::Pot:
            if(D.Plot.Bunches)OfferHarvest();
            else Tell(D.Plot.Shared?TEXT("The vegetables are simmering in the broth."):
                        TEXT("Onions browning in butter. I know that smell."));
            break;
        case Aim::Pail:
        case Aim::PailRest:
            if(CarryingPail){
                if(D.Looking==Aim::PailRest&&!D.Pails.RestAtWell(D.PailHome))break;
                if(!D.Bucket.QueueWhileLifting(D.Time))LowerPail();
            }else{
                D.Inspect=D.Touch=0;
                ChooseBailEnd();
                D.Bucket.Pickup(D.Time);
                D.PailHome=D.Row;
                if(!D.PailFull())Tell(TEXT("I can fill this at the garden well."));
            }
            break;
        case Aim::DrawWater:
            if(D.Pails.Fill(D.PailHome))D.Bucket.Draw(D.Time);
            break;
        case Aim::Trough:
            if(D.TroughFull[D.Row])Tell(TEXT("Enough water for today."));
            else if(!D.Pails.Empty(D.PailHome))Tell(TEXT("I can top this up with a bucket from the well."));
            else{
                ChooseBailEnd();
                const Point From=P-TroughSpot(D.Row);
                D.Pails.Place(D.PailHome,D.Row,From.X,From.Y);
                D.Bucket.Pour(D.Time,D.Row,D.PailHome);
                D.Looking=Aim::None;
                D.Hint.Reset(); D.HintTime=0.;
                D.PailHome=-1;
            }
            break;
        case Aim::Occupied: Tell(TEXT("There's already a bowl here."));break;
        case Aim::Table: Tell(D.WomanState==Stitch::Seated?TEXT("My chair is across from hers."):D.Invites?TEXT("Two places, just like always."):TEXT("The blue bowls are on the shelf by the window."));break;
        case Aim::None:
            Tell(D.Inside?TEXT("Move closer and face what you want to use."):TEXT("Drag to look around. Step closer, then click to interact."));
            break;
        case Aim::Berries:
            if(!D.Jam.CanPick()){
                Tell(TEXT("My basket's full. I'll take these home."));
                break;
            }
            [[fallthrough]];
        case Aim::Lake:
            D.Doing=D.Looking;
            D.MouseFill=D.Doing==Aim::Lake&&MouseDown&&!Press;
            D.Contact=0;
            D.TargetTime=D.Doing==Aim::Berries?Prefs.Pick:Prefs.Fill;
            break;
        case Aim::Shelf:
        case Aim::Near:
        case Aim::Far:
        {
            D.ParcelLift=0;
            int ID=HeldID>=0?HeldID:D.Find(0);
            if(ID>=0)
            {
                D.HandTarget=D.Target; D.HandView=View;
                D.Inspect=D.Touch=0;
                if(D.Looking==Aim::Shelf){
                    if(HeldID>=0)D.Gesture.Start(Handling::Return,ID,0);
                    else D.Gesture.Start(Handling::Take,ID,1);
                }else D.Gesture.Start(Handling::Set,ID,D.Looking==Aim::Near?2:3);
            }
            break;
        }
        }
    }
    if(D.Doing!=Aim::None)
    {
        if(D.Looking!=D.Doing||(D.Doing==Aim::Lake&&!(D.MouseFill?MouseDown:Held)))
        {
            D.Doing=Aim::None; D.Lift=.52; D.Contact=0;
        }
        else
        {
            D.Contact+=Dt;
            if(D.Contact>=D.TargetTime)
            {
                if(D.Doing==Aim::Berries){
                    if(D.Jam.Pick()){++D.Harvests;D.Inspect=3.2;}
                }
                else if(D.Plot.Fill()){++D.Fills;D.Inspect=1.8;}
                D.Doing=Aim::None;D.Contact=0;D.Looking=Aim::None;
            }
        }
    }
    const double Level=D.Plot.Level();
    const double LowerTime=FMath::Min(.54,.48*D.TargetTime);
    D.CanDip=FMath::Clamp(D.CanDip+(D.Doing==Aim::Lake && (P-CropWell()).Size()>CropWellReach?Dt/LowerTime:-Dt/.52),0.,1.);
    if(D.Doing==Aim::Lake)D.CanWater=FMath::Lerp(Level,1.,Ease(LowerTime,D.TargetTime,D.Contact));
    else D.CanWater=FMath::Max(Level,D.CanWater-2.5*Dt);
    D.Reach=FMath::FInterpTo(D.Reach,D.Doing==Aim::Berries?1.:0.,Dt,10.);
    D.Lift=FMath::Max(0.,D.Lift-Dt);
}
void AWalker::Company(float Dt)
{
    const Sheep Before=Day.Pet;
    AdvanceSheep(Dt);
    if(Before==Sheep::Grazing&&Day.Pet==Sheep::Following){
        Day.Hint=TEXT("Face her to ask her to stay, or lead her to the barn pen.");
        Day.HintTime=5.;
    }
    AdvanceEtta(Dt);
}
