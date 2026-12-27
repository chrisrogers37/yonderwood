#include "Evening.h"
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
    const bool Paused=Sketch||Menu>=0;
    UpdateAudio(Paused?0:Dt);
    // The walk to her seat advances independently of the player's view.
    const auto S=D.WomanState;
    double Stand=S<Stitch::Rise||S==Stitch::Seated?0:S==Stitch::Rise?Ease(0,1,D.Phase):S==Stitch::Sit?1-Ease(0,1,D.Phase):1;
    double Bob=S==Stitch::Walk?1.5*FMath::Sin(D.Stride*.11):0;
    double Yaw=S<Stitch::Walk?72:S>=Stitch::Sit?180:D.Segment==0?72:D.Segment==1?6:90;
    Angle=D.Time<.1?Yaw:Angle+FMath::FindDeltaAngleDegrees(double(Angle),Yaw)*FMath::Min(1.,Dt*8.);
    auto* Gran=Piece(TEXT("Gran"));
    Gran->SetWorldLocationAndRotation(FVector(D.Woman,75+Stand*33+Bob),FRotator(0,Angle,0));
    Piece(TEXT("Skirt"))->SetVisibility(Stand>.36);
    Piece(TEXT("Skirt"))->SetRelativeScale3D({1,1,.61+.39*Stand});
    Piece(TEXT("Apron"))->SetVisibility(Stand<=.36);
    double Look=S==Stitch::Glance?Ease(0,.38,D.Phase):S==Stitch::Seated?.65:0;
    const double Greeting=Ease(0,.42,3.8-D.Greeting)*Ease(0,.63,D.Greeting);
    Look=FMath::Max(Look,Greeting);
    const double Taste=D.Dinner.Seated?Ease(1.29,1.96,D.Dinner.Elapsed)*
        (1.-Ease(2.03,2.56,D.Dinner.Elapsed)):0.;
    const double Nod=21*Taste+8*FMath::Sin(UE_PI*Ease(.55,1.3,3.8-D.Greeting));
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
    Piece(TEXT("Head"))->SetRelativeRotation(FRotator(Pitch+1.1*FMath::Sin(1.9*T),Turn*Look,-3.4*Greeting));
    const double Blink=FMath::Abs(FMath::Fmod(T+.22*FMath::Sin(T*1.63),4.67)-3.91);
    Piece(TEXT("Gaze"))->SetRelativeScale3D({1,1,(.72+.28*Look)*(.055+.945*Ease(.014,.145,Blink))});
    Piece(TEXT("Braid"))->SetRelativeRotation(FRotator(0,Turn*Look*.07,Stand*2*FMath::Sin(D.Stride*.058)));
    const double Sew=S==Stitch::Mending?(1-Greeting)*FMath::Sin(T*4.7):S==Stitch::Finish?FMath::Sin(D.Phase*5.98):0;
    const double Put=S==Stitch::SetDown?Ease(0,.6,D.Phase):S>Stitch::SetDown?1:0;
    Piece(TEXT("SewingPin"))->SetVisibility(Put<.64);
    Piece(TEXT("Needle"))->SetRelativeRotation(FRotator(11*Sew-36*Stand,Put*27-Stand*27,0));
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
    const bool BowlHeld=D.Find(1)>=0;
    const double Touch=FMath::Sin(UE_PI*FMath::Clamp(D.Touch/.85,0.,1.));
    const bool Produce=D.Plot.Bunches>0&&D.Inspect>0&&!BowlHeld&&D.Touch<=0;
    const bool ShowCan=!D.Home.Resting()&&!InspectGift()&&!D.Meal.InHands()&&!Bundle&&!BowlHeld&&!D.Inside&&D.Touch<=0&&(D.Plot.Pours||D.Inspect>0||D.Doing==Aim::Lake||D.Lift>0||D.Pour>0);
    const bool Fruit=D.Jam.Holding()&&D.Inspect>0&&!BowlHeld&&D.Touch<=0;
    const double Bobbing=D.Moving?FMath::Sin(D.Travel*.058)*.9:0;
    const double Offset=D.Inspect>0?0:9;
    auto* Can=Piece(TEXT("Can"));
    Can->SetVisibility(ShowCan);
    const double Pour=Ease(.0,.34,1.2-D.Pour)*Ease(.0,.31,D.Pour);
    const double ShowRow=D.Looking==Aim::Garden&&!D.Inspect?1.:0.;
    // Lift the spout over the row without swinging the wrist past the top
    // of the view. The hand follows the vertical bar in can coordinates.
    Can->SetRelativeLocationAndRotation({62+4*Pour,15+5*ShowRow+3*Pour,-30.-Offset+Bobbing+39*Pour},FRotator(0,0,-43.*Pour));
    auto* Rain=Piece(TEXT("Shower"));
    Rain->SetVisibility(Pour>.52&&!D.Inside);
    if(Pour>.52&&!D.Inside){
        const FVector Spout=Can->GetComponentTransform().TransformPosition({11,-30,26});
        const FVector Drop=D.TouchPoint-Spout-FVector(0,0,8);
        Rain->SetVisibility(Drop.Size()<245.&&Drop.Z<0);
        Rain->SetWorldLocationAndRotation(Spout,FQuat::FindBetweenNormals(FVector::UpVector,Drop.GetSafeNormal())*FQuat(FVector::UpVector,1.9*T));
        Rain->SetRelativeScale3D({1.1+FMath::Sin(T*31)*.15,1.,Drop.Size()*.01});
    }
    Piece(TEXT("Fill"))->SetVisibility(ShowCan&&D.CanWater>.01);
    Piece(TEXT("Fill"))->SetRelativeLocation({0,0,2+D.CanWater*17.});
    ShowBasket(Produce,Bobbing);
    Piece(TEXT("Basket"))->SetVisibility(Fruit&&!Produce);
    Piece(TEXT("Basket"))->SetRelativeLocation({54,-18,-13.+Bobbing});
    auto* Pelvis=Piece(TEXT("Pelvis"));
    Pelvis->SetRelativeLocationAndRotation({0,0,D.Stance-73},FRotator(0,Heading,0));
    double Active=Ease(0,.3,D.CarryAnim);
    const auto& Cam=Eye->GetComponentTransform();
    FVector Hold(53.,0.,-14.25+Bobbing+Active*3.);
    for(int I=0;I<2;++I)
    {
        int Where=D.Bowls[I];
        auto* Item=Piece(I?TEXT("Bowl1"):TEXT("Bowl0"));
        if(Where==1)Item->SetWorldLocationAndRotation(Cam.TransformPosition(Hold),Eye->GetComponentRotation());
        else Item->SetWorldLocationAndRotation(Where==0?FVector(Map.Shelf+Point(I?23.:-23.,-7.),Map.ShelfZ):FVector(Map.Places[Where-2],Map.TableZ+1),FRotator::ZeroRotator);
    }
    HandPose& Left=Poses[0];
    HandPose& Right=Poses[1];
    Left={};
    Right={};
    if(BowlHeld){
        // Support the lip from either side without dipping into the bowl.
        Left={Grip::Bowl,Hold+FVector(-4.8,-12.7,2.8),FRotator::ZeroRotator};
        Right={Grip::Bowl,Hold+FVector(-4.8,12.7,2.8),FRotator::ZeroRotator};
    }else{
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
            Right={Grip::Handle,Handle.TransformPosition({-7.65,22.1,12}),Handle.Rotator()};
        }
    }
    ShowLunch(Bobbing);
    ShowErrand();
    ShowSupper();
    PlaceArms();
}
