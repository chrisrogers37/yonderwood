#include "Evening.h"
#include "ClimateObservation.h"
#include "PortableRehearsal.h"
#include "PlaceRehearsal.h"
#include "LoftWindow.h"
#include "ValleyAir.h"
#include "Components/AudioComponent.h"
#include "Stock.h"
#include "HandleGrip.h"
#include "UnrealClient.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Dom/JsonObject.h"
#include "InputKeyEventArgs.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "AudioMixerBlueprintLibrary.h"

namespace
{
// Test the posed triangles, including the cuff. A clear sight line through
// the kettle opening alone does not mean the arm is out of the way.
bool ArmBlocksBroth(UProceduralMeshComponent& Arm,FVector From,FVector To)
{
    const auto* Mesh=Arm.GetProcMeshSection(0);
    if(!Mesh||Mesh->ProcIndexBuffer.IsEmpty())return true;
    const auto& World=Arm.GetComponentTransform();
    From=World.InverseTransformPosition(From);
    To=World.InverseTransformPosition(To);
    const auto& Index=Mesh->ProcIndexBuffer;
    const auto& Vertex=Mesh->ProcVertexBuffer;
    FVector Hit,Normal;
    for(int I=0;I+2<Index.Num();I+=3){
        if(FMath::SegmentTriangleIntersection(From,To,Vertex[Index[I]].Position,
            Vertex[Index[I+1]].Position,Vertex[Index[I+2]].Position,Hit,Normal))return true;
    }
    return false;
}
}

TSharedRef<FJsonObject> AWalker::Snapshot() const
{
    auto State=MakeShared<FJsonObject>();
    if(!TestDir.IsEmpty())Farm::Portable::Describe(*this,*State);
    State->SetStringField(TEXT("build"),Version);
    if(!TestDir.IsEmpty()){
        Farm::Climate::Observe(*State,ClimatePlace());
        const auto& Sample=Forecast();
        auto Report=MakeShared<FJsonObject>();
        Report->SetNumberField(TEXT("period"),Sample.Period);
        Report->SetNumberField(TEXT("previous"),int(Sample.Previous));
        Report->SetNumberField(TEXT("current"),int(Sample.Current));
        Report->SetNumberField(TEXT("next"),int(Sample.Next));
        Report->SetNumberField(TEXT("blend"),Sample.Blend);
        Report->SetNumberField(TEXT("cloud"),Sample.Cloud);
        Report->SetNumberField(TEXT("precipitation"),Sample.Precipitation);
        Report->SetNumberField(TEXT("mist"),Sample.Mist);
        Report->SetNumberField(TEXT("wind"),Sample.Wind);
        State->SetObjectField(TEXT("forecast"),Report);
    }
    Farm::Places::RecordTrial(*this,*State);
    State->SetBoolField(TEXT("marigold_packed"),Day.Contents().Find(Farm::Pocket::Marigold)>=0);
    State->SetBoolField(TEXT("yarrow_packed"),Day.Contents().Find(Farm::Pocket::Yarrow)>=0);
    State->SetBoolField(TEXT("marigold_visible"),Parts.FindChecked(TEXT("MeadowMarigold"))->IsVisible());
    State->SetBoolField(TEXT("yarrow_visible"),Parts.FindChecked(TEXT("MeadowYarrow"))->IsVisible());
    State->SetBoolField(TEXT("chamomile_growing"),Day.Herbs.Growing());
    State->SetBoolField(TEXT("chamomile_packed"),Day.Herbs.Carrying());
    State->SetBoolField(TEXT("chamomile_placed"),Day.Herbs.Placed());
    State->SetBoolField(TEXT("etta_noticed"),Day.Herbs.Noticed);
    State->SetBoolField(TEXT("herb_heads"),Parts.FindChecked(TEXT("ChamomileHeads"))->IsVisible());
    State->SetBoolField(TEXT("herb_held"),Parts.FindChecked(TEXT("CarryChamomile"))->IsVisible());
    State->SetBoolField(TEXT("herb_drying"),Parts.FindChecked(TEXT("BenchChamomile"))->IsVisible());
    State->SetBoolField(TEXT("satchel"),Day.PackOpen);
    State->SetBoolField(TEXT("kitchen"),Day.KitchenOpen);
    State->SetNumberField(TEXT("kitchen_pick"),Day.KitchenPick);
    const FString KitchenLine=SupperCaption();
    State->SetBoolField(TEXT("kitchen_reply"),!KitchenLine.IsEmpty());
    State->SetStringField(TEXT("kitchen_line"),KitchenLine);
    State->SetNumberField(TEXT("recipe"),Day.Plot.Recipe);
    State->SetNumberField(TEXT("served_recipe"),Day.Dinner.Recipe);
    State->SetNumberField(TEXT("seed_type"),Day.Memory.SeedType());
    State->SetNumberField(TEXT("cook_time"),Day.Cooking.Remaining());
    State->SetBoolField(TEXT("cook_voice"),CookingVoice);
    auto VisibleMask=[&](FName A,FName B,FName C){
        return int(Parts.FindChecked(A)->IsVisible())+2*int(Parts.FindChecked(B)->IsVisible())
            +4*int(Parts.FindChecked(C)->IsVisible());
    };
    State->SetNumberField(TEXT("pot_roots"),VisibleMask(TEXT("CookRadish"),TEXT("CookTurnip"),TEXT("CookBeet")));
    State->SetNumberField(TEXT("toss"),VisibleMask(TEXT("TossRadish"),TEXT("TossTurnip"),TEXT("TossBeet")));
    State->SetNumberField(TEXT("bowl0_roots"),VisibleMask(TEXT("Radish0"),TEXT("Turnip0"),TEXT("GoldenBeet0")));
    State->SetNumberField(TEXT("bowl1_roots"),VisibleMask(TEXT("Radish1"),TEXT("Turnip1"),TEXT("GoldenBeet1")));
    const auto* Spoon=Parts.FindChecked(TEXT("CookSpoon")).Get();
    State->SetBoolField(TEXT("spoon"),Spoon->IsVisible());
    if(Spoon->IsVisible()){
        const FVector Tip=Spoon->GetComponentLocation();
        const FVector Axis=Spoon->GetUpVector();
        // Bound the full width of the oblique handle at the top
        // of the rolled lip using its narrowest inscribed radius.
        const FVector AtLip=Tip+Axis*((128.-Tip.Z)/Axis.Z);
        const double Outer=FVector::Dist2D(AtLip,FVector(-6,-3272,128))+Farm::StirRadius/Axis.Z;
        State->SetNumberField(TEXT("spoon_lip_gap"),20.*FMath::Cos(UE_PI/42.)-Outer);
        State->SetNumberField(TEXT("spoon_length"),Spoon->GetComponentScale().Z*Farm::StirHeight);
        State->SetNumberField(TEXT("spoon_depth"),120.4-Tip.Z);
        State->SetNumberField(TEXT("spoon_radius"),FVector::Dist2D(Tip,FVector(-6,-3272,120.4)));
        State->SetNumberField(TEXT("spoon_tilt"),Spoon->GetUpVector().Z);
    }
    State->SetNumberField(TEXT("hand_age"),Day.Gesture.Age);
    State->SetBoolField(TEXT("contact"),Day.Gesture.Committed);
    State->SetNumberField(TEXT("broth_turn"),Day.Cooking.BrothTurn());
    State->SetNumberField(TEXT("can_dip"),Day.CanDip);
    const auto& CanPose=Parts.FindChecked(TEXT("Can"))->GetComponentTransform();
    auto* Fill=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("Fill")).Get());
    if(Fill->IsVisible()&&Fill->GetProcMeshSection(0)){
        double Highest=-UE_BIG_NUMBER;
        for(const auto& Vertex:Fill->GetProcMeshSection(0)->ProcVertexBuffer){
            const FVector Water=Fill->GetComponentTransform().TransformPosition(Vertex.Position);
            Highest=FMath::Max(Highest,Water.Z);
        }
        State->SetNumberField(TEXT("can_water_top"),Highest);
    }
    State->SetNumberField(TEXT("can_rim"),CanPose.TransformPosition({0,-11,21}).Z);
    State->SetNumberField(TEXT("can_shore"),Farm::Valley::Lake(Farm::XY(CanPose.GetLocation())));
    State->SetBoolField(TEXT("can_ripple"),Parts.FindChecked(FName(TEXT("CanRipple"),1))->IsVisible());
    for(int I=0;I<2;++I){
        const auto* Bowl=Parts.FindChecked(I?TEXT("Bowl1"):TEXT("Bowl0")).Get();
        const FVector At=Bowl->GetComponentLocation();
        State->SetNumberField(I?TEXT("blue_b_z"):TEXT("blue_a_z"),At.Z);
        State->SetNumberField(I?TEXT("blue_b_y"):TEXT("blue_a_y"),At.Y);
    }
    for(FName Name:{FName(TEXT("WindowSeeds")),FName(TEXT("CarrySeeds"))}){
        const auto* Packet=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(Name).Get());
        int Mark=0;
        if(Packet->IsVisible())
            for(int Type=0;Type<3;++Type)if(Packet->IsMeshSectionVisible(Type+1))Mark|=1<<Type;
        State->SetNumberField(Name==TEXT("WindowSeeds")?TEXT("window_mark"):TEXT("held_mark"),Mark);
    }
    State->SetNumberField(TEXT("pockets"),Day.Contents().Count);
    State->SetNumberField(TEXT("selected"),int(Day.Selected));
    State->SetNumberField(TEXT("pocket_preview"),int(Day.Preview));
    State->SetBoolField(TEXT("seed_preview"),Parts.FindChecked(TEXT("CarrySeeds"))->IsVisible());
    State->SetBoolField(TEXT("jam_preview"),Parts.FindChecked(TEXT("CarryJam"))->IsVisible());
    auto RecordVisit=[&](const FString& Prefix,const Farm::ResidentVisit& Visit){
        const auto Cue=Visit.Pose();
        const auto& View=Visit.Sight();
        State->SetNumberField(Prefix+TEXT("starts"),Visit.Starts());
        State->SetNumberField(Prefix+TEXT("returns"),Visit.Returns());
        State->SetNumberField(Prefix+TEXT("distance"),View.Distance);
        State->SetBoolField(Prefix+TEXT("clear"),View.State==Farm::ResidentSight::Result::Clear);
        State->SetBoolField(Prefix+TEXT("blocked"),View.State==Farm::ResidentSight::Result::Blocked);
        State->SetBoolField(Prefix+TEXT("tracking"),Cue.Tracking);
        State->SetNumberField(Prefix+TEXT("look"),Cue.Look);
        State->SetNumberField(Prefix+TEXT("dip"),Cue.Dip);
        State->SetNumberField(Prefix+TEXT("age"),Cue.Age);
    };
    RecordVisit(TEXT("potter_"),PotterAttention);
    // Read the effective far visit without consuming it or waking the stall.
    auto VisitNow=BakerState.Attention;
    auto Absence=BakerAway;
    Absence.Resume(VisitNow,Day.Time);
    RecordVisit(TEXT("baker_"),VisitNow);
    State->SetNumberField(TEXT("dawn_events"),Day.Dawns.Delivered());
    State->SetNumberField(TEXT("next_dawn"),Day.Dawns.NextSecond());
    State->SetNumberField(TEXT("garden_updates"),Day.GardenUpdates);
    State->SetNumberField(TEXT("baker_updates"),Day.BakerUpdates);
    State->SetNumberField(TEXT("potter_pitch"),Parts.FindChecked(TEXT("PotterHead"))->GetRelativeRotation().Pitch);
    State->SetNumberField(TEXT("potter_arm_pitch"),Parts.FindChecked(TEXT("PotterArms"))->GetRelativeRotation().Pitch);
    State->SetBoolField(TEXT("potter_familiar"),Day.Trip.Familiar());
    State->SetNumberField(TEXT("speech_left"),Day.SpeechTime);
    State->SetNumberField(TEXT("baker_yaw"),Parts.FindChecked(TEXT("BakerHead"))->GetRelativeRotation().Yaw);
    State->SetNumberField(TEXT("baker_time"),BakerState.Work);
    State->SetNumberField(TEXT("baker_pitch"),Parts.FindChecked(TEXT("BakerHead"))->GetRelativeRotation().Pitch);
    State->SetNumberField(TEXT("loaf_height"),Parts.FindChecked(TEXT("BakerLoaf"))->GetRelativeLocation().Z);
    State->SetNumberField(TEXT("kingfisher"),BirdFlight);
    State->SetNumberField(TEXT("bird_y"),Parts.FindChecked(TEXT("Kingfisher"))->GetComponentLocation().Y);
    State->SetBoolField(TEXT("bird_ring"),Parts.FindChecked(TEXT("KingfisherRing"))->IsVisible());
    State->SetNumberField(TEXT("flock"),FlockAge);
    State->SetBoolField(TEXT("chimneys"),Parts.Contains(TEXT("BreadSmoke"))&&Parts.Contains(TEXT("LinenSmoke")));
    State->SetNumberField(TEXT("street_wind"),MarketFlags[3]->GetRelativeRotation().Pitch);
    State->SetNumberField(TEXT("awning"),Parts.FindChecked(TEXT("AppleValance"))->GetRelativeRotation().Roll);
    State->SetNumberField(TEXT("market_level"),MarketGain);
    State->SetNumberField(TEXT("woods_level"),ForestGain);
    State->SetStringField(TEXT("map"),GetWorld()->GetMapName());
    State->SetStringField(TEXT("scenario"),TEXT("farm"));
    State->SetNumberField(TEXT("startup_s"),FPlatformTime::Seconds()-GStartTime);
    State->SetBoolField(TEXT("harvested"),Day.Jam.Holding());
    State->SetBoolField(TEXT("ripe_berries"),Day.Jam.Ripe());
    State->SetBoolField(TEXT("jam_waiting"),Day.Jam.Waiting());
    State->SetBoolField(TEXT("jam_ready"),Day.Jam.Ready());
    State->SetBoolField(TEXT("jam_packed"),Day.Jam.Packed());
    State->SetBoolField(TEXT("jam_on_bread"),Day.Jam.OnBread());
    State->SetBoolField(TEXT("patch_visible"),Parts.FindChecked(TEXT("Fruit"))->IsVisible());
    State->SetBoolField(TEXT("fruit_basket"),Parts.FindChecked(TEXT("Basket"))->IsVisible());
    State->SetBoolField(TEXT("dish_visible"),Parts.FindChecked(TEXT("PreserveDish"))->IsVisible());
    State->SetBoolField(TEXT("shelf_fruit"),Parts.FindChecked(TEXT("PreserveFruit"))->IsVisible());
    State->SetBoolField(TEXT("jar_visible"),Parts.FindChecked(TEXT("PreserveJar"))->IsVisible());
    State->SetBoolField(TEXT("jam_visible"),Parts.FindChecked(TEXT("LunchJam"))->IsVisible());
    State->SetBoolField(TEXT("mill_near"),Day.Mill.Near());
    State->SetBoolField(TEXT("mill_busy"),Day.Mill.Busy());
    State->SetBoolField(TEXT("mill_ready"),Day.Mill.Ready());
    State->SetBoolField(TEXT("mill_spoken"),Day.Mill.Spoken());
    State->SetBoolField(TEXT("mill_familiar"),Day.Mill.Familiar());
    State->SetNumberField(TEXT("mill_tie"),Day.Mill.Tie());
    State->SetNumberField(TEXT("mill_attention"),Day.Mill.Attention());
    State->SetNumberField(TEXT("mill_pitch"),Parts.FindChecked(TEXT("MillWheel"))->GetRelativeRotation().Pitch);
    State->SetNumberField(TEXT("fergus_pitch"),Parts.FindChecked(TEXT("FergusHead"))->GetRelativeRotation().Pitch);
    State->SetBoolField(TEXT("jar_ready"),Day.Trip.Available());
    State->SetBoolField(TEXT("has_jar"),Day.Trip.HasJar());
    State->SetBoolField(TEXT("jar_returned"),Day.Trip.Returned());
    State->SetBoolField(TEXT("flowers"),Day.Trip.Flowers());
    State->SetBoolField(TEXT("flowers_home"),Day.Trip.Home());
    State->SetBoolField(TEXT("remembered"),Day.Trip.Remembered());
    State->SetBoolField(TEXT("porch_jar"),Parts.FindChecked(TEXT("LoanPorch"))->IsVisible());
    State->SetBoolField(TEXT("wheel_jar"),Parts.FindChecked(TEXT("LoanWheel"))->IsVisible());
    State->SetBoolField(TEXT("porch_vase"),Parts.FindChecked(TEXT("Vase"))->IsVisible());
    State->SetBoolField(TEXT("porch_flowers"),Parts.FindChecked(TEXT("HomeFlowers"))->IsVisible());
    State->SetBoolField(TEXT("holding_jar"),Parts.FindChecked(TEXT("CarryCrock"))->IsVisible());
    State->SetBoolField(TEXT("holding_flowers"),Parts.FindChecked(TEXT("CarryPosy"))->IsVisible());
    State->SetNumberField(TEXT("potter_yaw"),Parts.FindChecked(TEXT("PotterHead"))->GetRelativeRotation().Yaw);
    State->SetNumberField(TEXT("wheel_yaw"),Parts.FindChecked(TEXT("PotterWheel"))->GetRelativeRotation().Yaw);
    State->SetNumberField(TEXT("reply"),Farm::InteractionId(Day.Choice));
    const bool Talking=Day.SpeechTime>0||Day.Choice!=Farm::Aim::None;
    State->SetStringField(TEXT("speaker"),Talking?Day.Speaker:FString());
    State->SetStringField(TEXT("words"),Talking?Day.Words:FString());
    const auto& Plot=Day.Plot;
    State->SetBoolField(TEXT("can_full"),Plot.WaterLeft()==Farm::Garden::FullCan);
    State->SetNumberField(TEXT("water_left"),Plot.WaterLeft());
    State->SetNumberField(TEXT("pour_row"),Day.PourRow);
    State->SetNumberField(TEXT("pour_column"),Day.PourColumn);
    auto* Bee=Parts.FindChecked(TEXT("GardenBee")).Get();
    State->SetBoolField(TEXT("garden_bee"),Bee->IsVisible());
    State->SetNumberField(TEXT("bee_height"),Bee->GetComponentLocation().Z);
    State->SetBoolField(TEXT("splash"),Parts.FindChecked(TEXT("GardenSplash"))->IsVisible());
    // Count spray groups in frame below the nozzle, independent of the
    // splash on the ground. Still inspect the image for occlusion.
    int BelowRose=0;
    if(Day.PourRow>=0){
        const auto& Camera=Eye->GetComponentTransform();
        const FVector Tip=Parts.FindChecked(TEXT("Can"))->GetRelativeTransform().TransformPosition({11,-30,26});
        const double HalfWidth=FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5));
        for(int N=1;;++N){
            const auto* Group=Parts.Find(FName(TEXT("GardenSpray"),N));
            if(!Group)break;
            if(!(*Group)->IsVisible())continue;
            const FVector P=Camera.InverseTransformPosition((*Group)->GetComponentLocation());
            if(P.X>0 && FMath::Abs(P.Y)<P.X*HalfWidth && FMath::Abs(P.Z)<P.X*HalfWidth*9./16. &&
                P.Z/P.X<Tip.Z/Tip.X-.045)++BelowRose;
        }
    }
    State->SetNumberField(TEXT("below_rose"),BelowRose);
    int HeldCrop=-1,VisibleCrops=0;
    for(int Type=0;Type<UE_ARRAY_COUNT(GardenView.Crops);++Type)
        if(GardenView.Crops[Type].Picked->IsVisible()){HeldCrop=Type; ++VisibleCrops;}
    State->SetNumberField(TEXT("visible_crops"),VisibleCrops);
    State->SetNumberField(TEXT("held_crop"),HeldCrop);
    for(int Type=0;Type<3;++Type)
        State->SetNumberField(FString::Printf(TEXT("produce_%d"),Type),Plot.Produce[Type]);
    State->SetNumberField(TEXT("pours"),Plot.Pours);
    State->SetNumberField(TEXT("pour_animation"),Day.Pour);
    State->SetNumberField(TEXT("garden_row"),Day.Row);
    State->SetNumberField(TEXT("watered"),Plot.Watered);
    State->SetNumberField(TEXT("sown"),Plot.Sown);
    State->SetNumberField(TEXT("bunches"),Plot.Bunches);
    State->SetNumberField(TEXT("shared"),Plot.Shared);
    State->SetNumberField(TEXT("last_row"),Plot.LastHarvest);
    State->SetNumberField(TEXT("picked"),Plot.Bunches+Plot.Shared);
    const TCHAR* Stage[]={TEXT("dry"),TEXT("wet"),TEXT("ripe"),TEXT("bare")};
    for(int I=0;I<Farm::Garden::Rows;++I){
        State->SetStringField(FString::Printf(TEXT("bed_%d"),I),Stage[int(Plot.Beds[I])]);
        State->SetNumberField(FString::Printf(TEXT("wet_%d"),I),Plot.WetCount(I));
        State->SetNumberField(FString::Printf(TEXT("shown_wet_%d"),I),DisplayedWet[I]);
    }
    State->SetNumberField(TEXT("post"),PostY);
    auto* PC=Cast<AHands>(GetController());
    if(PC){
        State->SetBoolField(TEXT("cursor"),PC->ShouldShowMouseCursor());
        State->SetBoolField(TEXT("drag"),PC->Drag);
    }
    if(auto* Viewport=GetWorld()->GetGameViewport()){
        State->SetBoolField(TEXT("temporary_capture"),Viewport->GetMouseCaptureMode()==EMouseCaptureMode::CaptureDuringMouseDown);
        State->SetBoolField(TEXT("locked"),Viewport->LockDuringCapture());
        State->SetBoolField(TEXT("hide_drag"),Viewport->HideCursorDuringCapture());
    }
    State->SetBoolField(TEXT("door_open"),Day.DoorOpen);
    State->SetNumberField(TEXT("door_angle"),Day.DoorAngle);
    State->SetNumberField(TEXT("door_uses"),Day.DoorUses);
    State->SetNumberField(TEXT("greetings"),Day.Greetings);
    State->SetNumberField(TEXT("pats"),Day.Pats);
    State->SetNumberField(TEXT("sheep_hold"),Day.SheepInput.Progress());
    State->SetNumberField(TEXT("stroke_age"),Day.StrokeLeft>0?Farm::SheepStroke::Duration-Day.StrokeLeft:0.);
    State->SetNumberField(TEXT("roam_speed"),Day.Roam.Speed);
    const TCHAR* Items[]={TEXT("none"),TEXT("hay"),TEXT("blanket")};
    State->SetStringField(TEXT("supply"),Items[int(Day.Ewe.Holding)]);
    State->SetBoolField(TEXT("fed"),Day.Ewe.Fed);
    State->SetBoolField(TEXT("warm"),Day.Ewe.Warm);
    State->SetBoolField(TEXT("familiar"),Day.Ewe.Familiar);
    State->SetBoolField(TEXT("welcomed"),Day.Ewe.Welcomed);
    State->SetNumberField(TEXT("quiet_seconds"),Day.Ewe.QuietSeconds);
    State->SetNumberField(TEXT("at_ease"),Day.Ewe.AtEase());
    State->SetNumberField(TEXT("offer_cheek"),Day.Ewe.OfferCheek());
    const FRotator Muzzle=Parts.FindChecked(TEXT("Muzzle"))->GetRelativeRotation();
    State->SetNumberField(TEXT("muzzle_pitch"),Muzzle.Pitch);
    State->SetNumberField(TEXT("muzzle_roll"),Muzzle.Roll);
    State->SetNumberField(TEXT("welcome"),Day.Welcome);
    State->SetNumberField(TEXT("chew"),Day.Chew);
    State->SetNumberField(TEXT("rest"),Day.Rest);
    State->SetNumberField(TEXT("gait"),Day.Gait);
    State->SetBoolField(TEXT("wool_pressed"),!BrushedPiece.IsNone());
    // Record what the mesh components are actually displaying, including
    // unintended overlaps when a grip changes.
    int VisibleArms=0;
    for(int I=0;I<2;++I){
        Farm::Grip Shown=Farm::Grip::Empty;
        for(int J=1;J<int(Farm::Grip::Count);++J){
            int Index=I*int(Farm::Grip::Count)+J;
            if(!ArmMeshes.IsValidIndex(Index))continue;
            auto* Part=ArmMeshes[Index].Get();
            if(!Part||!Part->IsVisible())continue;
            Shown=Farm::Grip(J);
            ++VisibleArms;
            if(Shown==Farm::Grip::Handle){
                const auto& Back=ArmMotionState[I].Shapes[J].ForearmBack;
                const double Bend=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-Back.X,-1.,1.)));
                State->SetNumberField(I?TEXT("right_bend"):TEXT("left_bend"),Bend);
                const auto Size=Farm::MeasureHandle(*Part,!I);
                const FString Prefix=I?TEXT("right_"):TEXT("left_");
                State->SetNumberField(Prefix+TEXT("skin"),Size.SurfaceError);
                State->SetNumberField(Prefix+TEXT("wrist_width"),Size.WristWidth);
                State->SetNumberField(Prefix+TEXT("wrist_depth"),Size.WristDepth);
                State->SetNumberField(Prefix+TEXT("palm_width"),Size.PalmWidth);
                State->SetNumberField(Prefix+TEXT("thumb_height"),Size.ThumbHeight);
                State->SetNumberField(Prefix+TEXT("thumb_drop"),Size.ThumbDrop);
                State->SetNumberField(Prefix+TEXT("nail_out"),Size.NailOut);
                const auto Normal=Part->GetRelativeTransform().GetUnitAxis(EAxis::Y)*(I?1.:-1.);
                State->SetNumberField(I?TEXT("right_back_z"):TEXT("left_back_z"),Normal.Z);
            }
            if(Shown==Farm::Grip::Stroke){
                const auto& Hand=Part->GetComponentTransform();
                const auto Palm=Eye->GetComponentTransform().InverseTransformPosition(Hand.GetLocation());
                const double Width=2.*FMath::Max(1.,Palm.X)*FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5));
                State->SetNumberField(TEXT("stroke_u"),.5+Palm.Y/Width);
                State->SetNumberField(TEXT("stroke_v"),.5-Palm.Z*16./(9.*Width));
                State->SetNumberField(TEXT("stroke_travel"),Day.StrokeTravel);
                const FVector Pad=Hand.TransformPosition({0,0,-1.7});
                State->SetNumberField(TEXT("stroke_gap"),FVector::Distance(Pad,Day.StrokePatch));
                double Clearance=100.;
                for(FName Key:{FName(TEXT("Fleece")),FName(TEXT("Muzzle")),FName(TEXT("Cover"))}){
                    auto* Mesh=Cast<UProceduralMeshComponent>(Parts.FindChecked(Key).Get());
                    Clearance=FMath::Min(Clearance,Farm::WoolClearance(Mesh,Pad,Part->GetUpVector()));
                }
                State->SetNumberField(TEXT("stroke_wool_gap"),Clearance);
                FVector Nails[4];
                if(!BrushedPiece.IsNone()&&Farm::StrokeNails(*Part,Nails)){
                    auto* Wool=Cast<UProceduralMeshComponent>(Parts.FindChecked(BrushedPiece).Get());
                    double Lowest=100.;
                    for(const FVector& Nail:Nails)
                        Lowest=FMath::Min(Lowest,Farm::WoolClearance(Wool,Nail,Part->GetUpVector()));
                    State->SetNumberField(TEXT("stroke_nail_gap"),Lowest);
                }
                State->SetNumberField(TEXT("stroke_approach"),(Eye->GetComponentLocation()-Pad).GetSafeNormal()|Day.StrokeNormal);
                State->SetNumberField(TEXT("stroke_alignment"),Day.StrokeNormal|Part->GetUpVector());
                const auto& Back=ArmMotionState[I].Shapes[J].ForearmBack;
                State->SetNumberField(TEXT("wrist_bend"),FMath::RadiansToDegrees(FMath::Acos(-Back.X)));
            }
            if(Shown==Farm::Grip::Cloth&&(Day.Ewe.Holding==Farm::Supply::Blanket||
               Farm::SoftCarry::Returning(Day.Time,Day.WoolReturnedAt))){
                auto* Wool=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("CarryWool")).Get());
                auto* Shelf=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("Fold")).Get());
                const auto& Fold=Wool->GetRelativeTransform();
                const auto& Rest=Shelf->GetProcMeshSection(0)->ProcVertexBuffer;
                const auto& Carry=Wool->GetProcMeshSection(0)->ProcVertexBuffer;
                // Read the deformed underside, independently of the motion formula.
                auto Under=[&](double X){
                    const FVector Anchor(X,Farm::BlanketFold::SupportY,0.);
                    for(int K=0;K<Rest.Num()&&K<Carry.Num();++K)
                        if(Rest[K].Position.Equals(Anchor,.001))
                            return Shelf->IsVisible()?Rest[K].Position:Carry[K].Position;
                    return FVector(0.,0.,1000.);
                };
                const FVector Support=Fold.TransformPosition(Under((I?1.:-1.)*Day.WoolSide*Farm::BlanketFold::SupportX))*FoldProjection;
                const FVector Pad=Part->GetRelativeLocation()+1.65*Fold.GetUnitAxis(EAxis::Z);
                const auto& Present=Shelf->IsVisible()?Shelf->GetComponentTransform():Wool->GetComponentTransform();
                const FVector Centre=Eye->GetComponentTransform().InverseTransformPosition(Present.GetLocation());
                State->SetNumberField(I?TEXT("right_pad_u"):TEXT("left_pad_u"),Pad.Y/FMath::Max(1.,Pad.X));
                State->SetNumberField(TEXT("wool_elevation"),FMath::Atan2(Centre.Z,Centre.X));
                State->SetNumberField(TEXT("wool_span"),Present.GetScale3D().X*44./FMath::Max(1.,Centre.X));
                State->SetNumberField(I?TEXT("wool_right"):TEXT("wool_left"),FVector::Distance(Pad,Support));
                State->SetNumberField(TEXT("wool_drop"),
                    -Under(0.).Z*Fold.GetScale3D().Z);
                State->SetNumberField(TEXT("wool_sway"),FoldMotion.Sway);
                State->SetNumberField(TEXT("wool_skew"),(Under(-10.).Z-Under(10.).Z)*Fold.GetScale3D().Z);
                // Check the visible surface independently of the projected grip proxy.
                State->SetNumberField(TEXT("wool_shelf_gap"),
                    FVector::Distance(Wool->GetComponentLocation(),Shelf->GetComponentLocation()));
                State->SetNumberField(TEXT("wool_axis_dot"),
                    FVector::DotProduct(Wool->GetForwardVector(),Shelf->GetForwardVector()));
                State->SetNumberField(TEXT("shelf_axis_x"),Shelf->GetForwardVector().X);
                const FVector LocalPad((I?1.:-1.)*Day.WoolSide*Farm::BlanketFold::SupportX,
                                       Farm::BlanketFold::SupportY,0.);
                const FVector TargetPad=Eye->GetComponentTransform().InverseTransformPosition(
                    Present.TransformPosition(LocalPad));
                State->SetNumberField(I?TEXT("wool_right_ray"):TEXT("wool_left_ray"),
                    FVector::Distance(Pad.GetSafeNormal(),TargetPad.GetSafeNormal()));
                State->SetNumberField(TEXT("wool_u"),Centre.Y/FMath::Max(1.,Centre.X));
            }
            if(Shown==Farm::Grip::Latch){
                const auto& Lever=Parts.FindChecked(TEXT("DoorLatch"))->GetComponentTransform();
                const auto Palm=Part->GetComponentTransform().TransformPosition(Farm::StirAnchor);
                const FVector Local=Lever.InverseTransformPosition(Palm);
                State->SetNumberField(TEXT("latch_error"),FVector::Distance(Local,{Local.X>0?15.:-15.,-10.,0.}));
                State->SetNumberField(TEXT("latch_press"),Parts.FindChecked(TEXT("DoorLatch"))->GetRelativeRotation().Roll);
            }
            if((Shown==Farm::Grip::Cradle||Shown==Farm::Grip::Rim)&&Day.Find(1)>=0){
                const auto& BowlPose=Parts.FindChecked(Day.Find(1)?TEXT("Bowl1"):TEXT("Bowl0"))->GetComponentTransform();
                const auto Support=BowlPose.TransformPosition(I?Farm::RimPalm:Farm::CradlePalm);
                State->SetNumberField(I?TEXT("bowl_right"):TEXT("bowl_left"),
                    FVector::Distance(Part->GetComponentLocation(),Support));
            }
            if(Shown==Farm::Grip::Stalk){
                const auto Stem=Parts.FindChecked(TEXT("HarvestStem"))->GetComponentLocation();
                const auto Grasp=Part->GetComponentTransform().TransformPosition(Farm::StirAnchor);
                State->SetNumberField(TEXT("stem_error"),FVector::Distance(Grasp,Stem));
            }
            if(Shown==Farm::Grip::Stir&&Spoon->IsVisible()){
                const FVector GripPoint=Spoon->GetComponentTransform().TransformPosition({0,0,Farm::StirHeight});
                const FVector Fingers=Part->GetComponentTransform().TransformPosition(Farm::StirAnchor);
                const FVector Wrist=Part->GetComponentTransform().TransformPosition({-6.,0.,0.});
                const FVector Back=ArmMotionState[I].Shapes[J].ForearmBack;
                const FVector ToEye=(Eye->GetComponentLocation()-Wrist).GetSafeNormal();
                const FVector Soup(-6.,-3272.,120.4);
                const FVector Sight=Eye->GetComponentLocation()-Soup;
                State->SetNumberField(TEXT("broth_lip_gap"),Sight.Z*19.94/FMath::Max(1.,Sight.Size2D())-7.6);
                State->SetBoolField(TEXT("arm_over_broth"),ArmBlocksBroth(*Part,Eye->GetComponentLocation(),Soup));
                State->SetNumberField(TEXT("broth_aim"),-Sight.GetSafeNormal()|Eye->GetForwardVector());
                State->SetNumberField(TEXT("wrist_bend"),FMath::RadiansToDegrees(FMath::Acos(-Back.X)));
                State->SetNumberField(TEXT("wrist_drop"),GripPoint.Z-Wrist.Z);
                State->SetNumberField(TEXT("stir_grip_eye"),FVector::Distance(GripPoint,Eye->GetComponentLocation()));
                const FVector Cap=Spoon->GetComponentTransform().TransformPosition({0,0,Farm::StirHeight+9.});
                State->SetNumberField(TEXT("stir_cap_eye"),FVector::Distance(Cap,Eye->GetComponentLocation()));
                // Project the posed grip and cup in the 16:9 replay, even
                // outside the image. Distance alone missed a floating shaft.
                const double HalfFov=FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5));
                auto RecordPoint=[&](FVector Point,const TCHAR* U,const TCHAR* V){
                    const FVector P=Eye->GetComponentTransform().InverseTransformPosition(Point);
                    const double Width=2.*FMath::Max(1.,P.X)*HalfFov;
                    State->SetNumberField(U,P.X>0?.5+P.Y/Width:-1.);
                    State->SetNumberField(V,P.X>0?.5-P.Z*16./(9.*Width):-1.);
                };
                RecordPoint(Cap,TEXT("cap_u"),TEXT("cap_v"));
                RecordPoint(GripPoint,TEXT("grip_u"),TEXT("grip_v"));
                RecordPoint(Spoon->GetComponentLocation(),TEXT("cup_u"),TEXT("cup_v"));
                State->SetNumberField(TEXT("hand_back"),ToEye|Part->GetRightVector());
                State->SetNumberField(TEXT("finger_gap"),Farm::StirSurfaceError(*Part,Spoon->GetComponentTransform()));
                State->SetNumberField(TEXT("spoon_error"),FVector::Distance(GripPoint,Fingers));
            }else if(Shown==Farm::Grip::Handle&&Day.Loft.Active()){
                const auto G=Day.Loft.Hand(Day.Time,I);
                const double Side=I?1.:-1.;
                const FVector Bar(-355.-Side*18.,-2627.+4.75*G.Rung,41.+28.*G.Rung);
                const FVector Pad=Part->GetComponentTransform().TransformPosition(Farm::HandleGrip::Anchor<FVector>(Side));
                State->SetNumberField(I?TEXT("right_rung_error"):TEXT("left_rung_error"),FVector::Distance(Bar,Pad));
                State->SetNumberField(I?TEXT("right_rung_axis"):TEXT("left_rung_axis"),
                    FMath::Abs(Part->GetUpVector()|FVector::ForwardVector));
            }else if(Shown==Farm::Grip::Handle&&I==1&&Day.Road.Last==Farm::Aim::Well
                     &&Day.Road.Gesture<.8&&Day.Touch>0.){
                const auto& Shaft=Parts.FindChecked(TEXT("TownCrank"))->GetComponentTransform();
                const auto& Cam=Eye->GetComponentTransform();
                const FVector Pin=Cam.InverseTransformPosition(Shaft.TransformPosition({129.,0.,-37.}));
                const FVector Pad=Part->GetRelativeTransform().TransformPosition(Farm::HandleGrip::Anchor<FVector>());
                const FVector Back=ArmMotionState[I].Shapes[J].ForearmBack;
                State->SetNumberField(TEXT("crank_wrist_bend"),
                    FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(-Back.X,-1.,1.))));
                // Compare rays. The view-model hand is closer than the world prop.
                State->SetNumberField(TEXT("crank_aim_error"),
                    FVector::Distance(Pin.GetSafeNormal(),Pad.GetSafeNormal()));
            }else if(Shown==Farm::Grip::Handle){
                const auto* Pail=Parts.FindChecked(TEXT("HeldPail")).Get();
                const bool Returning=Day.Bucket.Busy(Day.Time);
                const int Id=Returning?Day.Bucket.Home:Day.PailHome;
                const FVector Fingers=Part->GetRelativeTransform().TransformPosition(Farm::HandleGrip::Anchor<FVector>());
                if(Id>=0){
                    const auto& Yard=Parts.FindChecked(Farm::StockPart(TEXT("YardPail"),Id))->GetComponentTransform();
                    const auto& Cam=Eye->GetComponentTransform();
                    const FTransform Actual=Pail->IsVisible()?Pail->GetRelativeTransform():Yard.GetRelativeTransform(Cam);
                    const FVector Rod=Actual.TransformPosition({0,0,48});
                    const double Width=2.*FMath::Max(1.,Rod.X)*FMath::Tan(FMath::DegreesToRadians(Eye->FieldOfView*.5));
                    State->SetNumberField(TEXT("bucket_u"),Rod.X>0?.5+Rod.Y/Width:-1.);
                    State->SetNumberField(TEXT("bucket_v"),Rod.X>0?.5-Rod.Z*16./(9.*Width):-1.);
                    const FVector Up=Part->GetRelativeTransform().GetUnitAxis(EAxis::Z);
                    State->SetNumberField(TEXT("pail_hand_x"),Up.X);
                    State->SetNumberField(TEXT("pail_hand_y"),Up.Y);
                    State->SetNumberField(TEXT("pail_hand_z"),Up.Z);
                    State->SetNumberField(TEXT("bucket_ray_error"),
                        FVector::Distance(Rod.GetSafeNormal(),Fingers.GetSafeNormal()));
                    State->SetNumberField(TEXT("pail_scale"),Actual.GetScale3D().X);
                    State->SetNumberField(TEXT("pail_travel"),FVector::Distance(
                        Yard.TransformPosition({0,0,48}),Cam.TransformPosition(Rod)));
                    State->SetNumberField(TEXT("bucket_grip_error"),FVector::Distance(Rod,Fingers));
                }else{
                    const auto& Can=Parts.FindChecked(TEXT("Can"))->GetRelativeTransform();
                    State->SetNumberField(TEXT("handle_error"),FVector::Distance(
                        Can.TransformPosition({-4,19,12}),Fingers));
                    State->SetNumberField(TEXT("can_axis"),FMath::Abs(
                        Can.GetUnitAxis(EAxis::Z)|Part->GetRelativeTransform().GetUnitAxis(EAxis::Z)));
                }
            }
            State->SetNumberField(I?TEXT("right_curl"):TEXT("left_curl"),Poses[I].Curl);
            if(I==1)State->SetNumberField(TEXT("right_height"),Part->GetRelativeLocation().Z);
        }
        State->SetStringField(I?TEXT("right_grip"):TEXT("left_grip"),Farm::GripName(Shown));
    }
    State->SetNumberField(TEXT("visible_arms"),VisibleArms);
    const auto& Dinner=Day.Dinner;
    const FVector EyeWorld=Position+Eye->GetRelativeLocation();
    State->SetNumberField(TEXT("bearing"),FRotator::ClampAxis(Heading));
    State->SetNumberField(TEXT("eye_x"),EyeWorld.X);
    State->SetNumberField(TEXT("eye_y"),EyeWorld.Y);
    State->SetNumberField(TEXT("eye_z"),EyeWorld.Z);
    State->SetNumberField(TEXT("object_audio"),CottageVoiceLeft);
    State->SetNumberField(TEXT("home_sound"),int(Day.Foley.Playing));
    State->SetNumberField(TEXT("home_sound_left"),Day.Foley.Left);
    State->SetNumberField(TEXT("home_starts"),Day.Foley.Starts);
    State->SetNumberField(TEXT("weight_contacts"),Day.Foley.Contacts);
    State->SetNumberField(TEXT("home_contact"),int(Day.Foley.LastContact));
    State->SetNumberField(TEXT("home_contact_at"),Day.Foley.ContactAt);
    State->SetBoolField(TEXT("timber"),Day.Feet.Floor.Material==1);
    State->SetNumberField(TEXT("mouse_age"),Day.Road.MouseAge);
    State->SetBoolField(TEXT("mouse_out"),Parts.FindChecked(TEXT("RoadMouse"))->IsVisible());
    State->SetNumberField(TEXT("chime_age"),Day.Road.ChimeAge);
    State->SetNumberField(TEXT("chime_pitch"),Parts.FindChecked(TEXT("RoadChime"))->GetRelativeRotation().Pitch);
    State->SetNumberField(TEXT("scale_age"),Day.Road.ScaleAge);
    State->SetNumberField(TEXT("pan_z"),Parts.FindChecked(TEXT("ApplePan"))->GetComponentLocation().Z);
    int FallingBeads=0;
    for(const auto* Name:{TEXT("WellDropA"),TEXT("WellDropB"),TEXT("WellDropC"),TEXT("WellDropD")})
        if(Parts.FindChecked(FName(Name))->IsVisible())++FallingBeads;
    State->SetNumberField(TEXT("well_drops"),FallingBeads);
    State->SetNumberField(TEXT("well_age"),Day.Road.WellAge);
    State->SetNumberField(TEXT("pail_z"),Parts.FindChecked(TEXT("TownPail"))->GetComponentLocation().Z);
    State->SetBoolField(TEXT("well_splash"),Parts.FindChecked(TEXT("WellSplash"))->IsVisible());
    State->SetNumberField(TEXT("boat_age"),Day.Road.BoatAge);
    State->SetNumberField(TEXT("boat_y"),Parts.FindChecked(TEXT("ReedHull"))->GetComponentLocation().Y);
    State->SetNumberField(TEXT("spin_age"),Day.Yard.SpinAge);
    State->SetNumberField(TEXT("wing_roll"),Parts.FindChecked(TEXT("SpinnerWingNear"))->GetRelativeRotation().Roll);
    State->SetNumberField(TEXT("bell_age"),Day.Yard.BellAge);
    State->SetNumberField(TEXT("bell_roll"),Parts.FindChecked(TEXT("YardBell"))->GetRelativeRotation().Roll);
    State->SetNumberField(TEXT("stone_age"),Day.Yard.StoneAge);
    State->SetBoolField(TEXT("pebble"),Parts.FindChecked(TEXT("BridgePebble"))->IsVisible());
    State->SetBoolField(TEXT("spray"),Parts.FindChecked(TEXT("BridgeSpray"))->IsVisible());
    State->SetBoolField(TEXT("ripple"),Parts.FindChecked(TEXT("BridgeRippleA"))->IsVisible() ||
        Parts.FindChecked(TEXT("BridgeRippleB"))->IsVisible() || Parts.FindChecked(TEXT("BridgeRippleC"))->IsVisible());
    State->SetBoolField(TEXT("climbing"),Day.Loft.Active());
    State->SetNumberField(TEXT("ladder_phase"),Day.Loft.Active()?Day.Loft.Path(Day.Time):-1.);
    State->SetBoolField(TEXT("shutter_reach"),Day.ShutterIndex>=0&&Day.Time-Day.ShutterStart<.91&&
        ArmMeshes[int(Farm::Grip::Reach)]->IsVisible()&&
        ArmMeshes[int(Farm::Grip::Count)+int(Farm::Grip::Reach)]->IsVisible());
    State->SetNumberField(TEXT("bucket_fill"),Day.Bucket.Fill(Day.Time));
    State->SetNumberField(TEXT("pail"),Day.PailHome);
    State->SetBoolField(TEXT("pail_full"),Day.PailFull());
    State->SetBoolField(TEXT("barn_full"),Day.TroughFull[0]);
    State->SetBoolField(TEXT("pasture_full"),Day.TroughFull[1]);
    State->SetNumberField(TEXT("oak_door"),Day.Yard.Door);
    const auto* HeldBucket=Parts.FindChecked(TEXT("HeldPail")).Get();
    State->SetBoolField(TEXT("bucket_visible"),HeldBucket->IsVisible());
    State->SetBoolField(TEXT("bucket_busy"),Day.Bucket.Active(Day.Time));
    const auto Lag=CarryLag.Current();
    State->SetNumberField(TEXT("carry_forward"),Lag.Forward);
    State->SetNumberField(TEXT("carry_right"),Lag.Right);
    State->SetNumberField(TEXT("carry_stride"),Lag.Stride);
    State->SetNumberField(TEXT("carry_water"),Day.Bucket.At(Day.Time,Day.PailFull()).Water);
    const auto* Disk=Parts.FindChecked(TEXT("PailWater")).Get();
    State->SetBoolField(TEXT("bucket_water"),Disk->IsVisible());
    if(Disk->IsVisible()){
        const auto& Local=Disk->GetRelativeTransform();
        const double Radius=16.4*Local.GetScale3D().X;
        State->SetNumberField(TEXT("water_level"),Local.GetLocation().Z);
        State->SetNumberField(TEXT("water_radius"),Radius);
        State->SetNumberField(TEXT("water_rise"),Radius*Local.GetUnitAxis(EAxis::Z).Size2D());
    }
    State->SetBoolField(TEXT("bucket_stream"),Parts.FindChecked(TEXT("PailStream"))->IsVisible());
    const auto* Body=Parts.FindChecked(TEXT("PailStaves")).Get();
    const bool BucketBusy=Day.Bucket.Busy(Day.Time);
    const int MovingId=BucketBusy?Day.Bucket.Home:Day.PailHome;
    const double Up=Body->GetUpVector().Z;
    State->SetNumberField(TEXT("bucket_tilt"),FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Up,-1.,1.))));
    for(int I=0;I<2;++I){
        const auto* Yard=Parts.FindChecked(Farm::StockPart(TEXT("YardPail"),I)).Get();
        const auto Slot=Day.Pails.At[I];
        const bool MovingBody=MovingId==I&&Body->IsVisible();
        State->SetNumberField(I?TEXT("copies_1"):TEXT("copies_0"),int(Yard->IsVisible())+int(MovingBody));
        State->SetBoolField(I?TEXT("stored_1"):TEXT("stored_0"),Day.Pails.Full[I]);
        State->SetBoolField(I?TEXT("rest_water_1"):TEXT("rest_water_0"),
            Parts.FindChecked(Farm::StockPart(TEXT("RestWater"),I))->IsVisible());
        State->SetBoolField(I?TEXT("yard_bucket_1"):TEXT("yard_bucket_0"),Yard->IsVisible());
        State->SetNumberField(I?TEXT("rest_yard_1"):TEXT("rest_yard_0"),Slot.Yard);
        State->SetNumberField(I?TEXT("edge_1"):TEXT("edge_0"),Slot.Edge);
        State->SetBoolField(I?TEXT("second_spot_1"):TEXT("second_spot_0"),Slot.Second);
        if(Yard->IsVisible()){
            const auto Expected=PortableTrial&&I==0&&Slot.Yard==Farm::PailPlacement::Well ?
                Farm::Portable::RestPoint(*this) : Farm::Valley::At(Farm::PailSpot(Slot),Farm::PailHeight(Slot));
            State->SetNumberField(I?TEXT("rest_error_1"):TEXT("rest_error_0"),
                FVector::Distance(Expected,Yard->GetComponentLocation()));
        }
        if(BucketBusy&&Day.Bucket.Home==I){
            const auto Foot=Body->IsVisible()?Body->GetComponentLocation():Yard->GetComponentLocation();
            if(Slot.Yard!=Farm::PailPlacement::Well){
                const FVector End=Farm::Valley::At(Farm::TroughSpot(Slot.Yard));
                State->SetNumberField(TEXT("clearance"),FMath::Max(FMath::Abs(Foot.X-End.X)-80.5,
                    FMath::Abs(Foot.Y-End.Y)-31.));
                State->SetNumberField(TEXT("above_rim"),Foot.Z-End.Z-51.);
            }
            State->SetNumberField(TEXT("base_gap"),FVector::Distance(Foot,Yard->GetComponentLocation()));
            State->SetNumberField(TEXT("base_height"),Foot.Z-Yard->GetComponentLocation().Z);
            State->SetNumberField(TEXT("visible_pails"),int(Body->IsVisible())+int(Yard->IsVisible()));
        }
    }
    ObserveStorm(*State);
    State->SetNumberField(TEXT("gust"),Storm.Breeze.Gust);
    State->SetNumberField(TEXT("shutter_starts"),Day.ShutterStarts);
    State->SetStringField(TEXT("shutter_hint"),Day.ShutterHint);
    if(Sounds.Num()>=2){
        State->SetNumberField(TEXT("day_birds_gain"),Sounds[1]->VolumeMultiplier);
        State->SetNumberField(TEXT("wind_gain"),Sounds[0]->VolumeMultiplier);
        State->SetBoolField(TEXT("wind_paused"),Sounds[0]->bIsPaused);
    }
    // Read the rendered panels. Each front and back quad pair has eight vertices.
    auto* Cloth=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(TEXT("LoftLinen")).Get());
    const auto& Linen=Cloth->GetProcMeshSection(0)->ProcVertexBuffer;
    constexpr int Hem=11*8+3,PanelSize=18*12*8;
    if(Linen.Num()==2*PanelSize){
        State->SetNumberField(TEXT("linen_rod"),Linen[0].Position.Y);
        State->SetNumberField(TEXT("linen_left"),Linen[Hem].Position.Y);
        State->SetNumberField(TEXT("linen_right"),Linen[PanelSize+Hem].Position.Y);
    }
    const auto Rose=Parts.FindChecked(TEXT("GateRose"))->GetRelativeRotation();
    State->SetNumberField(TEXT("rose_pitch"),Rose.Pitch);
    State->SetNumberField(TEXT("rose_roll"),Rose.Roll);
    for(int I=0;I<2;++I){
        const auto* Water=Parts.FindChecked(Farm::StockPart(TEXT("TroughWater"),I)).Get();
        const auto* Marks=Parts.FindChecked(Farm::StockPart(TEXT("TroughBreeze"),I)).Get();
        const auto Delta=Marks->GetComponentLocation()-Water->GetComponentLocation();
        const FString Key=FString::Printf(TEXT("ripple_%d_"),I);
        State->SetBoolField(Key+TEXT("attached"),Marks->GetAttachParent()==Water);
        State->SetNumberField(Key+TEXT("x"),Delta.X);
        State->SetNumberField(Key+TEXT("y"),Delta.Y);
        State->SetNumberField(Key+TEXT("z"),Delta.Z);
        State->SetNumberField(Key+TEXT("width"),Marks->GetRelativeScale3D().X);
    }
    // Measure both leaves, independently of the requested hinge state.
    int OpenCount=0,ShutCount=0;
    for(int W=0;W<UE_ARRAY_COUNT(LoftWindow::Windows);++W){
        auto Opening=[&](int Side){
            const double Yaw=Parts.FindChecked(LoftWindow::Leaf(W,Side))->GetRelativeRotation().Yaw;
            return Side*FRotator::NormalizeAxis(Yaw-LoftWindow::Windows[W].Yaw);
        };
        const double LeftLeaf=Opening(-1),RightLeaf=Opening(1);
        if(FMath::Abs(LeftLeaf-90.)<.1&&FMath::Abs(RightLeaf-90.)<.1)++OpenCount;
        if(FMath::Abs(LeftLeaf)<.1&&FMath::Abs(RightLeaf)<.1)++ShutCount;
        if(W==0){
            State->SetNumberField(TEXT("loft_left"),LeftLeaf);
            State->SetNumberField(TEXT("loft_right"),RightLeaf);
        }
        if(W==5){
            State->SetBoolField(TEXT("bedroom_shut"),Day.ClosedShutters.Contains(W));
            State->SetNumberField(TEXT("bedroom_left"),LeftLeaf);
            State->SetNumberField(TEXT("bedroom_right"),RightLeaf);
        }
    }
    State->SetNumberField(TEXT("shutters_closed"),Day.ClosedShutters.Num());
    State->SetNumberField(TEXT("shutters_open"),OpenCount);
    State->SetNumberField(TEXT("shutters_shut"),ShutCount);
    State->SetNumberField(TEXT("oak_yaw"),Parts.FindChecked(TEXT("OakDoor"))->GetRelativeRotation().Yaw);
    State->SetBoolField(TEXT("lamp_lit"),Day.Home.Lit);
    State->SetNumberField(TEXT("lamp_open"),Day.Home.Lamp);
    State->SetNumberField(TEXT("tin_lid"),Day.Home.Lid);
    State->SetNumberField(TEXT("brush_age"),Day.Home.BrushAge);
    State->SetBoolField(TEXT("petal_visible"),Parts.FindChecked(TEXT("PetalLeft"))->IsVisible());
    State->SetNumberField(TEXT("petal_z"),Parts.FindChecked(TEXT("PetalLeft"))->GetRelativeLocation().Z);
    State->SetBoolField(TEXT("on_bench"),Day.Home.Sitting);
    State->SetNumberField(TEXT("bench_blend"),Day.Home.Seat);
    State->SetBoolField(TEXT("at_supper"),Dinner.Seated);
    State->SetNumberField(TEXT("chair_blend"),Dinner.Blend);
    State->SetNumberField(TEXT("supper_seconds"),Dinner.Elapsed);
    State->SetStringField(TEXT("soup"),!Dinner.Served()?TEXT("none"):Dinner.FromGarden()?TEXT("garden"):TEXT("onion"));
    State->SetBoolField(TEXT("crust"),Parts.FindChecked(TEXT("SupperCrust"))->IsVisible());
    State->SetBoolField(TEXT("pin"),Parts.FindChecked(TEXT("SewingPin"))->IsVisible());
    State->SetBoolField(TEXT("two_bowls"),Parts.FindChecked(TEXT("Broth0"))->IsVisible()&&Parts.FindChecked(TEXT("Broth1"))->IsVisible());
    State->SetBoolField(TEXT("roots"),Parts.FindChecked(TEXT("Roots0"))->IsVisible()&&Parts.FindChecked(TEXT("Roots1"))->IsVisible());
    State->SetNumberField(TEXT("view_height"),Eye->GetComponentLocation().Z);
    const auto& Meal=Day.Meal;
    State->SetStringField(TEXT("lunch"),Meal.Ready()?TEXT("window"):Meal.Packed()?TEXT("packed"):
        Meal.Open()?TEXT("open"):Meal.Eating()?TEXT("eating"):TEXT("finished"));
    State->SetNumberField(TEXT("meals"),Meal.Meals);
    State->SetNumberField(TEXT("bite_time"),Meal.Elapsed);
    State->SetBoolField(TEXT("seeds_pending"),Day.Memory.Pending());
    State->SetBoolField(TEXT("seeds_ready"),Day.Memory.Ready());
    State->SetBoolField(TEXT("seeds_kept"),Day.Memory.Kept());
    State->SetBoolField(TEXT("seed_bag"),Parts.FindChecked(TEXT("WindowSeeds"))->IsVisible());
    State->SetNumberField(TEXT("head_yaw"),Parts.FindChecked(TEXT("Head"))->GetRelativeRotation().Yaw);
    State->SetBoolField(TEXT("parcel"),Parts.FindChecked(TEXT("LunchWindow"))->IsVisible());
    State->SetBoolField(TEXT("lifted"),Parts.FindChecked(TEXT("LunchCarry"))->IsVisible());
    State->SetBoolField(TEXT("linen"),Parts.FindChecked(TEXT("LunchCloth"))->IsVisible());
    State->SetBoolField(TEXT("bread"),Parts.FindChecked(TEXT("LunchBread"))->IsVisible());
    State->SetBoolField(TEXT("cheese"),Parts.FindChecked(TEXT("LunchCheese"))->IsVisible());
    State->SetBoolField(TEXT("show_can"),Parts.FindChecked(TEXT("Can"))->IsVisible());
    State->SetBoolField(TEXT("covered"),Parts.FindChecked(TEXT("Cover"))->IsVisible());
    State->SetBoolField(TEXT("rack_hay"),Parts.FindChecked(TEXT("RackHay"))->IsVisible());
    State->SetBoolField(TEXT("folded"),Parts.FindChecked(TEXT("Fold"))->IsVisible());
    State->SetBoolField(TEXT("carry_hay"),Parts.FindChecked(TEXT("CarryHay"))->IsVisible());
    const bool CarryWool=Parts.FindChecked(TEXT("CarryWool"))->IsVisible();
    State->SetBoolField(TEXT("carry_wool"),CarryWool);
    State->SetNumberField(TEXT("shelf_thickness"),Parts.FindChecked(TEXT("Fold"))->GetRelativeScale3D().Z);
    State->SetNumberField(TEXT("wool_across"),CarryWool?LastFoldBend.Across:0.);
    State->SetNumberField(TEXT("wool_along"),CarryWool?LastFoldBend.Along:0.);
    State->SetNumberField(TEXT("butterflies"),Butterflies);
    State->SetNumberField(TEXT("fireflies"),Fireflies);
    State->SetNumberField(TEXT("plants"),Day.Plants);
    State->SetStringField(TEXT("hint"),Day.CurrentHint());
    State->SetNumberField(TEXT("distance"),Walked);
    State->SetNumberField(TEXT("x"),Position.X);
    State->SetNumberField(TEXT("y"),Position.Y);
    State->SetNumberField(TEXT("z"),Position.Z);
    State->SetNumberField(TEXT("heading"),Heading);
    State->SetNumberField(TEXT("pitch"),Tilt);
    State->SetNumberField(TEXT("elapsed"),Elapsed);
    State->SetNumberField(TEXT("peak_gib"),FPlatformMemory::GetStats().PeakUsedPhysical/1073741824.);
    if(GetWorld()->GetGameViewport() && GetWorld()->GetGameViewport()->Viewport)
    {
        FIntPoint Size=GetWorld()->GetGameViewport()->Viewport->GetSizeXY();
        State->SetStringField(TEXT("resolution"),FString::Printf(TEXT("%dx%d"),Size.X,Size.Y));
    }
    if(FrameMs.Num()>0)
    {
        TArray<float> Sorted=FrameMs;
        Sorted.Sort();
        State->SetNumberField(TEXT("p50_ms"),Sorted[Sorted.Num()/2]);
        State->SetNumberField(TEXT("p95_ms"),Sorted[int(Sorted.Num()*.95)]);
        State->SetNumberField(TEXT("worst_ms"),Sorted.Last());
        State->SetNumberField(TEXT("frames"),Sorted.Num());
        State->SetNumberField(TEXT("hitches"),Sorted.FilterByPredicate([](float F){return F>50;}).Num());
    }
    State->SetNumberField(TEXT("clock"),Day.Hour);
    State->SetNumberField(TEXT("rate"),Prefs.Rate);
    State->SetNumberField(TEXT("active_rate"),RoadTrial||PortableTrial||Menu>=0||Sketch||Day.PackOpen||Day.KitchenOpen?0.:Day.ClockRate(Prefs.Rate));
    State->SetNumberField(TEXT("preview"),Prefs.Preview);
    State->SetNumberField(TEXT("stamina"),Day.Breath);
    State->SetNumberField(TEXT("drain"),Prefs.Drain);
    State->SetNumberField(TEXT("recovery"),Prefs.Recovery);
    State->SetNumberField(TEXT("pace"),Prefs.Walk);
    State->SetNumberField(TEXT("run_pace"),Prefs.Run);
    State->SetNumberField(TEXT("sprint_pace"),Prefs.Sprint);
    State->SetNumberField(TEXT("survey_z"),SurveyEye.Z);
    State->SetNumberField(TEXT("fill_time"),Prefs.Fill);
    State->SetNumberField(TEXT("pick_time"),Prefs.Pick);
    State->SetNumberField(TEXT("volume"),Prefs.Volume);
    State->SetNumberField(TEXT("interval"),Prefs.Interval);
    State->SetNumberField(TEXT("songs"),Day.Songs);
    State->SetNumberField(TEXT("song_left"),Day.SongTime);
    State->SetNumberField(TEXT("clock_seconds"),Day.Time);
    State->SetNumberField(TEXT("invites"),Day.Invites);
    State->SetNumberField(TEXT("seatings"),Day.Seatings);
    State->SetNumberField(TEXT("crossings"),Day.Crossings);
    State->SetNumberField(TEXT("bowl_a"),Day.Bowls[0]);
    State->SetNumberField(TEXT("bowl_b"),Day.Bowls[1]);
    State->SetNumberField(TEXT("water"),Day.Fills);
    State->SetNumberField(TEXT("berries"),Day.Harvests);
    State->SetNumberField(TEXT("fill_level"),Day.CanWater);
    State->SetNumberField(TEXT("depth"),Map.Depth(Farm::XY(Position)));
    const auto& Crossing=Day.Stream;
    const auto RouteKey=Farm::River::RouteAt(Day.Feet.At);
    State->SetStringField(TEXT("river_route"),UTF8_TO_TCHAR(RouteKey.c_str()));
    State->SetStringField(TEXT("river_reject"),UTF8_TO_TCHAR(Farm::River::Reason(Crossing.Last)));
    State->SetBoolField(TEXT("river_flight"),Crossing.Plan.Active);
    State->SetNumberField(TEXT("river_segments"),Crossing.Accepted);
    State->SetNumberField(TEXT("river_span"),2*Farm::River::HalfWidth);
    State->SetNumberField(TEXT("river_airtime"),Crossing.Airtime);
    State->SetNumberField(TEXT("river_landing_depth"),Crossing.LandingDepth);
    State->SetNumberField(TEXT("stray_x"),Day.Animal.X);
    State->SetNumberField(TEXT("stray_y"),Day.Animal.Y);
    State->SetNumberField(TEXT("woman_x"),Day.Woman.X);
    State->SetNumberField(TEXT("woman_y"),Day.Woman.Y);
    State->SetNumberField(TEXT("acknowledged_s"),Day.Acknowledged);
    State->SetNumberField(TEXT("seated_s"),Day.SeatedAt);
    State->SetNumberField(TEXT("target"),Farm::InteractionId(Day.Looking));
    const auto Offer=Day.Offer();
    State->SetBoolField(TEXT("offer_ready"),Offer.Available);
    State->SetStringField(TEXT("offer_verb"),UTF8_TO_TCHAR(Offer.Verb));
    State->SetNumberField(TEXT("doing"),Farm::InteractionId(Day.Doing));
    State->SetNumberField(TEXT("assistant"),Prefs.Assist);
    State->SetNumberField(TEXT("menu"),Menu);
    State->SetNumberField(TEXT("stance"),Day.Stance);
    State->SetNumberField(TEXT("jump"),Day.Jump);
    State->SetBoolField(TEXT("grounded"),!Day.Feet.Airborne&&!Day.Loft.Active());
    State->SetNumberField(TEXT("footing_z"),Day.Feet.Floor.Z);
    State->SetNumberField(TEXT("foot_region"),Day.Feet.Floor.Region);
    State->SetNumberField(TEXT("foot_material"),Day.Feet.Floor.Material);
    State->SetNumberField(TEXT("foot_phase"),Day.Feet.Phase);
    State->SetNumberField(TEXT("takeoffs"),Day.StepsTaken.Takeoffs);
    State->SetNumberField(TEXT("landings"),Day.StepsTaken.Landings);
    State->SetNumberField(TEXT("strides"),Day.StepsTaken.Strides);
    State->SetNumberField(TEXT("foot_sounds"),Day.StepsTaken.Queued);
    State->SetNumberField(TEXT("hit_material"),Day.StepsTaken.HitMaterial);
    State->SetNumberField(TEXT("hit_x"),Day.StepsTaken.Hit.X);
    State->SetNumberField(TEXT("hit_y"),Day.StepsTaken.Hit.Y);
    State->SetNumberField(TEXT("hit_time"),Day.StepsTaken.HitTime);
    CanopyDetail.Record(*State);
    State->SetNumberField(TEXT("seed"),Map.Seed);
    State->SetNumberField(TEXT("blocked"),Blocked);
    State->SetNumberField(TEXT("audio_sources"),Sounds.Num());
    State->SetNumberField(TEXT("river_level"),RiverLevel);
    ObservePlaceAudio(*State);
    State->SetNumberField(TEXT("river_drift"),Parts.FindChecked(TEXT("RiverDriftA"))->GetRelativeLocation().X);
    // Read the rendered components so a working clock alone cannot pass
    // the motion and pause checks.
    State->SetNumberField(TEXT("sun_power"),Sun->Intensity);
    State->SetNumberField(TEXT("sky_sample"),SkySample);
    if(!TestDir.IsEmpty()){
        State->SetNumberField(TEXT("valley_exposure"),RainExposure());
        State->SetNumberField(TEXT("rain_near"),RainNear);
        State->SetNumberField(TEXT("rain_far"),RainFar);
        State->SetNumberField(TEXT("rain_clipped"),RainClipped);
        State->SetNumberField(TEXT("rain_meshes"),RainMesh?1:0);
        State->SetBoolField(TEXT("rain_visible"),RainMesh && RainMesh->IsVisible());
        State->SetNumberField(TEXT("rain_motion"),RainMotion);
        State->SetNumberField(TEXT("rain_eye_error"),FVector::Dist(RainEye,Eye->GetComponentLocation()));
        State->SetNumberField(TEXT("sky_period"),SkyCache.RenderedPeriod());
        State->SetStringField(TEXT("sky_region"),UTF8_TO_TCHAR(SkyCache.RenderedRegion().c_str()));
        State->SetNumberField(TEXT("sky_refreshes"),SkyRefreshes);
        State->SetNumberField(TEXT("sky_veil"),SkyVeil);
        State->SetNumberField(TEXT("weather_ms"),LastSkyMs+LastRainMs);
        State->SetNumberField(TEXT("fog_density"),Fog->FogDensity);
    }
    State->SetNumberField(TEXT("lake_ripple"),Parts.FindChecked(TEXT("LakeCatspawA"))->GetRelativeLocation().X);
    State->SetNumberField(TEXT("stream_foam"),StreamLines->GetRelativeLocation().Y);
    State->SetNumberField(TEXT("oran_current"),Parts.FindChecked(TEXT("OranRunA"))->GetRelativeLocation().X);
    State->SetNumberField(TEXT("canvas_roll"),Parts.FindChecked(TEXT("AppleValance"))->GetRelativeRotation().Roll);
    auto AirPatch=[&](FName Name,const TCHAR* Key){
        auto* Mesh=Parts.FindRef(Name).Get();
        State->SetBoolField(Key,Mesh&&Mesh->IsVisible());
        if(Mesh)State->SetNumberField(FString(Key)+TEXT("_x"),Mesh->GetRelativeLocation().X);
    };
    AirPatch(TEXT("LakeMist"),TEXT("lake_mist"));
    AirPatch(TEXT("OranMist"),TEXT("oran_mist"));
    AirPatch(TEXT("LakePollen"),TEXT("lake_pollen"));
    State->SetBoolField(TEXT("inside"),Day.Inside);
    State->SetBoolField(TEXT("sprinting"),Day.Sprinting);
    State->SetBoolField(TEXT("exhausted"),Day.Exhausted);
    State->SetBoolField(TEXT("stamina_on"),Prefs.Stamina);
    State->SetBoolField(TEXT("notice"),Day.Notice);
    State->SetBoolField(TEXT("hud"),Prefs.HUD);
    State->SetBoolField(TEXT("energy_overlay"),Prefs.ShowEnergy);
    State->SetBoolField(TEXT("prompts"),Prefs.Prompt);
    State->SetBoolField(TEXT("highlight"),Prefs.Highlight);
    State->SetBoolField(TEXT("road_overlay"),Prefs.Road);
    State->SetBoolField(TEXT("navigation"),Prefs.Map);
    State->SetBoolField(TEXT("sketch"),Sketch);
    State->SetBoolField(TEXT("jog"),Day.Jog);
    State->SetBoolField(TEXT("carried"),Day.Find(1)>=0);
    const TCHAR* Women[]={TEXT("mending"),TEXT("glance"),TEXT("stitch"),TEXT("set_down"),TEXT("rising"),TEXT("walking"),TEXT("blocked"),TEXT("sitting"),TEXT("seated")};
    const TCHAR* Pets[]={TEXT("grazing"),TEXT("following"),TEXT("lost"),TEXT("waiting"),TEXT("settled"),TEXT("staying"),TEXT("roaming")};
    State->SetStringField(TEXT("woman"),Women[int(Day.WomanState)]);
    State->SetStringField(TEXT("sheep"),Pets[int(Day.Pet)]);
    State->SetStringField(TEXT("use_key"),Binding(TEXT("Use")));
    RecordNearby(*State);
    if(RoadTrial)RecordSettlement(*State);
    return State;
}

namespace
{
// Only explicit garden rehearsal marks inspect sections. Keep full scans out
// of normal snapshots, frame timing and the presentation path.
void ObserveGarden(const AWalker& Walker,FJsonObject& State)
{
    using namespace Farm;
    const auto& View=Walker.GardenView;
    const auto& Plot=Walker.Day.Plot;
    const auto& Pull=Walker.Day.Gesture;
    const bool Active=Pull.Kind==Handling::Harvest;
    const int Types=UE_ARRAY_COUNT(View.Crops);
    const int Count=3*View.Rows.Num()+3*Types+UE_ARRAY_COUNT(View.Crumbs)+1;
    State.SetNumberField(TEXT("garden_meshes"),View.IsComplete()?Count:0);
    State.SetNumberField(TEXT("garden_inline_bytes"),sizeof(View));
    State.SetNumberField(TEXT("garden_row_bytes"),View.AllocatedBytes());
    State.SetNumberField(TEXT("garden_selection_bytes"),sizeof(Walker.RootSelection)+sizeof(Walker.HarvestTypeIndex));
    State.SetNumberField(TEXT("parts_allocated_bytes"),Walker.Parts.GetAllocatedSize());
    State.SetNumberField(TEXT("parts_entries"),Walker.Parts.Num());
    State.SetNumberField(TEXT("pull_row"),Active?Pull.Index:-1);
    State.SetNumberField(TEXT("pull_section"),Active?Pull.Destination:-1);

    bool Soil=true,Beds=true;
    int Hidden=0,Row=-1,Section=-1;
    for(int I=0;I<Garden::Rows;++I){
        const auto& Mesh=View.Rows[I];
        const auto C=Plot.Beds[I];
        Beds&=Mesh.Sprouts->IsVisible()==(C==Crop::Dry||C==Crop::Wet);
        Beds&=Mesh.Roots->IsVisible()==(C==Crop::Ripe);
        Soil&=Mesh.Soil->IsVisible();
        for(int J=0;J<2*Garden::Columns;++J){
            const bool Wet=J/2<Plot.WetCount(I);
            Soil&=Mesh.Soil->IsMeshSectionVisible(J)==(J%2?Wet:!Wet);
            if(!Mesh.Roots->IsMeshSectionVisible(J)){++Hidden;Row=I;Section=J;}
        }
    }
    State.SetBoolField(TEXT("correct_beds"),Beds);
    State.SetBoolField(TEXT("correct_soil"),Soil);
    State.SetNumberField(TEXT("hidden_roots"),Hidden);
    State.SetNumberField(TEXT("hidden_row"),Row);
    State.SetNumberField(TEXT("hidden_section"),Section);

    const int Type=Active?Pull.Index%Types:Walker.HarvestTypeIndex;
    State.SetBoolField(TEXT("stem_matches"),Walker.HarvestTypeIndex==Type&&
        Walker.Parts.FindChecked(TEXT("HarvestStem")).Get()==View.Crops[Type].Stem.Get());
    int Bulb=-1,Stem=-1,Crumbs=0;
    for(int I=0;I<Types;++I){
        if(View.Crops[I].Bulb->IsVisible())Bulb=Bulb==-1?I:-2;
        if(View.Crops[I].Stem->IsVisible())Stem=Stem==-1?I:-2;
    }
    for(const auto& Crumb:View.Crumbs)if(Crumb->IsVisible())++Crumbs;
    State.SetNumberField(TEXT("visible_crumbs"),Crumbs);
    State.SetNumberField(TEXT("held_bulb"),Bulb);
    State.SetNumberField(TEXT("held_stem"),Stem);
    State.SetBoolField(TEXT("trug_visible"),View.Basket->IsVisible());
}
}

// Development packages accept a local input script. All controls enter through
// the player's normal InputKey path. Never poll or modify a personal save.
void AWalker::Rehearse(AHands* Hands)
{
    const auto writeState=[this](const FString& label)
    {
        FString text;
        auto state=Snapshot();
        if(label.StartsWith(TEXT("gb_")))ObserveGarden(*this,*state);
        FJsonSerializer::Serialize(state,TJsonWriterFactory<>::Create(&text));
        FFileHelper::SaveStringToFile(text,*(TestDir/(label+TEXT(".json"))),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    };
    // Rehearse runs before Play. The restore-tick screenshot has just gone
    // through the first full presentation. Read it before any more input.
    if(!RestoredShot.IsEmpty())
    {
        writeState(RestoredShot);
        RestoredShot.Reset();
    }
    const double Now=FPlatformTime::Seconds();
    if(LastFrame>0 && !WaitingForFrame && Elapsed>.35){
        const double Ms=1000.*(Now-LastFrame);
        FrameMs.Add(Ms);
        if(Ms>50.)UE_LOG(LogTemp,Display,
            TEXT("Long frame %.2f ms at %.2f s (%.0f,%.0f) play %.2f present %.2f remaining %.2f"),
            Ms,Elapsed,Position.X,Position.Y,LastPlayMs,LastPresentMs,Ms-LastPlayMs-LastPresentMs);
    }
    LastFrame=Now;
    if(RoadTrial)SettlementInput(ERoadEvent::Frame,Now);
    if(Wait>0 || FScreenshotRequest::IsScreenshotRequested())return;
    WaitingForFrame=false;
    bool trialRestore=false;
    while(NextCommand<Commands.Num())
    {
        TArray<FString> Words;
        Commands[NextCommand++].ParseIntoArrayWS(Words);
        if(Words.IsEmpty())continue;
        if(Words[0]==TEXT("exit")){FPlatformMisc::RequestExit(false);return;}
        if(Words.Num()<2)continue;
        const FString& Op=Words[0]; const FString& Arg=Words[1];
        auto Num=[&](int I){return Words.IsValidIndex(I)?FCString::Atod(*Words[I]):0.;};
        // Render only this game's master mix, offline, in fixed-tick film runs.
        // Neither the filename nor the destination comes from the script.
        if(Op==TEXT("mix")&&!TestDir.IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("DeterministicAudio"))){
            if(Arg==TEXT("begin"))
                UAudioMixerBlueprintLibrary::StartRecordingOutput(this,30.f);
            else if(Arg==TEXT("end"))
                UAudioMixerBlueprintLibrary::StopRecordingOutputToAnyPath(
                    this,EAudioRecordingExportType::WavFile,TEXT("sync"),TestDir);
            continue;
        }
        if(Op==TEXT("pointer")){
            int W,H; Hands->GetViewportSize(W,H);
            if(Hands->Down(EKeys::LeftMouseButton))Hands->UpAt={W*Num(1),H*Num(2)};
            else Hands->DownAt={W*Num(1),H*Num(2)};
            return;
        }
        if(Op==TEXT("deactivate")){Hands->LostWindow=true; Hands->Held.Reset();Hands->ClearPointer();return;}
        auto Mouse=[&](double Yaw,double Pitch){
            TGuardValue<bool> Aiming(Hands->ScriptLook,true);
            Hands->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX,IE_Axis,float(FMath::FindDeltaAngleDegrees(Heading,Yaw)/Prefs.Sensitivity),1));
            Hands->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseY,IE_Axis,float((Pitch-Tilt)/(Prefs.Sensitivity*(Prefs.Invert?-1:1))),1));
        };
        if(Op==TEXT("look")){Mouse(Num(1),Num(2));return;}
        if(Op==TEXT("aim")){
            FRotator View=(FVector(Num(1),Num(2),Num(3))-Position-FVector(0,0,Day.Stance)).Rotation();
            Mouse(View.Yaw,View.Pitch);return;
        }
        if(Op==TEXT("survey")){
            SurveyEye=FVector(Num(1),Num(2),Num(3));
            if(SurveyEye.Z<=0.)Eye->SetRelativeLocation(FVector(0,0,Day.Stance));
            return;
        }
        if(Op==TEXT("settlement") || Op==TEXT("phase") || Op==TEXT("trial")){
            if(!PortableTrial)
            {
                SettlementCommand(Words,Now);
                trialRestore=RoadTrial && Op==TEXT("trial") && Arg==TEXT("restore");
            }
            continue;
        }
        if(Op==TEXT("portable") && !RoadTrial && Words.Num()==2 && !TestDir.IsEmpty() && !PlaceTrial && !NearScene &&
           FParse::Param(FCommandLine::Get(),TEXT("Rehearsal"))){
            Farm::Portable::Command(*this,*Hands,Arg);
            return;
        }
        if(Op==TEXT("nearby") && !RoadTrial && !PortableTrial && !PlaceTrial && FParse::Param(FCommandLine::Get(),TEXT("Rehearsal"))){
            ConfigureNearby(Arg);
            return;
        }
        if(Op==TEXT("places") && !RoadTrial && !PortableTrial && !NearScene && FParse::Param(FCommandLine::Get(),TEXT("Rehearsal"))){
            Farm::Places::ConfigureTrial(*this,Words);
            return;
        }
        // Rehearsals can land on a precise second within the next world hour.
        // Use the ordinary clock, never a weather override or a second timer.
        if(Op==TEXT("world_second") && Words.Num()==2 && !TestDir.IsEmpty() &&
           FParse::Param(FCommandLine::Get(),TEXT("Rehearsal")) && !PortableTrial && !RoadTrial &&
           !PlaceTrial && !NearScene && Menu<0 && !Sketch && !Day.PackOpen && !Day.KitchenOpen && Prefs.Rate==0){
            const double Hour=Num(1)/3600.;
            if(Hour>=Day.Hour && Hour<=Day.Hour+1.){
                Day.AdvanceTo(Hour);
                RefreshForecast();
            }
            return;
        }
        if(Op==TEXT("fixture")){
            // Explicit, isolated test starts only. Route runs use the input driver below.
            Position=Farm::Valley::At({Num(1),Num(2)});
            Day.SetFooting(Farm::XY(Position));
            Day.Inside=Farm::Valley::Indoors(Farm::XY(Position));return;
        }
        if(Op==TEXT("go")){
            FVector To=FVector(Num(1),Num(2),Position.Z)-Position;
            double Gap=To.Size();
            if(Gap<BestDistance-1){Stalled=Elapsed;BestDistance=Gap;}
            if(Gap<FMath::Max(Num(3),10.)||Elapsed-Stalled>1.8){
                if(Elapsed-Stalled>1.8){
                    UE_LOG(LogTemp,Warning,TEXT("BLOCKED at %.0f %.0f toward %.0f %.0f"),Position.X,Position.Y,Num(1),Num(2));
                    ++Blocked;
                }
                BestDistance=1.e10;
                if(RoadTrial)SettlementInput(ERoadEvent::Release,FPlatformTime::Seconds());
                Hands->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Released,0));
                return;
            }
            Mouse(To.Rotation().Yaw,-10);
            if(!Hands->Down(EKeys::W)){
                if(RoadTrial)SettlementInput(ERoadEvent::Press,FPlatformTime::Seconds());
                Hands->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W,IE_Pressed,1));
            }
            --NextCommand;return;
        }
        if(Op==TEXT("wait")){Wait=FCString::Atod(*Arg);return;}
        if(Op==TEXT("shot")||Op==TEXT("record"))
        {
            if(trialRestore && Op==TEXT("shot"))RestoredShot=Arg;
            else writeState(Arg);
            FrameMs.Reset();
            if(Op==TEXT("shot")){
                if(RoadTrial)SettlementInput(ERoadEvent::Shot,Now);
                FScreenshotRequest::RequestScreenshot(TestDir/(Arg+TEXT(".png")),false,false);
                WaitingForFrame=true;
                return;
            }
        }
        if(Op==TEXT("down")||Op==TEXT("up")||Op==TEXT("axis"))
        {
            FKey K{FName(*Arg)};
            const bool Axis=Op==TEXT("axis");
            Hands->InputKey(FInputKeyEventArgs::CreateSimulated(K, Axis?IE_Axis:(Op==TEXT("up")?IE_Released:IE_Pressed),
                Axis && Words.Num()>2 ? FCString::Atof(*Words[2]) : float(Op!=TEXT("up")),Axis?1:-1));
        }
    }
}
