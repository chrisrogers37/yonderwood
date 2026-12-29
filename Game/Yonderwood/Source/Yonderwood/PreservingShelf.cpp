#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
const V Up(0,0,1);
V Around(double A){return {-FMath::Cos(A),-FMath::Sin(A),0};}

// Follow the potter's profile from the foot up to the lip, then down
// inside the bowl. Each band carries its own slip or glaze.
struct Band {double Radius,Height; uint32 Glaze;};
void ThrowPot(Clay& M,TConstArrayView<Band> Profile)
{
    constexpr int Sides=48;
    for(int I=0;I<Sides;++I){
        V A=Around(I*2.*UE_PI/Sides),B=Around((I+1)*2.*UE_PI/Sides);
        for(int J=1;J<Profile.Num();++J){
            auto P=Profile[J-1],Q=Profile[J];
            V Low=Up*P.Height,High=Up*Q.Height;
            if(Q.Radius==0)M.Tri(Low+A*P.Radius,Low+B*P.Radius,High,Dye(P.Glaze));
            else M.Quad(Low+A*P.Radius,Low+B*P.Radius,High+B*Q.Radius,High+A*Q.Radius,Dye(P.Glaze));
        }
    }
}

// The same painted sprig curves around the sloped bowl and the jar's label.
void BerryMark(Clay& M,double Angle,double Radius,double Height,double Slope)
{
    auto Dab=[&](double X,double Y,double W,double H,double Tilt,uint32 Tint){
        auto Paint=[&](double U,double Z){
            return Around(Angle+U/Radius)*(Radius+Z*Slope+.06)+Up*(Height+Z);
        };
        auto Edge=[&](int I){
            double T=I*UE_PI/6.,U=W*FMath::Cos(T);
            return Paint(X+U,Y+H*FMath::Sin(T)+Tilt*U);
        };
        for(int I=0;I<12;++I)M.Tri(Paint(X,Y),Edge(I),Edge(I+1),Dye(Tint));
    };
    Dab(-1.5,2.35,1.47,.63,-.28,0x476343);
    Dab(1.3,2.32,1.22,.59,.36,0x678045);
    Dab(-1.42,.23,1.38,1.26,0,0x9d1130);
    Dab(1.42,.29,1.33,1.28,0,0xcc2139);
    Dab(.03,-1.99,1.2,1.13,0,0xb31636);
}

void MixingBowl(Clay& M)
{
    constexpr uint32 Cream=0xffeac4,Red=0xb91c35;
    const Band Bowl[]={{7.6,0,0xc68e5a},{7.8,.8,Red},{7.7,1.5,Cream},{9.8,2.5,Cream},
        {11.4,4.4,Cream},{14.4,11.9,Red},{15.1,12.2,Red},{15.25,13.1,Cream},
        {14.9,13.6,Red},{14,13.6,Red},{13.55,13.15,Cream},{13.3,11.6,Cream},
        {10.5,5.2,0xf2d8ac},{8.3,3.6,0xf2d8ac},{5,3.2,0xf2d8ac},{0,3.2,0}};
    ThrowPot(M,Bowl);
    for(int I=0;I<8;++I)BerryMark(M,I*UE_PI/4.,12.9,8.15,.4);
    for(int S:{-1,1}){
        auto Ear=[&](int I){
            double T=I*UE_PI/12.;
            return V(4.9*FMath::Cos(T),S*(12.8+6.8*FMath::Sin(T)),11.8+1.6*FMath::Sin(T));
        };
        for(int I=0;I<12;++I)M.Rod(Ear(I),Ear(I+1),1.03,1.03,Dye(Red),8);
    }
}

void FreshBerries(Clay& M)
{
    FRandomStream Fruit(441);
    const uint32 Reds[]={0xe33949,0xc22142,0x971d3b};
    // Only model the berries on the surface. The dark fruit below follows
    // the slope of the pile, supporting the middle as well as the outer ring.
    M.Rod(Up*11.95,Up*17.4,12.75,.9,Dye(0x801633),32);
    for(int Ring=0;Ring<=4;++Ring){
        int Count=FMath::Max(1,6*Ring);
        for(int I=0;I<Count;++I){
            V P=Around(2.*UE_PI*I/Count+Ring*1.35)*(2.88*Ring)
                +Up*(18.18-1.25*Ring+Fruit.FRandRange(-.3,.3));
            FRotator Tilt(Fruit.FRandRange(-59,59),I*71.,Ring*37.);
            Raspberry(M,P,1.63,Reds[Fruit.RandRange(0,2)],Tilt);
        }
    }
}

void TiedJar(Clay& M)
{
    constexpr uint32 Ruby=0x981435,Jam=0xb71837,Label=0xffdfac;
    const Band Jar[]={{9,0,0x65142b},{10.5,.7,Ruby},{11.5,2.4,Jam},{11.5,5.8,0xda964b},
        {11.5,6.3,Label},{11.5,14.4,0xda964b},{11.5,14.9,Jam},{11.3,16.8,Ruby},
        {10.4,18.2,Ruby},{8.6,19.6,Ruby},{8.6,23,0}};
    ThrowPot(M,Jar);
    BerryMark(M,0,11.5,10.3,0);

    // Pleated linen flares below the string. A red checked hem follows the folds.
    int Start=M.Points.Num();
    auto Cap=[](int I,int J){
        double A=I*UE_PI/24.,Ripple=FMath::Cos(A*12.);
        double Flare=FMath::Max(0.,3.-J)/3.;
        const double R[]={12.7,12.4,11.8,9.2,10.4,10.4,9.6};
        const double Z[]={17.6,18.3,19.2,21.8,22.9,24.6,25.2};
        return Around(A)*(R[J]+.73*Flare*Ripple)+Up*(Z[J]+Flare*(.63*FMath::Sin(A*4)+.34*Ripple));
    };
    Color Twine=Dye(0xb37630);
    for(int I=0;I<48;++I){
        for(int J=0;J<6;++J){
            int Checks=(I/2)%2+(J==1||J==4);
            M.Quad(Cap(I,J),Cap(I+1,J),Cap(I+1,J+1),Cap(I,J+1),
                   Dye(Checks==2?0xa31934:Checks?0xe07164:0xffedcb));
        }
        M.Tri(Cap(I,6),Cap(I+1,6),Up*25.65,Dye(0xffedcb));
        M.Rod(Cap(I,3),Cap(I+1,3),.61,.61,Twine,6);
    }
    V Knot(-10.85,0,21.85);
    M.Egg(Knot,{1.24,1.3,1.14},Twine);
    for(int S:{-1,1}){
        auto Loop=[&](int I){
            double T=I*UE_PI/8.;
            return Knot+V(-.25*FMath::Sin(T),S*3.2*(1.-FMath::Cos(T)),1.6*FMath::Sin(T)+.38*(1.-FMath::Cos(T)));
        };
        for(int I=0;I<16;++I)M.Rod(Loop(I),Loop(I+1),.37,.37,Twine,6);
        V Bend(-13.4,S*2.9,18.1);
        M.Rod(Knot,Bend,.43,.42,Twine,6);
        M.Rod(Bend,{-13.1,S*4.1,14.5+S},.42,.29,Twine,6);
    }
    M.Finish(.2f,Start);
}
}

void AWalker::PrepareShelf()
{
    auto Stage=[&](FName Name,Clay& M){
        auto* Part=M.Mount(Land->GetOwner(),Handwork,Land,true,true);
        Part->SetRelativeLocation({174,-2984,114});
        Parts.Add(Name,Part);
    };
    Clay Bowl,Jar;
    MixingBowl(Bowl);
    Stage(TEXT("PreserveDish"),Bowl);
    FreshBerries(Bowl);
    Stage(TEXT("PreserveFruit"),Bowl);
    TiedJar(Jar);
    Stage(TEXT("PreserveJar"),Jar);
    auto* Packed=Jar.Mount(Land->GetOwner(),Handwork,Eye,false,true);
    Packed->SetVisibility(false);
    Parts.Add(TEXT("CarryJam"),Packed);
    ShowShelf();
}

void AWalker::ShowShelf()
{
    const bool Waiting=Day.Jam.Waiting(),Ready=Day.Jam.Ready();
    Parts.FindChecked(TEXT("PreserveDish"))->SetVisibility(!Waiting&&!Ready);
    Parts.FindChecked(TEXT("PreserveFruit"))->SetVisibility(Waiting);
    Parts.FindChecked(TEXT("PreserveJar"))->SetVisibility(Ready);
}
