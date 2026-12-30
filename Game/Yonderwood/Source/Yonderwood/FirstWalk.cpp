#include "Stock.h"
#include "LoftWindow.h"
#include "FarmWell.h"
#include "Evening.h"
#include "VisitDialogue.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"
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
    PrepareBaker();
    PrepareKingfisher();
    BankLife();
    MarketBreeze();
    Wayfinding();
    PreparePotter();
    Watermill();
    PrepareMillWheel();
    PrepareFergus();
    PrepareErrand();
    ChamomileClearing();
    HerbWorkshop();
    PrepareHerbBunch();
    SetupAudio();
    ResetEvening();
}
void AWalker::ResetEvening()
{
    Day=Life{};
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
    BakerVisit=PoolVisit=PassingVisit{};
    BakerLook=BakerWork=0;
    FlockAge=BirdFlight=-1;
    StreetLife(0);
    Day.Animal=Map.Stray; Day.Woman=Map.Mending;
    Day.Hour=StartHour; Day.SongIn=FMath::Min(22.,Prefs.Interval*60.);
    Heading=180; Tilt=-9; Walked=0; LastLight=-100; Menu=-1; Sketch=false; BindingKey=false;
    Eye->SetRelativeLocation(FVector(0,0,Day.Stance));
    UpdateDoor(0);
    Weather();
}
void AWalker::StreetLife(float Dt)
{
    // Only a passer-by in front of the stall catches the baker's eye.
    const double Counter=FVector::Dist2D(Position,BakerSpot());
    const double Age=BakerVisit.Advance(Dt,Position.X<BakerSpot().X?Counter:10000.,320.,525.,3.);
    BakerLook=Age<0?0.:Ease(0.,.54,Age)*(1.-Ease(1.7,2.96,Age));
    BakerWork+=Dt*(1.-BakerLook);
    const double PoolDistance=FVector::Dist2D(Position,PerchSpot());
    BirdFlight=PoolVisit.Advance(Dt,PoolDistance,230.,320.,12.);

    // Components are prepared once. Visibility from a distance is preserved
    // while avoiding per-frame skeletal work back on the farm.
    if(Counter<3400.||Dt==0)ShowBaker();
    if(PoolDistance<3400.||Dt==0){
        ShowKingfisher();
        ShowBankLife();
    }
    if(Counter<4000.||Dt==0){
        ShowMarketBreeze();
        ShowChimneys();
    }
    ShowForestLife(Dt);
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
    if(Action(H,TEXT("Inspect"),true)&&Prefs.HUD&&Day.Choice==Aim::None&&
        !Day.Meal.InHands()&&!Day.Dinner.Seated&&Day.Dinner.Blend<=0&&!Day.Home.Resting()&&
        Day.Doing==Aim::None&&!Day.Gesture.Busy()&&Day.Pour<=0&&Day.Jump<=0){
        Day.Inspect=Day.ParcelLift=Day.CookTime=0;
        Day.Preview=Pocket::None;
        Day.PackOpen=true;
        const auto List=Day.Contents();
        if(List.Find(Day.Selected)<0)Day.Selected=List.Count?List.Items[0]:Pocket::None;
        return;
    }
    Day.Time+=Dt;
    Parts.FindChecked(TEXT("HeldPail"))->SetVisibility(Day.PailHome>=0);
    Parts.FindChecked(TEXT("PailWater"))->SetVisibility(Day.PailFull);
    for(int I=0;I<2;++I){
        Parts.FindChecked(StockPart(TEXT("YardPail"),I))->SetVisibility(Day.PailHome!=I);
        Parts.FindChecked(StockPart(TEXT("TroughWater"),I))->SetRelativeLocation(Valley::At(TroughSpot(I),Day.TroughFull[I]?44:24));
    }
    // The hinges remember their position while moving between rooms.
    if(FVector::DistSquared(Position,LoftWindow::Windows[0].Center)<2500.*2500.){
        for(int W=0;W<UE_ARRAY_COUNT(LoftWindow::Windows);++W){
            const auto& Win=LoftWindow::Windows[W];
            auto* LeftPanel=Parts.FindChecked(LoftWindow::Leaf(W,-1)).Get();
            double HingeAngle=FMath::Abs(FRotator::NormalizeAxis(LeftPanel->GetRelativeRotation().Yaw-Win.Yaw));
            double Goal=LeftPanel->ComponentHasTag(LoftWindow::Closed)?0.:90.;
            if(HingeAngle!=Goal){
                HingeAngle=FMath::FInterpConstantTo(HingeAngle,Goal,double(Dt),125.);
                for(int S:{-1,1})Parts.FindChecked(LoftWindow::Leaf(W,S))->SetRelativeRotation(FRotator(0,Win.Yaw+S*HingeAngle,0));
            }
            if(W==0 && Position.Z>330){
                auto Fabric=LoftWindow::LinenPanels(Day.Time,HingeAngle/90.);
                auto* Drapes=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("LoftLinen")).Get());
                Drapes->UpdateMeshSection_LinearColor(0,Fabric.Points,Fabric.Normals,TArray<FVector2D>(),Fabric.Colors,TArray<FProcMeshTangent>(),false);
            }
        }
    }
    Day.AdvanceTo(Day.Hour+Dt*Day.ClockRate(Prefs.Rate)/3600.);
    Heading+=H->Delta.X*Prefs.Sensitivity;
    Tilt=FMath::Clamp(Tilt+H->Delta.Y*Prefs.Sensitivity*(Prefs.Invert?-1:1),-82.,82.);
    UpdateDoor(Dt);
    MovePlayer(Dt,H);
    StreetLife(Dt);
    Day.Inspect=FMath::Max(0.,Day.Inspect-Dt);
    if(!Day.Inspect)Day.Preview=Pocket::None;
    Interact(H,Dt,Action(H,TEXT("Use"),true),Action(H,TEXT("Use")));
    // Keep the return independent of the spoon. A step or a glance away
    // cancels cooking immediately, but the player still eases back down.
    const bool LeanIn=Day.CookTime>.46;
    Day.HearthLean=FMath::FInterpConstantTo(Day.HearthLean,LeanIn?1.:0.,double(Dt),1./(LeanIn?.86:.70));
    SeatPlayer(H,Dt);
    RestOutside(H,Dt);
    Day.Yard.Advance(Dt);
    Day.Road.Advance(Dt);
    // Write a final settled pose, then leave idle components untouched.
    if(Day.Road.MouseAge<3.5)ShowMouseLog();
    if(Day.Road.ChimeAge<3.9)ShowChimes();
    if(Day.Road.ScaleAge<3.4)ShowScales();
    if(Day.Road.WellAge<4.5)ShowWell();
    if(Day.Road.BoatAge<5.8)ShowBoat();
    double LastStride=Day.SheepStride;
    Company(Dt);
    Day.Gait=FMath::FInterpTo(Day.Gait,Day.SheepStride>LastStride?1.:0.,Dt,10.);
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

void AWalker::MovePlayer(float Dt,AHands* H)
{
    if(Action(H,TEXT("Run"),true))Day.Jog=!Day.Jog;
    Day.Crouched=Action(H,TEXT("Crouch"));
    Day.Stance=FMath::FInterpTo(Day.Stance,Day.Crouched?106.:Life::StandingEyeHeight,Dt,12.);
    // The loft overlaps the kitchen in XY. Keep its floor and furniture separate.
    const bool Upstairs=Day.Inside && Position.Z>=340 && Valley::Indoors(XY(Position));
    if(!Upstairs&&Action(H,TEXT("Jump"),true)&&Day.Jump<=0&&!Day.Crouched)Day.VZ=306;
    Day.VZ-=930*Dt; Day.Jump=FMath::Max(0.,Day.Jump+Day.VZ*Dt);
    if(Day.Jump<=0)Day.VZ=0;
    Point P=XY(Position);
    const bool Wade=Map.Depth(P)>3;
    auto Axis=[&](const TCHAR* Pos,const TCHAR* Neg){return int(Action(H,Pos))-int(Action(H,Neg));};
    FVector Dir(Axis(TEXT("Forward"),TEXT("Back")),Axis(TEXT("Right"),TEXT("Left")),0);
    Dir=FRotator(0,Heading,0).RotateVector(Dir.GetSafeNormal());
    bool Fast=Action(H,TEXT("Sprint"))&&!Wade&&!Day.Crouched;
    bool Sprint=Fast&&(!Prefs.Stamina||!Day.Exhausted);
    float Speed=Day.Crouched?88:(Wade?104:(Sprint?Prefs.Sprint:((Day.Jog||Fast)?Prefs.Run:Prefs.Walk)));
    Point Delta=XY(Dir)*Dt*Speed;
    int Steps=FMath::Max(1,FMath::CeilToInt(Delta.Size()/7.));
    Point Old=P;
    // Push through the doorway just by walking. Wait for the leaf to clear.
    if(!Day.DoorOpen&&Day.Gesture.Kind!=Handling::Latch&&FMath::Abs(P.Y+2984)<61&&
       ((P.X<=-430&&P.X>-502&&Dir.X>.4)||(P.X>-430&&P.X<-252&&Dir.X<-.4)))
        Day.DoorOpen=true;
    auto CanMove=[&](Point To){
        if(Upstairs){
            if(To.Y < -3300 || To.Y > -2600 || To.X < -208 || To.X > 36)return false;
            if(To.X < -159 && To.Y < -2950)return false;
            if(To.X > -25 && To.Y > -2935)return false;
            return true;
        }
        if(FMath::Abs(To.X+410)<193&&FMath::Abs(To.Y+2984)<140){
            if(Day.DoorAngle<.80&&To.X>-465&&To.X<-375&&FMath::Abs(To.Y+2984)<81)return false;
            double Gap=DoorGap(To,Day.DoorAngle);
            if(Gap<31 && Gap<DoorGap(P,Day.DoorAngle))return false;
        }
        return Map.CanStand(To) && FMath::Abs(Valley::Height(To)-Valley::Height(P))<26
          && ((To-Day.Woman).Size()>42||(To-Day.Woman).Size()>(P-Day.Woman).Size());
    };
    for(int I=0;I<Steps;++I)
    {
        Point To=P+Delta/Steps;
        if(CanMove(To))P=To;
        else if(CanMove({To.X,P.Y}))P.X=To.X;
        else if(CanMove({P.X,To.Y}))P.Y=To.Y;
    }
    double Dist=(P-Old).Size();
    Day.Moving=Dist>.01;
    Day.Sprinting=Sprint&&Day.Moving;
    Walked+=Dist; Day.Travel+=Dist;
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
    Position=Upstairs?FVector(P,344):Valley::At(P,Day.Jump);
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
    double Bob=Day.Moving?FMath::Sin(Day.Travel*.065)*1.28:0;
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
    bool PointerAction=H->Click||MouseDown;
    bool HasPointer=PointerAction && H->DownAt.X>=0 &&
        H->DeprojectScreenPositionToWorld(H->DownAt.X,H->DownAt.Y,Origin,Pointer);
    D.HintTime=FMath::Max(0.,D.HintTime-Dt);
    if(!D.HintTime)D.Hint.Reset();
    D.Greeting=FMath::Max(0.,D.Greeting-Dt);
    D.Petting=FMath::Max(0.,D.Petting-Dt);
    D.Touch=FMath::Max(0.,D.Touch-Dt);
    AdvanceHands(Dt,Head,View);
    if(D.CookTime>0){
        const FVector Toward=(FVector(-6,-3272,120)-Head).GetSafeNormal();
        if(!D.Inside||D.Moving||D.Jump>0||(View|Toward)<.65)D.CookTime=0;
        else{
            const double Age=2.4-D.CookTime;
            D.BrothTurn+=2.8*Dt*Ease(1.,1.45,Age)*(1.-Ease(1.65,2.4,Age));
            D.CookTime=FMath::Max(0.,D.CookTime-Dt);
        }
    }
    auto Tell=[&](const TCHAR* Words){D.Hint=Words; D.HintTime=2.1;};
    AdvanceGardenPour(Dt);
    if(!Map.InPen(P)&&D.Ewe.Holding!=Supply::None &&
       !(D.Ewe.Holding==Supply::Blanket && P.X> -1530 && P.X<1340 && P.Y> -1650 && P.Y<810))
    {
        D.Ewe.Leave();
        Tell(TEXT("I put it back."));
    }
    D.SpeechTime=FMath::Max(0.,D.SpeechTime-Dt);
    const double FromWheel=(P-XY(PotterSpot())).Size();
    if(FromWheel<295)D.Trip.Visit();
    if(FromWheel>445)D.Trip.Leave();
    const bool AtMill=D.Mill.Near();
    D.Mill.Update(Dt,(P-XY(FergusSpot())).Size(),D.Inside);
    if(AtMill&&!D.Mill.Near()&&D.Speaker==TEXT("Fergus"))D.SpeechTime=0;
    D.Row=-1;
    D.Looking=Aim::None;
    D.ParcelLift=FMath::Max(0.,D.ParcelLift-Dt);
    const bool WasEating=D.Meal.Eating();
    D.Meal.Advance(Dt);
    if(WasEating&&!D.Meal.Eating())D.Jam.FinishMeal();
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
    auto HandleWindow=[&](int Start,int End){
        if(!D.Inside||D.Gesture.Busy()||D.Doing!=Aim::None)return false;
        for(int W=Start;W<End;++W){
            const auto& Win=LoftWindow::Windows[W];
            const FVector Ray=Win.Center-Head;
            if(Ray.Size()>195 || (Ray.GetSafeNormal()|(HasPointer?Pointer:View))<.94)continue;
            if((Ray|FRotator(0,Win.Yaw,0).RotateVector(FVector(0,1,0)))>=0)continue;
            auto* Panel=Parts.FindChecked(LoftWindow::Leaf(W,-1)).Get();
            bool Shut=Panel->ComponentHasTag(LoftWindow::Closed);
            if(Press||H->Click){
                if(Shut)Panel->ComponentTags.Remove(LoftWindow::Closed);
                else Panel->ComponentTags.AddUnique(LoftWindow::Closed);
                Shut=!Shut;
            }
            D.Hint=Shut?TEXT("E / Click   Open shutters"):TEXT("E / Click   Close shutters");
            D.HintTime=.12;
            return true;
        }
        return false;
    };
    if(Position.Z>=340){if(HandleWindow(0,1))return;}
    else if(P.Y < -3424){if(HandleWindow(5,6))return;}
    if(D.Inside && Position.Z>=340 && Valley::Indoors(P)){
        if(P.Y>-2860){
            D.Looking=Aim::LeaveLoft;
            D.Target=FVector(-265,-2650,395);
            if(Press||H->Click){
                Position=Valley::At({-338,-2765});
                Heading=-90; Tilt=-8; D.Looking=Aim::None;
            }
        }
        return;
    }
    if(D.Inside && P.Y < -3424)return;
    if(AnswerVisit(H,Press))return;
    if(!D.Gesture.Busy()&&LunchAction(H,Press||H->Click)){D.SpeechTime=D.CookTime=0;return;}
    double Best=.65;
    auto Test=[&](Aim Item,FVector Spot,double Reach,int Row=-1)
    {
        if((XY(Spot)-P).Size()>Reach)return;
        FVector Ray=(Spot-Head).GetSafeNormal();
        double Score=Ray|View;
        if(HasPointer && (Ray|Pointer)>.905)Score=1+(Ray|Pointer);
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
    if(D.Inside)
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
            if(D.PailHome<0 || (D.PailHome==I && !D.PailFull))Test(Aim::Pail,Valley::At(PailSpot(I),30),190,I);
            Test(Aim::Trough,Valley::At(TroughSpot(I),46),199,I);
        }
        // Avoid reaching through the oak or interrupting an offer of hay.
        if(D.Ewe.Holding==Supply::None){
            if(P.Y<-2600)Detail(Aim::Spinner,SpinnerSpot(),174,.927);
            if(P.X<560&&P.Y>-1130&&P.Y<-837)Detail(Aim::Bell,BellSpot(),178,.936);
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
        if(D.PailHome>=0)Test(Aim::DrawWater,Valley::At(CropWell(),99),CropWellReach);
        else if(D.Plot.Level()<1. && D.Jump<=0)Test(Aim::Lake,Valley::At(CropWell(),99),CropWellReach);
        double Shore=Valley::Lake(P);
        if(Shore<162&&D.Plot.Level()<1.&&D.Jump<=0&&LakeInReach())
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
    bool Activate=Press||(H->Click&&D.Looking!=Aim::Lake);
    if(D.Looking==Aim::Lake&&MouseDown&&H->Tap(EKeys::LeftMouseButton))Activate=true;
    // A hidden reply must never use up the only greeting for this visit.
    if(D.Looking==Aim::Fergus&&(!Prefs.HUD||D.Mill.Spoken()))Activate=false;
    if((D.Looking==Aim::Marigold||D.Looking==Aim::Yarrow||D.Looking==Aim::Chamomile||D.Looking==Aim::HerbBench)&&(D.Touch>0||D.Jump>0))Activate=false;
    const bool Reaching=D.Touch>0&&(D.Looking==Aim::Garden||D.Looking==Aim::Pat||D.Looking==Aim::Hay||D.Looking==Aim::Blanket||D.Looking==Aim::Parcel||D.Looking==Aim::Seeds||D.Looking==Aim::Pantry||D.Looking==Aim::Crock||D.Looking==Aim::Potter);
    if(IsCottageObject(D.Looking) && (D.Touch>0||!D.Home.Available()))Activate=false;
    if(IsFarmObject(D.Looking)&&(D.Touch>0||!D.Yard.CanUse(D.Looking)))Activate=false;
    if(IsRoadObject(D.Looking)&&(D.Touch>0||!D.Road.CanUse(D.Looking)))Activate=false;
    if(Activate&&!D.Gesture.Busy()&&D.Doing==Aim::None&&D.Pour<=0&&!Reaching)
    {
        if(D.CookTime>0&&D.Looking==Aim::Pot)return;
        D.CookTime=0;
        D.HintTime=D.SpeechTime=0; D.Hint.Reset();
        if(D.Preview!=Pocket::None){D.Inspect=0;D.Preview=Pocket::None;}
        auto Touch=[&](){D.TouchPoint=D.Target; D.Touch=.85;};
        switch(D.Looking)
        {
        case Aim::ClimbLoft:
            if(D.Jump<=0){
                Position=FVector(-126,-2720,344); Heading=-90; Tilt=-12;
                D.Looking=Aim::None;
            }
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
                if(D.Looking==Aim::Scales)D.TouchPoint+=FVector(37,15,0);
                if(D.Looking==Aim::Boat)D.TouchPoint+=FVector(0,-14,-19);
                CottageSound(D.Looking);
            }
            break;
        case Aim::Spinner:case Aim::Bell:case Aim::Stone:case Aim::Badge:case Aim::Hollow:
            if(D.Yard.Use(D.Looking)){Touch(); CottageSound(D.Looking);}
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
            if(!D.Crouched&&!D.Moving&&D.Home.Sit()){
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
        {
            if(D.Mill.Busy()){
                if(D.Mill.Tie()<1.){
                    Tell(TEXT("Best let him finish that knot."));
                    D.HintTime=FMath::Min(1.2,(1.-D.Mill.Tie())*2.);
                }
                break;
            }
            const bool Returning=D.Mill.Familiar();
            if(D.Mill.Talk())VisitLine(TEXT("Fergus"),Returning?
                TEXT("Back again? You'll know that wheel by ear soon.") :
                TEXT("There. That'll hold. Good to see you down this way."));
            break;
        }
        case Aim::Greet:
            D.Greeting=3.8; ++D.Greetings;
            if(Prefs.HUD&&D.Herbs.Notice())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaChamomile()));
            else if(D.Memory.Ready())Tell(TEXT("She glances at the little bag by the window."));
            else if(D.Jam.Ready())Tell(TEXT("She saved me a pot of jam in the pantry."));
            else if(D.Trip.Home())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaThanks()));
            else if(D.Trip.Available())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaRequest()));
            break;
        case Aim::Hay:
        case Aim::Blanket:
        {
            if(D.PailHome>=0){Tell(TEXT("I need a free hand."));break;}
            const Supply Item=D.Looking==Aim::Hay?Supply::Hay:Supply::Blanket;
            if(!D.Ewe.Available(Item))
            {
                Tell(Item==Supply::Hay?TEXT("She's had her hay."):TEXT("The blanket is keeping her warm."));
                break;
            }
            D.Ewe.Take(Item);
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
            default: D.Petting=2.8; ++D.Pats; break;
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
            if(D.Ewe.Holding!=Supply::None){Tell(TEXT("I need a free hand."));break;}
            D.PailHome=D.PailHome<0?D.Row:-1;
            Tell(D.PailHome<0?TEXT("Bucket returned."):TEXT("I can fill this at the garden well."));
            break;
        case Aim::DrawWater:
            D.PailFull=true;
            Tell(TEXT("A full bucket for either trough."));
            break;
        case Aim::Trough:
            if(D.TroughFull[D.Row])Tell(TEXT("Enough water for today."));
            else if(!D.PailFull)Tell(TEXT("I can top this up with a bucket from the well."));
            else{
                D.TroughFull[D.Row]=true;
                D.PailFull=false;
                D.PailHome=-1;
                Tell(TEXT("Fresh water. The bucket is back in its place."));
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
    auto& D=Day;
    Point P=XY(Position);
    double Gap=(D.Animal-P).Size();
    if(!D.Inside&&D.Pet!=Sheep::Settled)
    {
        if(D.Pet!=Sheep::Following && (Gap<375||(D.Pet==Sheep::Waiting&&Gap<960)))
        {
            D.Pet=Sheep::Following;D.Hoofprints.Reset();
        }
        if(D.Pet==Sheep::Following)
        {
            if(Gap>980&&!D.AtGate){D.Pet=Sheep::Lost;D.Hoofprints.Reset();}
            else
            {
                if(D.Hoofprints.IsEmpty()||(P-D.Hoofprints.Last()).Size()>24)D.Hoofprints.Add(P);
                if(D.Hoofprints.Num()>95)D.Hoofprints.RemoveAt(0);
                if(Map.InPen(P)&&Gap<460)D.AtGate=true;
                // Use a frame's entire travel allowance even around a corner.
                // Catch a jogger, but allow someone sprinting to lose the sheep.
                double Left=Dt*(D.AtGate?246.:FMath::Clamp(192.+(Gap-150.)*.77,192.,383.));
                if(!D.AtGate)Left=FMath::Min(Left,Gap-145.);
                while(Left>.01 && !D.Hoofprints.IsEmpty())
                {
                    Point Target=D.Hoofprints[0];
                    if(D.AtGate)
                    {
                        if(Map.InPen(D.Animal))Target=Point(-212,-215);
                        else Target=(D.Animal.X< -700&&(D.Animal-Map.Gate).Size()>95)?Map.Gate:Point(-382,-215);
                    }
                    Point To=Target-D.Animal;
                    double Step=FMath::Min3(To.Size(),Left,8.);
                    if(Step<.01){
                        if(D.AtGate||D.Hoofprints.Num()==1)break;
                        D.Hoofprints.RemoveAt(0);
                        continue;
                    }
                    Point Next=D.Animal+To.GetSafeNormal()*Step;
                    if(!Map.CanStand(Next,18)||Map.Depth(Next)>31)
                    {
                        if(D.AtGate||D.Hoofprints.Num()==1)break;
                        D.Hoofprints.RemoveAt(0);
                        continue;
                    }
                    D.Animal=Next; D.SheepStride+=Step; Left-=Step;
                    D.SheepHeading=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
                    if(!D.AtGate&&To.Size()<=Step+.1&&D.Hoofprints.Num()>1)D.Hoofprints.RemoveAt(0);
                }
                if(Map.InPen(D.Animal)&&D.AtGate&&(D.Animal-Point(-212,-215)).Size()<55)
                {
                    D.Pet=Sheep::Settled;
                    D.Hint=TEXT("There's hay and a folded blanket by the gate.");
                    D.HintTime=3.7;
                }
            }
        }
    }
    if(D.Invites==0||D.WomanState==Stitch::Seated)return;
    D.Phase+=Dt;
    auto Begin=[&](Stitch S){D.WomanState=S;D.Phase=0;};
    switch(D.WomanState)
    {
    case Stitch::Glance: if(D.Phase>.8)Begin(Stitch::Finish);break;
    case Stitch::Finish: if(D.Phase>1.05)Begin(Stitch::SetDown);break;
    case Stitch::SetDown: if(D.Phase>.62)Begin(Stitch::Rise);break;
    case Stitch::Rise: if(D.Phase>1)Begin(Stitch::Walk);break;
    case Stitch::Walk:
    case Stitch::Blocked:
    {
        const Point Path[]={{-151,-3018},{86,-3010},Map.Chair};
        Point To=Path[D.Segment]-D.Woman;
        double Step=FMath::Min(To.Size(),110.*Dt);
        Point Next=D.Woman+To.GetSafeNormal()*Step;
        if((Next-P).Size()<63){D.WomanState=Stitch::Blocked;break;}
        D.WomanState=Stitch::Walk;
        D.Woman=Next; D.Stride+=Step;
        if(To.Size()<=Step+.1&&++D.Segment==3)Begin(Stitch::Sit);
        break;
    }
    case Stitch::Sit:
        if(D.Phase>1){Begin(Stitch::Seated);D.Seatings=1;D.SeatedAt=D.Time-D.InvitationAt;}
        break;
    default:break;
    }
}
