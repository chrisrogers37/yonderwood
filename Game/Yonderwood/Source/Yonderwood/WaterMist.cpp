#include "Evening.h"
#include "Camera/CameraComponent.h"
#include "Clay.h"
#include "Engine/Texture2D.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ValleyAir.h"

using namespace Farm;

namespace WatersideAir
{
struct Patch
{
    FName Name;
    V Centre;
    double Width,Height,Travel,Phase;
    bool Pollen=false;
};

// Keep the closest curls beyond the dipping place and behind the bird's perch.
// Phase is a fraction of the distance from the upwind edge of each patch.
const Patch Patches[]={
    {TEXT("LakeMist"),{2650,6520,112},845,106,640,.43},
    {TEXT("LakeVeil"),{2240,6830,136},655,126,540,.82},
    {TEXT("LakeCurl"),{3190,6280,101},605,75,570,.17},
    {TEXT("LakeEast"),{3910,7490,130},880,136,730,.63},
    {TEXT("LakeInlet"),{1730,7650,114},574,92,485,.36},
    {TEXT("LakeNorth"),{2850,8920,131},990,157,810,.57},
    {TEXT("LakeReeds"),{3300,9220,107},710,87,670,.09},
    {TEXT("OranMist"),{-13850,4330,Glenoran::WaterZ+43},685,99,535,.48},
    {TEXT("OranWillow"),{-14140,4420,Glenoran::WaterZ+73},540,153,435,.72},
    {TEXT("OranCurl"),{-13360,4540,Glenoran::WaterZ+35},790,90,590,.23},
    {TEXT("OranWest"),{-14780,4050,Glenoran::WaterZ+48},765,117,480,.55},
    {TEXT("OranBend"),{-15400,4380,Glenoran::WaterZ+41},845,96,630,.91},
    {TEXT("OranEast"),{-12580,4170,Glenoran::WaterZ+53},880,115,660,.34},
    {TEXT("BridgeMist"),{Valley::Stream(-1520),-1520,Valley::Water({0,-1520})+32},340,77,212,.41},
    {TEXT("BridgeCurl"),{Valley::Stream(-550),-550,Valley::Water({0,-550})+43},375,89,232,.68},
    {TEXT("LakePollen"),Valley::At({1790,5940},138),3.7,3.7,241,.42,true},
    {TEXT("ReedPollen"),Valley::At({2510,5430},113),3.3,3.3,245,.69,true},
    {TEXT("BankPollen"),Valley::At({1920,6170},175),3.2,3.2,293,.84,true},
    {TEXT("WillowPollen"),Valley::At({-14420,3480},142),3.8,3.8,258,.37,true},
    {TEXT("LanePollen"),Valley::At({-13390,3630},114),3.4,3.4,249,.65,true},
    {TEXT("BridgePollen"),Valley::At({-4810,-1270},151),3.7,3.7,294,.51,true},
    {TEXT("WoodPollen"),Valley::At({-5890,-835},113),3.5,3.5,243,.22,true},
    {TEXT("GardenPollen"),Valley::At({-1230,-2020},141),3.3,3.3,242,.57,true}
};

// Use the same cooked translucent pass as the chimneys. Give the mist a
// feathered, uneven spine and two scales of turbulence inside a clear border.
UTexture2D* Mask(int Variant)
{
    constexpr int Size=128;
    TArray64<uint8> Pixels;
    Pixels.Reserve(Size*Size*4);
    for(int J=0;J<Size;++J)for(int I=0;I<Size;++I){
        double X=2.*I/(Size-1)-1.,Y=2.*J/(Size-1)-1.;
        double Alpha;
        if(Variant==0){
            Alpha=1.-Ease(.01,.82,X*X+Y*Y);
        }else{
            Point P(X*3.+Variant*5.2,Y*.93+Variant);
            double Curl=FMath::PerlinNoise2D(P);
            double Grain=FMath::PerlinNoise2D(P*3.3);
            double Ridge=Y+.49*Curl+.11*Grain;
            Alpha=(1.-Ease(.02,.96,X*X+Ridge*Ridge*1.44))*(1.-Ease(.53,.96,FMath::Abs(Y)));
            Alpha*=FMath::Clamp(.67+.51*Curl+.35*Grain,0.,1.);
        }
        Pixels.Add(255);Pixels.Add(255);Pixels.Add(255);Pixels.Add(FMath::RoundToInt(255*Alpha));
    }
    auto* Texture=UTexture2D::CreateTransient(Size,Size,PF_B8G8R8A8,NAME_None,Pixels);
    if(Texture)Texture->UpdateResource();
    return Texture;
}

void Sheet(UProceduralMeshComponent* Mesh,const Patch& Field,int Index)
{
    TArray<V> Vertices;
    TArray<int32> Indices;
    TArray<Point> UV;
    FRandomStream G(3579+Index);
    for(int I=0;I<(Field.Pollen?5:1);++I){
        V Offset=V::ZeroVector;
        if(Field.Pollen){
            Offset.Y=G.FRandRange(-87,87);
            Offset.Z=G.FRandRange(-58,58);
        }
        double Scale=Field.Pollen?G.FRandRange(.28,.55):.5;
        V Across(0,Field.Width*Scale,0),Up(0,0,Field.Height*Scale);
        int K=Vertices.Num();
        Vertices.Append({Offset-Across-Up,Offset+Across-Up,Offset-Across+Up,Offset+Across+Up});
        Indices.Append({K,K+2,K+1,K+1,K+2,K+3});
        UV.Append({Point(0,0),Point(1,0),Point(0,1),Point(1,1)});
    }
    Mesh->CreateMeshSection(0,Vertices,Indices,{},UV,{}, {},false);
}
}

void AWalker::WaterMist()
{
    using namespace WatersideAir;
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"),
        nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Pass||Pass->GetBlendMode()!=BLEND_Translucent)return;
    auto* Root=Land->GetOwner();
    UTexture2D* Masks[]={Mask(0),Mask(1),Mask(2),Mask(3)};
    for(int I=0;I<UE_ARRAY_COUNT(Patches);++I){
        const Patch& Field=Patches[I];
        auto* Texture=Masks[Field.Pollen?0:1+I%3];
        if(!Texture)continue;
        auto* Veil=UMaterialInstanceDynamic::Create(Pass,Root);
        Veil->SetTextureParameterValue(TEXT("SlateUI"),Texture);
        Veil->SetScalarParameterValue(TEXT("OpacityFromTexture"),1);
        Veil->SetVectorParameterValue(TEXT("BackColor"),Color::Transparent);
        auto* Mesh=NewObject<UProceduralMeshComponent>(Root);
        Mesh->SetupAttachment(Land);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(false);
        Mesh->SetVisibility(false);
        Mesh->SetMaterial(0,Veil);
        Sheet(Mesh,Field,I);
        Mesh->RegisterComponent();
        Parts.Add(Field.Name,Mesh);
    }
}

void AWalker::ShowWaterMist()
{
    using namespace WatersideAir;
    const V Viewer=Eye->GetComponentLocation();
    const bool Inside=Valley::Indoors(XY(Viewer));
    const auto Air=ValleyAir::Sample(Day.Time);
    double H=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    double Light=Ease(4.4,7.5,H)*(1.-Ease(17.,20.3,H));
    double Cool=1.-Ease(7.,10.,H)+Ease(16.,18.7,H);
    double Haze=Cool*(.078+.17*Ease(4.,6.,H)*(1.-Ease(19.4,21.5,H)));
    double Dust=.61*Ease(6.6,9.,H)*(1.-Ease(16.,18.5,H));
    Color WaterTint=FMath::Lerp(Dye(0x76879c),Dye(0xd4e1df),float(Light));
    WaterTint=FMath::Lerp(WaterTint,Dye(0xead7c9),float(2.*Light*(1.-Light)));

    for(const Patch& Field:Patches){
        auto* Mesh=Cast<UProceduralMeshComponent>(Parts.FindRef(Field.Name));
        if(!Mesh)continue;
        bool Pollen=Field.Pollen;
        double Alpha=Pollen?Dust:Haze;
        if(Inside||Alpha<=0.){Mesh->SetVisibility(false);continue;}

        // Each patch dies away completely before its replacement arrives.
        double U=FMath::Fmod(Field.Phase+Air.Travel*(Pollen?.91:.66)/Field.Travel,1.);
        double X=(U-.5)*Field.Travel;
        double Roll=Day.Time*(Pollen?1.08:.44)+Field.Phase*17.;
        V Centre=Field.Centre+V(X,.32*X+Air.Cross*(Pollen?6.:3.),FMath::Sin(Roll)*(Pollen?13.:6.));
        double D=V::Dist(Viewer,Centre);
        Alpha*=Ease(0,.19,U)*(1.-Ease(.81,1.,U));
        Alpha*=Pollen?Ease(185,330,D)*(1.-Ease(620,960,D)):Ease(245,535,D)*(1.-Ease(2700,4200,D));
        Mesh->SetVisibility(Alpha>.001);
        if(Alpha<=.001)continue;

        Color Tint=Pollen?Dye(0xe9e6ca):WaterTint;
        Tint.A=Alpha*(1.-.19*Air.Cover);
        auto* Veil=CastChecked<UMaterialInstanceDynamic>(Mesh->GetMaterial(0));
        Veil->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tint);
        FRotator Look=(Viewer-Centre).Rotation();
        Look.Pitch=0;
        Mesh->SetWorldLocationAndRotation(Centre,Look);
        if(!Pollen)Mesh->SetRelativeScale3D({1.,.92+.22*U,1.+.15*FMath::Sin(Roll+.9)});
    }
}
