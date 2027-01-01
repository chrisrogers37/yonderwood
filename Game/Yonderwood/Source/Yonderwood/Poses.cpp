#include "Evening.h"
#include "CrankGrip.h"
#include "HandContact.h"
#include "EttaFrame.h"
#include "LoftWindow.h"
#include "FergusFrame.h"
#include "PotterFrame.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "ProceduralMeshComponent.h"
using namespace Farm;

void AWalker::Present(float Dt)
{
    auto& D=Day;
    // Refresh distant beds once after binding, reset or a due dawn.
    if(!GardenReady||D.RefreshBeds||(XY(Position)-Valley::Plant(Garden::Rows/2,Garden::Columns/2)).SizeSquared()<Sq(2400.)){
        ShowGarden();
        D.RefreshBeds=false;
        ++D.GardenUpdates;
    }
    ShowLantern();
    ShowWorkbox();
    ShowLavender();
    ShowSpinner();
    ShowBell();
    ShowStones();

    ShowHollow();
    ShowShelf();
    ShowPotter(PotterCues());
    ShowMillWheel();
    ShowRiver();
    ShowFergus(FergusCues());
    auto Piece=[&](FName N){return Parts.FindChecked(N).Get();};
    const double T=D.Time;
    const bool Paused=Sketch||Menu>=0||D.PackOpen||D.KitchenOpen;
    UpdateAudio(Paused?0:Dt);
    ShowEtta(EttaCues(),Dt,Paused);
    Piece(TEXT("Flame"))->SetRelativeScale3D({1.,1.,.94+.14*FMath::Sin(T*10)+.07*FMath::Cos(T*16)});
    PoseSheep(Paused?0:Dt);
    const bool PuttingBack=SoftCarry::Returning(T,D.WoolReturnedAt);
    const bool Bundle=PuttingBack||(D.Ewe.Holding!=Supply::None&&!(D.Ewe.Holding==Supply::Blanket&&D.Inspect>0)&&
        (D.Touch<=0||(D.Ewe.Holding==Supply::Blanket&&(D.Touch<.47||D.Time-D.WoolTakenAt<.85))));
    Piece(TEXT("Fruit"))->SetVisibility(D.Jam.Ripe());
    const bool BowlHeld=D.Find(1)>=0||D.Gesture.Bowl();
    const double Touch=FMath::Sin(UE_PI*FMath::Clamp(D.Touch/.85,0.,1.));
    const bool Produce=!D.Gesture.Busy()&&D.InspectedCrop()>=0&&!BowlHeld&&D.Touch<=0;
    // A full garden can normally sits in the right hand. Stow it for the
    // pail, but let a deliberate scoop, garden pour or inspection take over.
    const bool BucketInHand=D.PailHome>=0||D.Bucket.Busy(T);
    const bool DefaultCan=D.Preview==Pocket::None&&!D.Inside&&
        ((!BucketInHand&&D.Plot.Pours)||D.Inspect>0||D.Doing==Aim::Lake||D.Lift>0||D.CanDip>0||D.Pour>0);
    const bool ShowCan=!D.Gesture.Busy()&&!D.Home.Resting()&&!InspectGift()&&!D.Meal.InHands()&&!Bundle&&!BowlHeld&&
        D.Touch<=0&&(DefaultCan||(D.Preview==Pocket::Water&&D.Inspect>0));
    const bool Fruit=!D.Gesture.Busy()&&D.Jam.Holding()&&D.Showing(Pocket::Berries)&&!BowlHeld&&D.Touch<=0;
    const double Bobbing=D.StepsTaken.Carry(D.Feet);
    auto* Can=Piece(TEXT("Can"));
    ShowCanMotion(ShowCan,Bobbing);
    ShowBasket(Produce,Bobbing);
    Piece(TEXT("Basket"))->SetVisibility(Fruit&&!Produce);
    Piece(TEXT("Basket"))->SetRelativeLocation({54,-18,-13.+Bobbing});
    auto* Pelvis=Piece(TEXT("Pelvis"));
    Pelvis->SetRelativeLocationAndRotation({0,0,D.Stance-73},FRotator(0,Heading,0));
    const auto& Cam=Eye->GetComponentTransform();
    HandPose& Left=Poses[0];
    HandPose& Right=Poses[1];
    Left={};
    Right={};
    if(!BowlHeld&&!D.Gesture.Busy()){
        if(Produce||Fruit){
            auto* Carrier=Produce?GardenView.Basket.Get():Piece(TEXT("Basket"));
            Left={Grip::Basket,Carrier->GetRelativeLocation()+
                (Produce?FVector(-5.3,-10.2,-.26):FVector(-4.9,-9.,-4.)),FRotator(0,6.,0)};
        }
        if(Bundle){
            bool Hay=D.Ewe.Holding==Supply::Hay;
            auto* Item=Piece(Hay?TEXT("CarryHay"):TEXT("CarryWool"));
            if(Hay)Right={Grip::Hay,Item->GetRelativeLocation()+FVector(-4.5,4.05,1.),FRotator(0,-6.,0)};
            else{
                const double Remaining=PuttingBack?SoftCarry::ReturnTouch(T,D.WoolReturnedAt):D.Touch;
                const double Arrive=BlanketFold::Reach(Remaining);
                const double Hold=Ease(.55,.09,Remaining);
                const auto Fold=Item->GetRelativeTransform();
                for(int I=0;I<2;++I){
                    const double Side=I?1.:-1.;
                    // Plant the upturned palm under the load. Only the cloth between
                    // and beyond the hands is free to sag or trail a step.
                    const FVector Support=Fold.TransformPosition({Side*D.WoolSide*BlanketFold::SupportX,BlanketFold::SupportY,0.})*FoldProjection;
                    const FVector Normal=Fold.GetUnitAxis(EAxis::Z);
                    const FVector Start(36.,Side*23.,-48.);
                    const FVector Pad=FMath::Lerp(Start,Support-1.65*Normal,Arrive);
                    Poses[I]={Grip::Cloth,Pad,
                        FRotator(2.+FoldMotion.Sway*1.5,-Side*17.,Side*(36.+8.*Hold)),Hold,.32*Hold};
                }
            }
        }else if(D.StrokeLeft>0){
            StrokeSheep(Paused?0.:Dt);
        }else if(D.Touch>0.&&D.Road.Last==Aim::Well&&D.Road.Gesture<.95){
            // Approach from the player's side of the drum. Follow the
            // rotating pin until the fingers open, then let the wheel run.
            const double Age=D.Road.Gesture;
            const auto& Shaft=Piece(TEXT("TownCrank"))->GetComponentTransform();
            const FVector Pin=Shaft.TransformPosition({129.,0.,-37.});
            const FVector Local=Cam.InverseTransformPosition(Pin);
            const FVector Axis=Cam.InverseTransformVectorNoScale(Shaft.GetUnitAxis(EAxis::X));
            const auto G=CrankGrip::Solve(Age,D.Road.FromPositiveY,Local,Axis);
            if(G.Reach>.001){
                Right=OnHandle({G.Palm,G.Forward,G.Back},G.Curl,G.Load);
            }
        }else if(Touch>.02||D.Reach>.07){
            bool Picking=Touch<=.02;
            double Progress=Picking?D.Reach:Touch;
            FVector Target=Picking?Valley::At(Map.Berry,88.):D.TouchPoint;
            FVector Contact=Cam.InverseTransformPosition(Target).GetClampedToMaxSize(72.);
            // A quick turn mid-reach tucks the hand down rather than
            // swinging the sleeve across the camera.
            if(Contact.X>12){
                Contact.Y=FMath::Clamp(Contact.Y,-19.,41.);
                Contact.Z=FMath::Clamp(Contact.Z,-26.,14.);
                Contact.X=FMath::Clamp(Contact.X,45.,68.);
                FVector End=Contact+FVector(-8.,4.,Picking?2.:4.6);
                // Sweep past the tips instead of poking the centre of the sprig.
                if(!Picking&&D.Home.BrushAge<.86)
                    End+=FVector(0.,FMath::Clamp(38.*(.4-D.Home.BrushAge),-8.,8.),-2.);
                if(!Picking&&D.Yard.Gesture<.86){
                    const double Age=D.Yard.Gesture;
                    // Follow the rope down or trace the wheel's edge. Release
                    // the pebble quickly so the splash remains in view.
                    if(D.Yard.Last==Aim::Bell)
                        End+=FVector(-2.,2.,-14.*Ease(.18,.39,Age)*(1.-Ease(.45,.7,Age)));
                    if(D.Yard.Last==Aim::Spinner)
                        End+=FVector(0.,15.*(1.-2.*Ease(.16,.47,Age)),-4.);
                    if(D.Yard.Last==Aim::Stone){
                        End+=FVector(5.,-6.,-2.);
                        Progress=FMath::Sin(UE_PI*Ease(0.,.55,Age));
                    }
                    if(D.Yard.Last==Aim::Badge)
                        End+=FVector(0.,12.*(1.-2.*Ease(.2,.67,Age)),0.);
                }
                if(!Picking&&D.Road.Gesture<.86){
                    const double Age=D.Road.Gesture;
                    const double Pull=Ease(.18,.48,Age)*(1.-Ease(.48,.77,Age));
                    switch(D.Road.Last){
                    case Aim::Rustle: End+=FVector(0.,-3.,4.-9.*Pull);break;
                    case Aim::Chimes: End+=FVector(0.,11.-23.*Ease(.18,.51,Age),-4.);break;
                    case Aim::Scales: End+=FVector(-1.,1.,2.-9.*Pull);break;
                    case Aim::Boat:
                        End+=FVector(11.*Ease(.1,.35,Age),-5.,-4.4);
                        Progress=FMath::Sin(UE_PI*Ease(0.,.58,Age));
                        break;
                    default:break;
                    }
                }
                FVector Palm=FMath::Lerp(FVector(37,27,-34),End,Progress);
                Right={Picking?Grip::Pick:Grip::Reach,Palm,
                    FRotator(4.-13.*Progress,-39+20.*Progress,-7.*Progress)};
            }
        }else if(ShowCan){
            auto Handle=Can->GetRelativeTransform();
            const auto Hold=HandleGrip::Upright(Handle.TransformPosition({-4.,19.,12.}),
                                                 Handle.GetUnitAxis(EAxis::Z));
            Right=OnHandle(Hold,1.,.65*D.CanWater+.25*D.CanDip,HandleFingers::Profile::Upright);
        }
    }
    ShowLunch(Bobbing);
    ShowErrand();
    ShowHerbBunch(Bobbing);
    const bool Free=D.Inspect>0&&!Bundle&&!BowlHeld&&!D.Meal.InHands()&&D.Touch<=0&&D.Doing==Aim::None;
    const bool SeedBag=Free&&D.Preview==Pocket::Seeds&&D.Memory.Kept();
    const bool JamJar=Free&&D.Preview==Pocket::Jam&&D.Jam.Packed();
    Piece(TEXT("CarrySeeds"))->SetVisibility(SeedBag);
    Piece(TEXT("CarryJam"))->SetVisibility(JamJar);
    if(SeedBag||JamJar){
        auto* Small=Piece(SeedBag?TEXT("CarrySeeds"):TEXT("CarryJam"));
        const FVector Palm(51,-10,-15+Bobbing);
        const double Radius=SeedBag?8.:11.5;
        Small->SetRelativeLocationAndRotation(Palm-FVector(0,0,Radius),FRotator(0,SeedBag?182:8,0));
        for(int I=0;I<2;++I)
            Poses[I]={Grip::Bowl,Palm+FVector(-4.9,(2*I-1)*(Radius+1.),1.),FRotator::ZeroRotator};
    }
    ShowSupper();
    ShowHousehold(Bobbing);
    ShowHarvest(Bobbing);
    ShowCooking();
    ShowBucketMotion(BucketInHand&&!ShowCan&&!BowlHeld&&!D.Gesture.Busy()&&
        !D.Home.Resting()&&!D.Dinner.Seated&&D.Dinner.Blend<=0&&
        Right.Style==Grip::Empty&&Left.Style==Grip::Empty);
    ShowHouseHands();
    if(RoadTrial)PoseSettlement();
    PlaceArms();
    if(Right.Style!=Grip::Stroke)ReleaseWool();
}

// Both grips are sampled in the eye frame after the camera has been set.
// The rails and the hinge move relative to the wrist throughout the action.
void AWalker::ShowHouseHands()
{
    const auto& D=Day;
    const auto& View=Eye->GetComponentTransform();
    if(D.Loft.Active()){
        for(int I=0;I<2;++I){
            auto& Pose=Poses[I];
            Pose={};
            const auto G=D.Loft.Hand(D.Time,I);
            if(G.Reach<=.002)continue;
            const double Side=I?1.:-1.;
            const FVector Bar(-355.-Side*18.,-2627.+4.75*G.Rung,41.+28.*G.Rung);
            const FVector GripAt=View.InverseTransformPosition(Bar);
            // Hands approach from below. Aim the grip along the timber,
            // with mirrored fingers around the same horizontal axis.
            const auto Axis=View.InverseTransformVectorNoScale(FVector::ForwardVector);
            const auto Hold=HandleGrip::Solve(GripAt,Axis,Side);
            Pose=OnHandle(Hold,G.Grip,.7*G.Grip,HandleFingers::Profile::Rung);
            Pose.At=FMath::Lerp(FVector(34.,Side*24.,-46.),Hold.Palm,G.Reach);
        }
        return;
    }
    const double Age=D.Time-D.ShutterStart;
    if(D.ShutterIndex<0||Age<0.||Age>=.91||D.Gesture.Busy()||D.Inspect>0.||
       D.Touch>0.||D.PailHome>=0||D.Find(1)>=0||D.Meal.InHands())return;
    const auto& Win=LoftWindow::Windows[D.ShutterIndex];
    const FVector Target=View.InverseTransformPosition(Win.Center);
    if(Target.X<15.||Target.Size()>205.)return;
    const double Reach=Ease(0.,.21,Age)*(1.-Ease(.62,.91,Age))*
        Ease(.55,.88,Target.GetSafeNormal().X)*Ease(205.,175.,Target.Size());
    if(Reach<=.01)return;
    for(int I=0;I<2;++I){
        const double Side=I?1.:-1.;
        auto* Leaf=Parts.FindChecked(LoftWindow::Leaf(D.ShutterIndex,int(Side))).Get();
        const FVector Edge=Leaf->GetComponentTransform().TransformPosition({-Side*(Win.Width-6.),6.,-5.});
        FVector Local=View.InverseTransformPosition(Edge);
        Local.Y=FMath::Clamp(Local.Y*.62,-35.,35.);
        Local.Z=FMath::Clamp(Local.Z*.58,-24.,14.);
        Local.X=FMath::Clamp(Local.X*.42,40.,65.);
        const FVector Palm=FMath::Lerp(FVector(32.,Side*28.,-39.),Local,Reach);
        Poses[I]={Grip::Reach,Palm,FRotator(-7.,-Side*9.,Side*18.),Reach,.28*Reach};
    }
}
