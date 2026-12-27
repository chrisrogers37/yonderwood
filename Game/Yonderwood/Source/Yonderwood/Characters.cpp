#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"

using namespace Farm;
namespace
{
void Bowl(Clay& M)
{
    const Color Enamel=Dye(0x356484),Trim=Dye(0xd4c39c);
    const double Height[]={0,.8,4,8.8,9,8.2,3.8,1.9},Width[]={0,6,8,12.3,11.8,11.1,7,0};
    for(int I=0;I<28;++I)
    {
        auto P=[&](int N,int J){double T=2*UE_PI*N/28.;return V(Width[J]*FMath::Cos(T),Width[J]*FMath::Sin(T),Height[J]);};
        for(int J=0;J<7;++J)M.Quad(P(I,J),P(I+1,J),P(I+1,J+1),P(I,J+1),J==3?Trim:Enamel);
        if(I%2==0)M.Egg(P(I,2),V(.69),Trim,5,3);
    }
}
}
void AWalker::CastAndProps()
{
    auto* Root=Land->GetOwner();
    auto Pivot=[&](FName Name,USceneComponent* Parent) {
        auto* Joint=NewObject<USceneComponent>(Root);
        Joint->SetupAttachment(Parent); Joint->RegisterComponent(); Parts.Add(Name,Joint);return Joint;
    };
    auto Part=[&](FName Name,Clay& Mesh,USceneComponent* Parent){
        auto* C=Mesh.Mount(Root,Lit,Parent);
        Parts.Add(Name,C);return C;
    };
    const Color Skin=Dye(0xad7049),Face=Dye(0xc69070),Wool=Dye(0x495e50),White=Dye(0xd4c29e),Flax=Dye(0xb89c72);
    Clay Needles;
    auto* Gran=Pivot(TEXT("Gran"),Land);
    DressGran();
    for(int S:{-1,1}){
        Clay Arm;
        Arm.Rod(V::ZeroVector,{15,S*2.,-24},7.7,6,Wool);
        Arm.Rod({15,S*2.,-24},{29,S*-12.,-28},6,4.9,Wool);
        Arm.Rod({25,S*-8.,-27},{29,S*-12.,-28},5.5,5,White);
        Arm.Egg({30,S*-12.6,-28},{4.1,3.,2.7},Face,14,9);
        Arm.Egg({15,S*2.,-24},V(5.99),Wool,14,9);
        Arm.Egg({0,0,0},V(7.68),Wool,16,10);
        for(int J=0;J<4;++J){
            V A(31.6,S*(-11.6-J*.89),-26.8-J*.77);
            V B=A+V(3.9-J*.26,S*-.8,-.26);
            Arm.Rod(A,B,.85,.72,Face,9);
            Arm.Egg(B,V(.75),Face,9,6);
        }
        Arm.Egg({32,S*-14.3,-26.72},{2.65,1.07,1.12},Face,11,8,FRotator(12,14*S,0));
        auto* Sleeve=Part(S==1?TEXT("Needle"):TEXT("Hold"),Arm,Gran);
        Sleeve->SetRelativeLocation({0,S*17.,42});
        if(S==1){
            Clay Pin;
            Pin.Rod({30,-13,-27},{38,-23,-19},.47,.45,Dye(0xeba958));
            Part(TEXT("SewingPin"),Pin,Sleeve);
        }
        Clay Boot;
        Boot.Egg({4,0,5},{12,5.3,5},Dye(0x4a2d20));
        Part(S==1?TEXT("ShoeR"):TEXT("ShoeL"),Boot,Gran);
    }
    Needles.Egg({0,0,0},{12,16,5},Dye(0x9d3634));
    for(int I=0;I<8;++I)Needles.Rod({-6.,-9.+I*2.,3},{8,-8.+I*2.,4},.7,.7,Dye(0xd28377));
    Part(TEXT("Mending"),Needles,Land);

    Clay Fleece,Muzzle;
    auto* Animal=Pivot(TEXT("Sheep"),Land);
    Fleece.Egg({0,0,56},{51,29,32},White,14,9);
    FRandomStream G(Map.Seed+43);
    for(int I=0;I<138;++I)
    {
        V D=G.VRand();D.Z=FMath::Max(-.81,D.Z);
        Fleece.Egg(V(0,0,56)+D*V(43,23,27),V(G.FRandRange(8,13)),Dye(0xe9dfc7,G.FRandRange(.82,1.07)),7,4);
    }
    Fleece.Egg({-49,0,53},{7,6,12},White);
    // Leave curls standing proud of the short wool around the collar.
    FRandomStream Locks(Map.Seed+209);
    for(int I=0;I<410;++I)
    {
        V Unit=Locks.VRand();
        if(Unit.Z<-.65)continue;
        V P=V(0,0,56)+Unit*V(51,31,33);
        double W=Locks.FRandRange(2,5);
        Fleece.Egg(P,{W*1.24,W,W*1.28},Dye(0xe5d8bb,Locks.FRandRange(.77,1.14)),6,4);
    }
    Part(TEXT("Fleece"),Fleece,Animal);
    auto Dark=Dye(0x493933);
    Muzzle.Egg({4,0,0},{17,14,16},Dark,18,12);
    Muzzle.Egg({14,0,-7},{14,10,11},Dye(0x5f493e),16,10,FRotator(-25,0,0));
    Muzzle.Egg({23,0,-12},{6,8,5},Dye(0x342a28),14,8);
    Muzzle.Egg({17,0,-15},{9,8,5},Dye(0x8f705b),14,8);
    Muzzle.Egg({0,0,12},{16,15,7},White);
    for(int I=0;I<56;++I)
    {
        V Curl=Locks.VRand();
        Curl.Z=FMath::Abs(Curl.Z);
        Muzzle.Egg(V(0,0,12)+Curl*V(13,12,6),V(Locks.FRandRange(2,4.6)),Dye(0xe7d7b4,Locks.FRandRange(.78,1.16)),8,5);
    }
    Clay Eyes;
    for(int S:{-1,1}){
        Muzzle.Egg({26.8,S*4.,-11.7},{1.1,2.1,1.2},Dye(0x190f0c),8,5);
        Muzzle.Rod({27,0,-15},{23.6,S*5.,-16.5},.38,.23,Dye(0x2d201f),6);
        Muzzle.Egg({12.8,S*10.3,4.6},{3.9,2.1,1.1},Dye(0x765743),10,6);
        Eyes.Egg({13.7,S*10.5,0},{3,2.8,2.56},Dye(0x20120b),12,8);
        Eyes.Egg({15.3,S*12.,0},{1.84,1.92,2.1},Dye(0x935930),10,6);
        Eyes.Egg({16.1,S*12.58,0},{1.5,1.62,1},Dye(0x130d0d),10,6);
        Eyes.Egg({16.5,S*13.55,1.04},V(.48),Dye(0xfff7de),7,5);
    }
    auto* HeadWool=Part(TEXT("Muzzle"),Muzzle,Animal);
    Part(TEXT("LambEyes"),Eyes,HeadWool)->SetRelativeLocation({0,0,1.4});
    for(int S:{-1,1}){
        Clay Ear;
        Ear.Egg({0,S*8.,0},{5.2,12.6,3.8},Dark,12,7);
        Ear.Egg({2.7,S*9.,1.65},{2.8,9.1,2.2},Dye(0xb37862),12,7);
        Part(S>0?TEXT("EarR"):TEXT("EarL"),Ear,HeadWool)->SetRelativeLocation({0,S*11.,7});
    }
    for(int I=0;I<4;++I)
    {
        Clay Leg;
        Leg.Rod(V::ZeroVector,{0,0,-36},6,3.7,Dark);
        Leg.Egg({2,0,-36},{5,4.3,4},Dye(0x251d19));
        Part(FName(*FString::Printf(TEXT("Hoof%d"),I)),Leg,Animal)->SetRelativeLocation({I>1?30.:-30.,I%2?15.:-15.,40});
    }
    Clay Crockery;Bowl(Crockery);
    Part(TEXT("Bowl0"),Crockery,Land);Part(TEXT("Bowl1"),Crockery,Land);
    // The adult body has a pelvis, torso, separate legs, shoulders, hands and a camera grip.
    auto* Pelvis=Pivot(TEXT("Pelvis"),GetRootComponent());
    Clay Trunk;
    Trunk.Egg({0,0,30},{16,26,36},Dye(0x636437));
    Trunk.Egg({0,0,74},{11,10,14},Skin);
    Part(TEXT("Torso"),Trunk,Pelvis)->SetVisibility(false);
    for(int S:{-1,1}){
        Clay Leg;
        Leg.Rod({0,S*11.,0},{0,S*10.,-84},11,7,Dye(0x524131));
        Leg.Egg({5,S*10.,-86},{16,8,7},Dye(0x533525));
        Part(S==1?TEXT("LegR"):TEXT("LegL"),Leg,Pelvis)->SetVisibility(false);
    }
    MakeArms();
    Clay Can,Fill,Basket;
    Color Tin=Dye(0x527e77);
    Can.Rod({0,0,0},{0,0,2},11,11,Tin,24);
    for(int I=0;I<32;++I)
    {
        auto Edge=[](int N,double Z){double T=N*UE_PI/16.;return V(11*FMath::Cos(T),11*FMath::Sin(T),Z);};
        Can.Quad(Edge(I,0),Edge(I+1,0),Edge(I+1,21),Edge(I,21),Tin);
        Can.Rod(Edge(I,21),Edge(I+1,21),.72,.72,White,6);
    }
    Can.Rod({0,-9,5},{9,-26,23},4,2,Tin,12);
    Can.Rod({9,-26,23},{11,-30,26},2,4,Flax,10);
    Can.Rod({0,10,17},{-4,19,18},1.3,1.3,Tin);
    Can.Rod({-4,19,18},{-4,19,6},1.5,1.5,Tin);Can.Rod({-4,19,6},{0,10,3},1.3,1.3,Tin);
    Fill.Rod(V(0,0,0),V(0,0,1),10.8,10.8,Dye(0x5ca7b1),24);
    auto* Holder=Part(TEXT("Can"),Can,Eye);
    Part(TEXT("Fill"),Fill,Holder);
    // Shallow willow punnet. Weave alternate courses inside and outside
    // the uprights, then twist two lighter withies around the lip.
    auto Willow=[](double A,double Z,double Offset=0.){
        double R=8.+.42*Z+Offset;
        return V(R*FMath::Cos(A),R*FMath::Sin(A),Z);
    };
    Basket.Rod({0,0,-4},{0,0,-.45},6.17,7.61,Dye(0x704024),24);
    for(int I=0;I<48;++I){
        double A=I*UE_PI/24,B=(I+1)*UE_PI/24;
        if(I%2==0)Basket.Rod(Willow(A,-3.89),Willow(A,0),.23,.2,Dye(0xbc8348),6);
        for(int J=0;J<6;++J){
            double Z=-3.66+J*.62;
            auto Weave=[&](double T){return Willow(T,Z,.23*FMath::Cos(12*T+J*UE_PI));};
            Color Reed=Dye(J%3?0xd6a365:0xae7039,G.FRandRange(.83,1.12));
            Basket.Rod(Weave(A),Weave(B),.323,.326,Reed,6);
        }
    }
    for(int I=0;I<96;++I)for(int S:{-1,1}){
        auto Twist=[&](int K){
            double T=K*UE_PI/48;
            return Willow(T,S*.17*FMath::Sin(16*T),S*.18*FMath::Cos(16*T));
        };
        Basket.Rod(Twist(I),Twist(I+1),.248,.248,Dye(S>0?0xebc68a:0xc68f50),6);
    }
    // A low heap leaves the rim clear where the thumb rests.
    for(int Ring:{0,1,2}){
        int Count=Ring==0?12:Ring==1?6:3;
        double R=Ring==0?5.88:Ring==1?3.08:1.72;
        for(int I=0;I<Count;++I){
            double A=(I+.39*Ring)*2*UE_PI/Count;
            V P(R*FMath::Cos(A),R*FMath::Sin(A),.55+Ring*1.22+G.FRandRange(-.24,.24));
            uint32 Tint=I%3==0?0xe33949:I%3==1?0xc22142:0x971d3b;
            FRotator Turn(G.FRandRange(-70,70),I*137.5,G.FRandRange(-40,40));
            Raspberry(Basket,P,G.FRandRange(1.49,1.7),Tint,Turn);
        }
    }
    Part(TEXT("Basket"),Basket,Eye);
}
