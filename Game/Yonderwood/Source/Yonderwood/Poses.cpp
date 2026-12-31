#include "Evening.h"
#include "EttaFrame.h"
#include "FergusFrame.h"
#include "PotterFrame.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
using namespace Farm;

void AWalker::Present(float Dt)
{
    auto& D=Day;
    ShowGarden();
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
    const bool Bundle=D.Ewe.Holding!=Supply::None&&D.Touch<=0;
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
    const double Bobbing=D.Moving?FMath::Sin(D.Travel*.058)*.9:0;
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
            auto* Carrier=Piece(Produce?TEXT("Produce"):TEXT("Basket"));
            Left={Grip::Basket,Carrier->GetRelativeLocation()+
                (Produce?FVector(-5.3,-10.2,-.26):FVector(-4.9,-9.,-4.)),FRotator(0,6.,0)};
        }
        if(Bundle){
            bool Hay=D.Ewe.Holding==Supply::Hay;
            auto* Item=Piece(Hay?TEXT("CarryHay"):TEXT("CarryWool"));
            Right={Hay?Grip::Hay:Grip::Cloth,Item->GetRelativeLocation()+
                (Hay?FVector(-4.5,4.05,1.):FVector(-8,12.8,1.2)),FRotator(0,-6.,0)};
        }else if(D.StrokeLeft>0){
            StrokeSheep(Paused?0.:Dt);
        }else if(Touch>.02||D.Reach>.07){
            bool Picking=Touch<=.02;
            double Progress=Picking?D.Reach:Touch;
            FVector Target=Picking?Valley::At(Map.Berry,88.):D.TouchPoint;
            if(!Picking && D.Road.Last==Aim::Well && D.Road.Gesture<.86){
                // Follow the actual moving grip in screen space from either
                // side. Let go before the pin passes the top of the drum.
                auto* Crank=Piece(TEXT("TownCrank"));
                Target=Crank->GetComponentTransform().TransformPosition(FVector(129,0,-37));
            }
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
                    case Aim::Well:
                        End+=FVector(-2.,-3.,-2.3);
                        Progress=Ease(0.,.30,Age)*(1.-Ease(.53,.80,Age));
                        break;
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
            Right={Grip::Handle,Handle.TransformPosition({-7.65,22.1,12}),Handle.Rotator(),
                1.,.65*D.CanWater+.25*D.CanDip};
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
    PlaceArms();
    if(Right.Style!=Grip::Stroke)ReleaseWool();
}
