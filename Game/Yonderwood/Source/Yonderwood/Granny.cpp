#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
struct Band { double Z, X, Depth, Width; };

// Elliptical cross sections are in centimetres in the joint's frame.
void Cloth(Clay& M,std::initializer_list<Band> Rows,Color Shade,double Folds=0,bool Apron=false)
{
    const int Count=56;
    int Row=0;
    for(auto R:Rows){
        for(int I=0;I<=Count;++I){
            double T=(I/double(Count)-.5)*(Apron?1.92:2*UE_PI);
            double Wavelet=FMath::Sin(13*T+R.Z*.013)+.45*FMath::Sin(21*T);
            double Radius=1+Folds*Wavelet;
            V N(FMath::Cos(T)/R.Depth,FMath::Sin(T)/R.Width,0);
            V P(R.X+FMath::Cos(T)*R.Depth*Radius,FMath::Sin(T)*R.Width*Radius,R.Z);
            int K=M.Add(P,N.GetSafeNormal(),Shade*float(.94+Folds*Wavelet*3.4));
            if(Row&&I){
                int A=K-Count-2;
                M.Face(A,A+1,K);M.Face(A,K,K-1);
            }
        }
        ++Row;
    }
}

// T falls from the neck to the hem. The tucked folds run down from
// each shoulder to the same point on the front of the wrap.
V WrapPoint(double A,double T)
{
    double C=FMath::Cos(A),S=FMath::Sin(A);
    double Shoulder=FMath::Sqrt(S*S+.008);
    double Fall=24.9-7.9*Shoulder+S;
    double Tuck=T+.44*Shoulder;
    double Fold=.62*FMath::Sin(19*Tuck)*FMath::Sin(UE_PI*T)
        +.38*FMath::Cos(11*A+2.1*T)*T+.84*FMath::Exp(-Sq((T-.10)/.077));
    double Depth=8.36+10.94*FMath::Sin(1.64*T)+Fold;
    double Width=9.24+17.58*(1.-FMath::Pow(1.-T,4.6))-.51*T*T+Fold;
    return {.8+C*Depth,S*Width,52.4-T*Fall+.43*FMath::Sin(5*A+.62)*T};
}

void Shawl(Clay& M)
{
    constexpr int Around=116,Rows=54;
    const Color Moss=Dye(0x627358),Lichen=Dye(0x94a07a),Hem=Dye(0x394e42);
    for(int J=0;J<=Rows;++J)for(int I=0;I<=Around;++I){
        double A=(2.*I/Around-1)*UE_PI,T=J/double(Rows);
        V Along=WrapPoint(A+.003,T)-WrapPoint(A-.003,T);
        V Down=WrapPoint(A,FMath::Min(1.,T+.003))-WrapPoint(A,FMath::Max(0.,T-.003));
        V N=(Down^Along).GetSafeNormal();
        double Depth=.82+.12*FMath::Sin(19*(T+.44*FMath::Abs(FMath::Sin(A))))+.11*FMath::Cos(A*5+T);
        Color Yarn=Moss*float(Depth);
        if(J==1||J==Rows-1||J==Rows-7)Yarn=Lichen;
        else if(J>=Rows-6||J==0||J==4)Yarn=Hem;
        int K=M.Add(WrapPoint(A,T),N,Yarn);
        if(I&&J){int B=K-Around-2;M.Face(B,K,B+1);M.Face(B,K-1,K);}
    }
    // Herringbone stitches sit on the drape and follow its curved edge.
    for(int I=-16;I<16;++I){
        const double A=I*.097;
        auto Stitch=[&](double U,double T){
            return WrapPoint(U,T)+V(FMath::Cos(U),FMath::Sin(U),.15)*.19;
        };
        V P=Stitch(A,.913),Q=Stitch(A+.048,.956);
        M.Rod(P,Q,.098,.133,Dye(0xd4b984),5);
        M.Rod(Q,Stitch(A+.091,.913),.123,.092,Dye(0xb59864),5);
    }
    M.Finish(.1f);
    // A tarnished brass pin with a green stone, set high above the table.
    V Pin=WrapPoint(0,.68)+V(.36,0,0);
    M.Egg(Pin,{.74,2.44,2.79},Dye(0x83613e),24,12);
    M.Egg(Pin+V(.35,0,0),{.63,2.12,2.44},Dye(0xd6b875),24,12);
    M.Egg(Pin+V(.71,0,0),{.58,1.44,1.74},Dye(0x455c50),20,10);
    M.Egg(Pin+V(1.21,-.43,.54),{.11,.24,.33},Dye(0xaab59c),10,6);
}

}

void Portrait(Clay& Head,Clay& Lids,Clay& Lights,Clay& Brows);
void SilverPlait(Clay& Braid);

void AWalker::DressGran()
{
    auto* Root=Land->GetOwner();
    auto* Gran=Parts.FindChecked(TEXT("Gran")).Get();
    auto Mount=[&](FName Name,Clay& Form,bool Textile=false){
        auto* Item=Form.Mount(Root,Textile?Handwork:Lit,Gran,true,Textile);
        Parts.Add(Name,Item);return Item;
    };
    Clay Torso,Skirt,Apron,Head,Lids,Glints,Brows,Braid;
    auto Wool=Dye(0x495e50),Flax=Dye(0xd3bf9b),Bark=Dye(0x795741);
    Cloth(Torso,{{-4,0,16,17},{10,0,13,14},{22,1,14,16},{35,1,16,18},{44,0,13,18},{48,0,8,10}},Wool,.018);
    Cloth(Torso,{{4,1,16,16},{14,2,15,16},{26,2,15.3,17},{36,2,15.8,17}},Flax,.026,true);
    Cloth(Torso,{{4,0,16.3,17.5},{10,0,15.4,16.4}},Bark);
    Cloth(Torso,{{49,0,9.3,10.5},{52,0,8.62,9.5},{53.2,0,7.43,7.8},{53.25,0,5.8,5.9}},Flax,.036);
    Shawl(Torso);
    Torso.Rod({0,0,44},{2,0,60},7.15,5.92,Dye(0xc48e6e),16);
    Cloth(Skirt,{{-83,0,28,31},{-65,0,25,28},{-29,1,20,22},{3,0,16.8,17.7}},Bark,.051);
    Cloth(Skirt,{{-73,0,29,32},{-39,1,24,27},{8,0,17,18}},Flax,.048,true);
    for(int I=0;I<2;++I)Cloth(Skirt,{{-69.+4*I,0,29.4,32.3},{-68.+4*I,0,29.3,32.2}},Wool,.048,true);
    Cloth(Apron,{{-51,13,30,26},{-19,12,30,24},{-4,12,30,23},{5,9,22,20}},Bark,.043);
    Cloth(Apron,{{-44,13,31.5,26},{-9,13,31.5,25},{1,13,30,22},{7,12,22,20},{8,1,15,18}},Flax,.044,true);
    Apron.Egg({17,0,2},{23,18,5.6},Flax,19,9);
    for(int I=0;I<2;++I)Cloth(Apron,{{-40.+4*I,13,32,27},{-39.+4*I,13,32,27}},Wool,.046,true);
    Skirt.Finish(.1f);
    Apron.Finish(.1f);
    Mount(TEXT("Bodice"),Torso,true);
    Mount(TEXT("Skirt"),Skirt,true);
    Mount(TEXT("Apron"),Apron,true);
    Portrait(Head,Lids,Glints,Brows);
    auto* Neck=Mount(TEXT("Head"),Head);
    Neck->SetRelativeLocation({3,0,55});
    Parts.Add(TEXT("GranBrows"),Brows.Mount(Root,Lit,Neck,false));
    auto* Gaze=Lids.Mount(Root,Lit,Neck,false);
    Parts.Add(TEXT("Gaze"),Gaze);
    Gaze->SetRelativeLocation({0,0,9.2});
    Glints.Mount(Root,Glow,Gaze,false);
    SilverPlait(Braid);
    Mount(TEXT("Braid"),Braid);
}

void AWalker::PrepareEtta()
{
    auto* Root=Land->GetOwner();
    auto Part=[&](FName Name,Clay& Mesh,USceneComponent* Parent){
        auto* C=Mesh.Mount(Root,Lit,Parent);
        Parts.Add(Name,C);return C;
    };
    const Color Face=Dye(0xc69070),Wool=Dye(0x495e50),White=Dye(0xd4c29e);
    Clay Needles;
    auto* Gran=NewObject<USceneComponent>(Root);
    Gran->SetupAttachment(Land);
    Gran->RegisterComponent();
    Parts.Add(TEXT("Gran"),Gran);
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
}
