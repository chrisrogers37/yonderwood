#include "Evening.h"
#include "Camera/CameraComponent.h"
#include "Clay.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RainShelter.h"
#include "ValleyRain.h"
#include "ValleyWeather.h"

using namespace Farm;

namespace
{
UMaterialInstanceDynamic* RainMaterial(AActor* Owner)
{
    using namespace ValleyWeather;
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent.Widget3DPassThrough_Translucent"),
        nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Pass||Pass->GetBlendMode()!=BLEND_Translucent)return nullptr;
    TArray64<uint8> Pixels;
    Pixels.Reserve(Width*Rows*4);
    for(int Y=0;Y<Rows;++Y)for(int X=0;X<Width;++X){
        Pixels.Add(255); Pixels.Add(255); Pixels.Add(255);
        Pixels.Add(FMath::RoundToInt(Mask(X,Y)*255.));
    }
    auto* Texture=UTexture2D::CreateTransient(Width,Rows,PF_B8G8R8A8,NAME_None,Pixels);
    if(!Texture)return nullptr;
    Texture->Filter=TF_Bilinear;
    Texture->UpdateResource();
    auto* Sheet=UMaterialInstanceDynamic::Create(Pass,Owner);
    Sheet->SetTextureParameterValue(TEXT("SlateUI"),Texture);
    Sheet->SetScalarParameterValue(TEXT("OpacityFromTexture"),1);
    Sheet->SetVectorParameterValue(TEXT("BackColor"),Color::Transparent);
    return Sheet;
}
}

double AWalker::RainExposure() const
{
    const auto Observer=Eye->GetComponentLocation();
    return RainShelter::Exposure(Observer.X,Observer.Y,Observer.Z);
}

void AWalker::MakeRain()
{
    auto* Root=Land->GetOwner();
    RainTint=RainMaterial(Root);
    if(!RainTint)UE_LOG(LogTemp,Fatal,TEXT("Missing translucent valley rain material"));
    RainMesh=NewObject<UProceduralMeshComponent>(Root);
    RainMesh->ComponentTags.Add(TEXT("RainField"));
    RainMesh->SetupAttachment(Land);
    RainMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RainMesh->SetCanEverAffectNavigation(false);
    RainMesh->SetCastShadow(false);
    RainMesh->SetVisibility(false);
    RainMesh->SetMaterial(0,RainTint);
    RainMesh->RegisterComponent();
    RainPoints.Init(V::ZeroVector,4*ValleyRain::Count);
    RainUV.Init(Point::ZeroVector,4*ValleyRain::Count);
    TArray<int32> Indices;
    Indices.Reserve(6*ValleyRain::Count);
    for(int I=0;I<ValleyRain::Count;++I){
        const int K=4*I;
        Indices.Append({K,K+2,K+1,K+1,K+2,K+3});
    }
    RainMesh->CreateMeshSection(0,RainPoints,Indices,{},RainUV,{},{},false);
}

void AWalker::ShowRain()
{
    using namespace ValleyWeather;
    const auto Observer=Eye->GetComponentLocation();
    const double Amount=Storm.Rain;
    ShowStormRipples(Storm.Breeze,Amount);
    if(Amount<=0.){
        if(RainMesh->IsVisible())RainMesh->SetVisibility(false);
        RainNear=RainFar=RainClipped=0;
        RainMotion=-1;
        return;
    }
    // Movement and camera offsets are final here. Neither stepping beneath
    // an eave nor pausing the clock moves the field relative to the yard.
    if(RainMotion==Day.Time && RainEye==Observer && RainAmount==Amount && RainLight==SkyLight)return;
    RainMotion=Day.Time;
    RainEye=Observer;
    RainAmount=Amount;
    RainLight=SkyLight;
    RainNear=RainFar=RainClipped=0;
    RainTint->SetVectorParameterValue(TEXT("TintColorAndOpacity"),
        FMath::Lerp(Dye(0x879bbb,1.3f),Dye(0xdceeff,2.65f),RainLight));
    const double Prior=Storm.History.At(Day.Time-ValleyRain::TrailSeconds).Travel;
    const auto Roofs=RainShelter::Nearby(Observer.X,Observer.Y,ValleyRain::FieldReach);
    ValleyRain::Visit(Observer.X,Observer.Y,Observer.Z,Day.Time,Storm.Air,Prior,Amount,
        [&](double X,double Y,double Z,double Radius){
            const bool BlockedByRoof=Roofs.Covered(X,Y,Z,Radius);
            RainClipped+=BlockedByRoof;
            return BlockedByRoof;
        },
        [&](int I,const ValleyRain::Streak& Drop){
            const int K=4*I, Row=Band(Drop.Alpha);
            if(!Row){
                for(int J=0;J<4;++J)RainPoints[K+J]=Observer;
                return;
            }
            if(Drop.Veil)++RainFar;
            else ++RainNear;
            const V Top(Drop.X,Drop.Y,Drop.Z);
            const V Bottom=Top+V(Drop.DX,Drop.DY,Drop.DZ);
            const V Sight=Observer-Top;
            const V Side=V(-Sight.Y,Sight.X,0).GetSafeNormal()*Drop.HalfWidth;
            RainPoints[K]=Bottom-Side; RainPoints[K+1]=Bottom+Side;
            RainPoints[K+2]=Top-Side; RainPoints[K+3]=Top+Side;
            const double Low=(Row*Height+.5)/Rows, High=((Row+1)*Height-.5)/Rows;
            RainUV[K]={.5/Width,Low}; RainUV[K+1]={1.-.5/Width,Low};
            RainUV[K+2]={.5/Width,High}; RainUV[K+3]={1.-.5/Width,High};
        });
    const bool Visible=RainNear+RainFar>0;
    if(Visible)RainMesh->UpdateMeshSection(0,RainPoints,{},RainUV,{},{});
    if(RainMesh->IsVisible()!=Visible)RainMesh->SetVisibility(Visible);
}
