#include "Evening.h"
#include "EttaFrame.h"
#include "Components/SceneComponent.h"
using namespace Farm;

void AWalker::ShowEtta(const EttaFrame& Frame,float Dt,bool Paused)
{
    auto Piece=[&](FName N){return Parts.FindChecked(N).Get();};
    const double T=Frame.Time;
    // The walk to her seat advances independently of the player's view.
    const auto S=Frame.State;
    double Stand=S<Stitch::Rise||S==Stitch::Seated?0:S==Stitch::Rise?Ease(0,1,Frame.Phase):S==Stitch::Sit?1-Ease(0,1,Frame.Phase):1;
    double Bob=S==Stitch::Walk?1.5*FMath::Sin(Frame.Stride*.11):0;
    double Yaw=S<Stitch::Walk?72:S>=Stitch::Sit?180:Frame.Segment==0?72:Frame.Segment==1?6:90;
    if(!Paused)Angle=T<.1?Yaw:Angle+FMath::FindDeltaAngleDegrees(double(Angle),Yaw)*FMath::Min(1.,Dt*8.);
    auto* Gran=Piece(TEXT("Gran"));
    Gran->SetWorldLocationAndRotation(FVector(Frame.Feet,75+Stand*33+Bob),FRotator(0,Angle,0));
    Piece(TEXT("Skirt"))->SetVisibility(Stand>.36);
    Piece(TEXT("Skirt"))->SetRelativeScale3D({1,1,.61+.39*Stand});
    Piece(TEXT("Apron"))->SetVisibility(Stand<=.36);
    double Look=S==Stitch::Glance?Ease(0,.38,Frame.Phase):S==Stitch::Seated?.65:0;
    const double Greeting=Ease(0,.42,3.8-Frame.Greeting)*Ease(0,.63,Frame.Greeting);
    Look=FMath::Max(Look,Greeting);
    const auto& Reply=Frame.Reply;
    const double Nod=32*Reply.Bowl+13*Reply.Nod+8*FMath::Sin(UE_PI*Ease(.55,1.3,3.8-Frame.Greeting));
    // Meet his eyes, glance toward what she left him, then look back.
    const double GreetingAge=3.8-Frame.Greeting;
    const double Glance=Frame.GlanceAtGift?Ease(.82,1.38,GreetingAge)*(1.-Ease(1.92,2.58,GreetingAge)):0.;
    const FVector HeadAt(Frame.Feet,139+Stand*33);
    const FRotator Gift=(Frame.Gift-HeadAt).Rotation();
    FRotator Eyes=(Frame.Observer-HeadAt).Rotation();
    double Turn=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Angle),Eyes.Yaw),-57.,57.);
    const double TowardGift=FMath::Clamp(FMath::FindDeltaAngleDegrees(double(Angle),Gift.Yaw),-59.,59.);
    Turn=FMath::Lerp(Turn,TowardGift,Glance);
    const double Attention=FMath::Lerp(FMath::Clamp(Eyes.Pitch,-8.,32.),Gift.Pitch-5.,Glance);
    const double Pitch=FMath::Lerp(S<Stitch::SetDown?-23.:-7.,Attention-Nod,Look);
    Piece(TEXT("Head"))->SetRelativeRotation(FRotator(Pitch+1.1*FMath::Sin(1.9*T),Turn*Look,Reply.Tilt-3.4*Greeting));
    Piece(TEXT("GranBrows"))->SetRelativeLocation({.07*Reply.Brow,0,.52*Reply.Brow});
    const double Blink=FMath::Abs(FMath::Fmod(T+.22*FMath::Sin(T*1.63),4.67)-3.91);
    Piece(TEXT("Gaze"))->SetRelativeScale3D({1,1,(.72+.28*Look+.11*Reply.Brow-.17*Reply.Bowl)*(.055+.945*Ease(.014,.145,Blink))});
    Piece(TEXT("Braid"))->SetRelativeRotation(FRotator(0,Turn*Look*.07,Stand*2*FMath::Sin(Frame.Stride*.058)));
    const double Sew=S==Stitch::Mending?(1-Greeting)*FMath::Sin(T*4.7):S==Stitch::Finish?FMath::Sin(Frame.Phase*5.98):0;
    const double Put=S==Stitch::SetDown?Ease(0,.6,Frame.Phase):S>Stitch::SetDown?1:0;
    Piece(TEXT("SewingPin"))->SetVisibility(Put<.64);
    Piece(TEXT("Needle"))->SetRelativeRotation(FRotator(11*Sew-36*Stand+41*Reply.Hand,Put*27-Stand*27-10*Reply.Hand,0));
    Piece(TEXT("Hold"))->SetRelativeRotation(FRotator(-4*Sew-36*Stand,0,0));
    const FVector Lap=FVector(Frame.MendingChair,75)+FRotator(0,72,0).RotateVector({27,0,10});
    Piece(TEXT("Mending"))->SetWorldLocation(FMath::Lerp(Lap,FVector(-198,-3195,45),Put));
    for(int Side:{-1,1}){
        const double Swing=Side*FMath::Sin(Frame.Stride*.058)*Stand;
        Piece(Side==1?TEXT("ShoeR"):TEXT("ShoeL"))->SetRelativeLocation({28-Stand*26+Swing*16,Side*10.,-52.-Stand*32+FMath::Max(0.,Swing)*6});
    }
}
