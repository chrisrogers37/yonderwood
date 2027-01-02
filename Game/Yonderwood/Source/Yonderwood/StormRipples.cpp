#include "Evening.h"
#include "Camera/CameraComponent.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "RainShelter.h"
#include "StormWater.h"

using namespace Farm;

namespace Farm::StormWater
{
// Match Headwaters and Riverside. Leave an inset for the downwind rim,
// the elided outlet under the lake, and the bridge's dry footprint.
template<class Cover>
static Surface ContactAt(double X,double Y,const Cover& Roofs,int32& Sheltered)
{
    const Point P(X,Y);
    double Z,Slope=0.;
    if(X>=-16450. && X<=-11150. && Y>Glenoran::Bank(X)+60. && Y<Glenoran::FarBank(X)-60.)
        Z=Glenoran::WaterZ+1.4;
    else if(X>880. && Y>4550. && Valley::Lake(P)<-80.)
        Z=71.4;
    else if(Y>-9610. && Y<7180. && Valley::CreekSide(P)<-65.){
        if(Valley::IsBridge({X,Y-Clearance}) || Valley::IsBridge({X,Y+Clearance})){
            ++Sheltered;
            return {};
        }
        Z=Valley::Water(P)+3.6;
        Slope=Valley::Water({X,Y+1.})-Valley::Water(P);
    }else return {};
    if(Roofs.Covered(X,Y,Z,Clearance)){
        ++Sheltered;
        return {};
    }
    return {Z,Slope,1.};
}

// A pair of broken arcs, lit on one side. Construct topology only on the
// first wet approach. All other frames update positions in the same section.
static void Topology(Clay& Mesh)
{
    for(int I=0;I<Capacity;++I)for(int J=0;J<Segments;++J){
        const Color Tint=Dye(J<Segments/2?0xd6f4e8:0x83c4c8);
        const int K=Mesh.Add(V::ZeroVector,V::UpVector,Tint);
        Mesh.Add(V::ZeroVector,V::UpVector,Tint);
        if(J%(Segments/2)){
            Mesh.Face(K-2,K-1,K+1);
            Mesh.Face(K-2,K+1,K);
        }
    }
}
}

void AWalker::ShowStormRipples(const BreezeResponse::Wind& Air,double Precipitation)
{
    using namespace Farm::StormWater;
    const V Camera=Eye->GetComponentLocation(),Forward=Eye->GetForwardVector();
    const FVector2D Bend(Air.X,Air.Y);
    if(StormRippleTime==Day.Time && StormRippleRain==Precipitation && StormRippleBend==Bend &&
       StormRippleEye==Camera && StormRippleDirection==Forward)return;
    StormRippleTime=Day.Time;
    StormRippleBend=Bend;
    StormRippleRain=Precipitation;
    StormRippleEye=Camera;
    StormRippleDirection=Forward;
    StormSheltered=0;
    if(Precipitation<=0.){
        StormImpacts=0;
        if(StormRipples && StormRipples->IsVisible())StormRipples->SetVisibility(false);
        return;
    }
    const auto Roofs=RainShelter::Nearby(Camera.X,Camera.Y,Reach+Clearance);
    int32 Index=0;
    StormImpacts=Visit(Day.Time,Precipitation,Air,Camera.X,Camera.Y,Camera.Z,
        Forward.X,Forward.Y,Forward.Z,
        [&](double X,double Y){return ContactAt(X,Y,Roofs,StormSheltered);},
        [&](const Ring& Lip){
            if(!Index)StormVertices.SetNumUninitialized(Capacity*Vertices);
            static constexpr double C[]={1.,.8660254,.5,0.,-.5,-.8660254,-1.,-.8660254,-.5,0.,.5,.8660254};
            for(int J=0;J<Segments;++J)for(int Edge=0;Edge<2;++Edge){
                const double Radius=Lip.Radius+Edge*Lip.Width;
                const double Y=Lip.Y+Radius*C[(J+9)%Segments];
                StormVertices[Index++]=V(Lip.X+Radius*C[J],Y,Lip.Height(Y));
            }
        });
    if(!StormImpacts){
        if(StormRipples && StormRipples->IsVisible())StormRipples->SetVisibility(false);
        return;
    }
    while(Index<StormVertices.Num())StormVertices[Index++]=StormVertices[0];
    ++StormSurfaceWrites;
    if(!StormRipples){
        Clay Batch;
        Topology(Batch);
        Batch.Points=StormVertices;
        StormRipples=Batch.Mount(Land->GetOwner(),Lit,Land,false);
        StormRipples->ComponentTags.Add(TEXT("RainImpacts"));
        ++StormSections;
    }else{
        StormRipples->UpdateMeshSection(0,StormVertices,{},{},{},{});
        if(!StormRipples->IsVisible())StormRipples->SetVisibility(true);
    }
}
