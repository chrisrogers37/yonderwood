#pragma once
#include "Evening.h"
#include "PlaceFrame.h"
#include "Clay.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Farm
{
// Presentation shared by the removable island and road rehearsals. Copy the
// authored bell sections once. Each copy has a separate cord and strike voice.
struct FixtureBell
{
    using Mesh=TWeakObjectPtr<UProceduralMeshComponent>;
    Mesh Body, Cord, Clapper, Frame;
    TWeakObjectPtr<UAudioComponent> Voice;
    int Strikes=0, Plays=0;
    void Release()
    {
        if(Voice.IsValid()){Voice->Stop();Voice->DestroyComponent();}
        for(auto part:{Clapper,Cord,Body,Frame})if(part.IsValid())part->DestroyComponent();
    }

    void Mount(AWalker& w,Places::Frame pose,Places::Frame post,Places::Vec postSize,bool blue)
    {
        auto vector=[](Places::Vec p){return FVector(p.X,p.Y,p.Z);};
        auto at=[&](double x,double y,double z){return vector(pose.World({x,y,z}));};
        auto copy=[&](FName name,USceneComponent* parent,FVector offset){
            auto* source=CastChecked<UProceduralMeshComponent>(w.Parts.FindChecked(name).Get());
            auto* part=NewObject<UProceduralMeshComponent>(w.Land->GetOwner());
            part->SetupAttachment(parent);
            part->SetRelativeLocation(offset);
            part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            part->SetCanEverAffectNavigation(false);
            part->SetMaterial(0,source->GetMaterial(0));
            part->SetProcMeshSection(0,*source->GetProcMeshSection(0));
            part->RegisterComponent();
            return part;
        };
        Body=copy(TEXT("YardBell"),w.Land,at(0,30,92));
        Body->SetRelativeRotation(FRotator(0,pose.Yaw,0));
        Cord=copy(TEXT("BellCord"),Body.Get(),{0,-30,0});
        Clapper=copy(TEXT("BellClapper"),Body.Get(),{0,0,-9});
        const FRotator yaw(0,pose.Yaw,0);
        const auto oak=Dye(0x74452c),iron=Dye(0x433a35);
        Clay wood;
        wood.Joinery=true;
        wood.Box(vector(post.Origin),vector(postSize),oak,yaw);
        wood.Box(at(31,30,105),{82,14,10},oak,yaw);
        wood.Rod(at(53,30,51),at(24,30,102),4,4,oak);
        wood.Rod(at(54,30,92),at(0,30,92),3.4,2.8,iron,12);
        for(double z:{-109.,-91.,87.})wood.Box(at(54,30,z),{17,17,4},iron,yaw);
        wood.Box(at(54,30,112),{21,21,6},Dye(blue?0x456888:0x993e27),yaw);
        for(int j=0;j<5;++j)
            wood.Box(at(45,30,25+j*2.6),{2,16,2.4},Dye(blue?0x356477:0xaa5138),yaw);
        Frame=wood.Mount(w.Land->GetOwner(),w.Grain,w.Land);
        if(w.CottageVoice){
            auto* voice=NewObject<UAudioComponent>(&w);
            voice->bAutoActivate=false;
            voice->bAllowSpatialization=true;
            voice->SetupAttachment(Body.Get());
            voice->RegisterComponent();
            Voice=voice;
        }
    }
};
}
