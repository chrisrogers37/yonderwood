#pragma once
#include "Clay.h"

namespace Farm::MedievalExterior
{
// A trowel scar with a broken lip. Keep the seed local to this panel.
inline void Lime(Clay& M,V Origin,V Out,double Width,double Height,Color Base,int32 Seed)
{
    if(Width<=0 || Height<=0)return;
    FRandomStream Wear(Seed);
    const V Up(0,0,1), Across=Up^Out;
    constexpr int Count=20;
    const double Tilt=Wear.FRandRange(-.24f,.24f);
    const int Center=M.Add(Origin+Out*.46,Out,Surface(Base*.78f,Base.A));
    V Rim[Count];
    for(int I=0;I<Count;++I){
        const double Angle=(I+Wear.FRandRange(-.28f,.28f))*2*UE_PI/Count;
        const double R=Wear.FRandRange(.54f,1.f);
        const double X=R*FMath::Cos(Angle), Y=R*FMath::Sin(Angle);
        Rim[I]=Across*(Width*.48*X)+Up*(Height*.45*(Y+Tilt*X));
        M.Add(Origin+Rim[I]+Out*.32,Out,Surface(Base*Wear.FRandRange(.84f,1.02f),Base.A));
    }
    for(int I=0;I<Count;++I){
        const int J=(I+1)%Count;
        M.Face(Center,Center+1+I,Center+1+J);
        M.Quad(Origin+Rim[I]*1.04-Out*.1,Origin+Rim[J]*1.04-Out*.1,
               Origin+Rim[J]+Out*.32,Origin+Rim[I]+Out*.32,Surface(Base*.94f,Base.A));
    }
}

// The smith draws the iron narrow, then flares it again under the last rivet.
inline void Strap(Clay& M,V Origin,V Out,V Along,double Length,double Width)
{
    if(Length<=0 || Width<=0)return;
    const V Across=Out^Along;
    const double Gauge=FMath::Min(Width,Length*.24);
    const double Depth=Gauge*.145;
    const Color Iron=Surface(Dye(0x413c38),.84f),Edge=Surface(Dye(0x302b28),.84f);
    auto Point=[&](double X,double Y){return Origin+Along*(Length*X)+Across*(Width*Y);};
    const double Profile[][3]={{0,-.38,.38},{.19,-.35,.36},{.69,-.18,.21},
                               {.82,-.31,.33},{.91,-.19,.16},{1,-.035,.035}};
    const V Back=Out*(-.12*Depth), Front=Out*Depth;
    V Low=Point(0,-.38), High=Point(0,.38);
    M.Quad(High+Back,Low+Back,Low+Front,High+Front,Edge);
    for(int I=1;I<int(UE_ARRAY_COUNT(Profile));++I){
        const V A=Point(Profile[I][0],Profile[I][1]), B=Point(Profile[I][0],Profile[I][2]);
        M.Quad(Low+Front,A+Front,B+Front,High+Front,Iron);
        M.Quad(Low+Back,A+Back,A+Front,Low+Front,Edge);
        M.Quad(B+Back,High+Back,High+Front,B+Front,Edge);
        Low=A; High=B;
    }
    M.Quad(Low+Back,High+Back,High+Front,Low+Front,Edge);
    const V Pin=Origin+Along*(Gauge*.18)+Out*Depth;
    M.Rod(Pin-Across*(Width*.5),Pin+Across*(Width*.5),Gauge*.18,Gauge*.18,Iron);
    for(double X:{.24,.53,.82}){
        const V P=Point(X,0);
        M.Rod(P+Front*.8,P+Front*1.72,Gauge*.107,Gauge*.07,Surface(Dye(0x716456),.84f),6);
    }
}

inline void Peg(Clay& M,V Origin,V Out,double Radius)
{
    if(Radius<=0)return;
    M.Rod(Origin-Out*(Radius*.24),Origin+Out*(Radius*.38),Radius,Radius*.86,
          Surface(Dye(0xa47b50),.5f),8);
}
}
