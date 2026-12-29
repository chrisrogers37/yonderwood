#include "Evening.h"
#include "KitchenResponse.h"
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
    ShowBadge();
    ShowHollow();
    ShowShelf();
    ShowPotter();
    ShowMillWheel();
    ShowRiver();
    ShowFergus();
    auto Piece=[&](FName N){return Parts.FindChecked(N).Get();};
    const double T=D.Time;
    const bool Paused=Sketch||Menu>=0||D.PackOpen||D.KitchenOpen;
    UpdateAudio(Paused?0:Dt);
    // The walk to her seat advances independently of the player's view.
    const auto S=D.WomanState;
    double Stand=S<Stitch::Rise||S==Stitch::Seated?0:S==Stitch::Rise?Ease(0,1,D.Phase):S==Stitch::Sit?1-Ease(0,1,D.Phase):1;
    double Bob=S==Stitch::Walk?1.5*FMath::Sin(D.Stride*.11):0;
    double Yaw=S<Stitch::Walk?72:S>=Stitch::Sit?180:D.Segment==0?72:D.Segment==1?6:90;
    if(!Paused)Angle=D.Time<.1?Yaw:Angle+FMath::FindDeltaAngleDegrees(double(Angle),Yaw)*FMath::Min(1.,Dt*8.);
    auto* Gran=Piece(TEXT("Gran"));
    Gran->SetWorldLocationAndRotation(FVector(D.Woman,75+Stand*33+Bob),FRotator(0,Angle,0));
    Piece(TEXT("Skirt"))->SetVisibility(Stand>.36);
    Piece(TEXT("Skirt"))->SetRelativeScale3D({1,1,.61+.39*Stand});
    Piece(TEXT("Apron"))->SetVisibility(Stand<=.36);
    double Look=S==Stitch::Glance?Ease(0,.38,D.Phase):S==Stitch::Seated?.65:0;
    const double Greeting=Ease(0,.42,3.8-D.Greeting)*Ease(0,.63,D.Greeting);
    Look=FMath::Max(Look,Greeting);
    // One clock for the glance, her reply and the bread dip. A return
    // to a finished meal leaves all the gesture weights at zero.
    const auto Reply=D.Dinner.Seated?SupperResponse(D.Dinner.Recipe,D.Dinner.Elapsed):SupperGesture{};
    const double Nod=32*Reply.Bowl+13*Reply.Nod+8*FMath::Sin(UE_PI*Ease(.55,1.3,3.8-D.Greeting));
    const FVector Observer=Eye->GetComponentLocation();
    // Meet his eyes, glance toward what she left him, then look back.
    // Her sewing chair faces the pantry. From the table it is behind her.
    const double GreetingAge=3.8-D.Greeting;
    const bool Pantry=!D.Memory.Ready()&&D.Jam.Ready()&&S==Stitch::Mending;
    const double Glance=(D.Memory.Ready()||Pantry)?Ease(.82,1.38,GreetingAge)*(1.-Ease(1.92,2.58,GreetingAge)):0.;
    const FVector HeadAt(D.Woman,139+Stand*33);
    const FRotator Gift=((Pantry?PantrySpot():WindowSeeds())-HeadAt).Rotation();
    FRotator Eyes=(Observer-HeadAt).Rotation();
    double Turn=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Angle),Eyes.Yaw),-57.,57.);
    const double TowardGift=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Angle),Gift.Yaw),-59.,59.);
    Turn=FMath::Lerp(Turn,TowardGift,Glance);
    const double Attention=FMath::Lerp(FMath::Clamp(Eyes.Pitch,-8.,32.),Gift.Pitch-5.,Glance);
    const double Pitch=FMath::Lerp(S<Stitch::SetDown?-23.:-7.,Attention-Nod,Look);
    Piece(TEXT("Head"))->SetRelativeRotation(FRotator(Pitch+1.1*FMath::Sin(1.9*T),Turn*Look,Reply.Tilt-3.4*Greeting));
    Piece(TEXT("GranBrows"))->SetRelativeLocation({.07*Reply.Brow,0,.52*Reply.Brow});
    const double Blink=FMath::Abs(FMath::Fmod(T+.22*FMath::Sin(T*1.63),4.67)-3.91);
    Piece(TEXT("Gaze"))->SetRelativeScale3D({1,1,(.72+.28*Look+.11*Reply.Brow-.17*Reply.Bowl)*(.055+.945*Ease(.014,.145,Blink))});
    Piece(TEXT("Braid"))->SetRelativeRotation(FRotator(0,Turn*Look*.07,Stand*2*FMath::Sin(D.Stride*.058)));
    const double Sew=S==Stitch::Mending?(1-Greeting)*FMath::Sin(T*4.7):S==Stitch::Finish?FMath::Sin(D.Phase*5.98):0;
    const double Put=S==Stitch::SetDown?Ease(0,.6,D.Phase):S>Stitch::SetDown?1:0;
    Piece(TEXT("SewingPin"))->SetVisibility(Put<.64);
    Piece(TEXT("Needle"))->SetRelativeRotation(FRotator(11*Sew-36*Stand+41*Reply.Hand,Put*27-Stand*27-10*Reply.Hand,0));
    Piece(TEXT("Hold"))->SetRelativeRotation(FRotator(-4*Sew-36*Stand,0,0));
    const FVector Lap=FVector(Map.Mending,75)+FRotator(0,72,0).RotateVector({27,0,10});
    Piece(TEXT("Mending"))->SetWorldLocation(FMath::Lerp(Lap,FVector(-198,-3195,45),Put));
    for(int Side:{-1,1}){
        const double Swing=Side*FMath::Sin(D.Stride*.058)*Stand;
        Piece(Side==1?TEXT("ShoeR"):TEXT("ShoeL"))->SetRelativeLocation({28-Stand*26+Swing*16,Side*10.,-52.-Stand*32+FMath::Max(0.,Swing)*6});
    }
    Piece(TEXT("Flame"))->SetRelativeScale3D({1.,1.,.94+.14*FMath::Sin(T*10)+.07*FMath::Cos(T*16)});
    PoseSheep(Paused?0:Dt);
    const bool Bundle=D.Ewe.Holding!=Supply::None&&D.Touch<=0;
    Piece(TEXT("Fruit"))->SetVisibility(D.Jam.Ripe());
    const bool BowlHeld=D.Find(1)>=0||D.Gesture.Bowl();
    const double Touch=FMath::Sin(UE_PI*FMath::Clamp(D.Touch/.85,0.,1.));
    const bool Produce=!D.Gesture.Busy()&&D.InspectedCrop()>=0&&!BowlHeld&&D.Touch<=0;
    const bool DefaultCan=D.Preview==Pocket::None&&!D.Inside&&
        (D.Plot.Pours||D.Inspect>0||D.Doing==Aim::Lake||D.Lift>0||D.CanDip>0||D.Pour>0);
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
                bool Stroking=!Picking&&D.Petting>0&&D.Looking==Aim::Pat;
                if(Stroking)End=Contact+FVector(-9.,6.+15.*(D.Touch-.425),-.4);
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
                    FRotator(4.-(Stroking?7.:13.)*Progress,-39+(Stroking?29.:20.)*Progress,-7.*Progress)};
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
    PlaceArms();
}
