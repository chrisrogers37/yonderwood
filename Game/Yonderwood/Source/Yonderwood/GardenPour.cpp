#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;
namespace
{
constexpr int SprayCount=16;
FName SprayName(int I){return FName(TEXT("GardenSpray"),I+1);}
FName RippleName(int I){return FName(TEXT("CanRipple"),I+1);}
}

void AWalker::BuildGardenPour()
{
    // Recycle small groups of droplets along the arc. Their length stays
    // constant even when the far end of the row is several metres away.
    FRandomStream G(831);
    for(int I=0;I<SprayCount;++I){
        Clay Spray;
        for(int J=0;J<5;++J){
            const double A=G.FRandRange(0,6.28),R=G.FRandRange(.3,2.7);
            Spray.Egg({R*FMath::Cos(A),R*FMath::Sin(A),G.FRandRange(-2,2)},
                {.36,.36,G.FRandRange(.84,2.1)},Dye(J%3?0x8fcfdc:0xd7f5ff),5,3);
        }
        auto* Drops=Spray.Mount(Land->GetOwner(),Lit,Land,false);
        Drops->SetVisibility(false);
        Parts.Add(SprayName(I),Drops);
    }
    Clay Splash;
    for(int I=0;I<24;++I){
        const double A=I*2.4,R=G.FRandRange(2,13);
        Splash.Egg({R*FMath::Cos(A),R*FMath::Sin(A),G.FRandRange(.5,8)},
            {.53,.53,1.05},Dye(I%2?0xb1e8ed:0xf1fbff),5,3,FRotator(48,I*137.,0));
    }
    auto* Mist=Splash.Mount(Land->GetOwner(),Lit,Land,false);
    Mist->SetVisibility(false);
    Parts.Add(TEXT("GardenSplash"),Mist);

    Clay Reflections;
    for(int I:{1,2,3,6,12,13,14,16}){
        const double A=I*UE_PI/10.;
        Reflections.Egg({8.*FMath::Cos(A),8.*FMath::Sin(A),0.},
            {.19,1.32,.085},Dye(I%3?0x91d4cf:0xd9f4ef),6,3,FRotator(0,I*18.,0));
    }
    auto* Glints=Reflections.Mount(Land->GetOwner(),Lit,Land,false);
    Glints->SetVisibility(false);
    Parts.Add(TEXT("CanGlints"),Glints);

    // Broken arcs catch the light. Reuse two crests, sinking each below
    // the pond at the end of its travel before restarting near the tin.
    Clay Crest;
    for(int I=0;I<48;++I){
        if(I%11==0||I%13==2)continue;
        const double A=I*UE_PI/24.,B=(I+1)*UE_PI/24.;
        const V P(FMath::Cos(A),FMath::Sin(A),0.),Q(FMath::Cos(B),FMath::Sin(B),0.);
        Crest.Quad(P*11.6,P*12.,Q*12.,Q*11.6,Dye(I%7<4?0x91cfc5:0x6ca59f));
    }
    for(int I=0;I<2;++I){
        auto* Ring=Crest.Mount(Land->GetOwner(),Lit,Land,false);
        Ring->SetVisibility(false);
        Parts.Add(RippleName(I),Ring);
    }
}

void AWalker::ShowGardenPour(double TiltAmount)
{
    const auto* Vessel=Parts.FindChecked(TEXT("Can")).Get();
    const V Base=Vessel->GetComponentLocation();
    for(int I=0;I<2;++I){
        auto* Ring=Parts.FindChecked(RippleName(I)).Get();
        const bool InWater=Vessel->IsVisible()&&Day.CanDip>0.&&Base.Z<77.;
        Ring->SetVisibility(InWater);
        if(!InWater)continue;
        const double T=FMath::Frac(Day.Time*1.45+I*.5);
        const double Radius=1.+2.1*T;
        const double Height=70.75-1.6*Ease(.72,1.,T);
        Ring->SetWorldLocationAndRotation({Base.X,Base.Y,Height},FRotator(0,I*58.+19.*T,0));
        Ring->SetRelativeScale3D({Radius,Radius,1.});
    }
    auto* Mist=Parts.FindChecked(TEXT("GardenSplash")).Get();
    const double Age=1.2-Day.Pour;
    if(TiltAmount<=0.||Day.PourRow<0||Age<.16||Age>1.04){
        if(Mist->IsVisible()){
            Mist->SetVisibility(false);
            for(int I=0;I<SprayCount;++I)Parts.FindChecked(SprayName(I))->SetVisibility(false);
        }
        return;
    }

    const auto& Can=Parts.FindChecked(TEXT("Can"))->GetComponentTransform();
    const V Spout=Can.TransformPosition({11,-30,26});
    const int Column=Day.PourColumn;
    const Point Here=Valley::Plant(Day.PourRow,Column);
    const Point Next=Valley::Plant(Day.PourRow,FMath::Min(Column+1,Garden::Columns-1));
    const double Fraction=FMath::Clamp(Day.PourPosition()-Column,0.,1.);
    const V Soil=Valley::At(FMath::Lerp(Here,Next,Fraction),10.);
    const double Strength=Ease(.24,.30,Age)*Ease(.16,.24,Day.Pour);
    Mist->SetVisibility(true);
    Mist->SetWorldLocationAndRotation(Soil,FRotator(0,Age*630.,0));
    Mist->SetRelativeScale3D(V(1.,1.,.93+.25*FMath::Sin(Age*63))*Strength);

    // Leave the rose along its own axis before spreading out over the bed.
    // A straight line to a distant plant can run back through the can.
    // Control points are relative to the tip. Fade when turning away.
    const V Delta=Soil-Spout;
    const V Out=Can.TransformVectorNoScale(V(2,-4,3).GetSafeNormal());
    // Keep the near part falling even when the far end of a long row
    // projects above the tip. Break the distant fan into mist.
    const double Reach=Ease(75.,260.,Delta.Size());
    const V Fall=V::UpVector*FMath::Clamp(-Delta.Z,0.,110.);
    const V Depart=Out*16.-Fall*(.31+.39*Reach);
    const V Approach=Delta*.59+Fall*(.10-.29*Reach);
    const double Ahead=Eye->GetComponentTransform().InverseTransformPosition(Soil).X;
    const double Front=Ease(.16,.24,Age);
    const double SprayScale=Front*Ease(.24,.29,Day.Pour)*Ease(10.,53.,Ahead)*Ease(0.,25.,-Delta.Z);
    const double DistanceFade=Ease(170.,325.,Delta.Size());
    for(int I=0;I<SprayCount;++I){
        auto* Drops=Parts.FindChecked(SprayName(I)).Get();
        const double T=FMath::Frac(double(I)/SprayCount+Age*3.1);
        const double Size=T>Front?0.:SprayScale*(1.-DistanceFade*Sq(FMath::Sin(UE_PI*T)));
        Drops->SetVisibility(Size>.08);
        if(Size<=.08)continue;
        const double U=1.-T;
        const V At=Spout+(3.*U*U*Depart+3.*U*T*Approach+T*T*Delta)*T;
        const V Along=(U*U*Depart+2.*U*T*(Approach-Depart)+T*T*(Delta-Approach)).GetSafeNormal();
        Drops->SetWorldLocationAndRotation(At,FQuat::FindBetweenNormals(V::UpVector,Along));
        Drops->SetRelativeScale3D(V(1.+1.7*T,1.+1.7*T,1.)*Size);
    }
}
