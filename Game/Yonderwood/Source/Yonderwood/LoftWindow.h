#pragma once
#include "BreezeResponse.h"
#ifndef YONDERWOOD_LINEN_ONLY
#include "Clay.h"
#endif

namespace LoftWindow
{
// Generate the same two-sided folds for a window at any yaw. Each row
// shares one displacement, from a fixed rod to the free hem.
template<class Point,class Emit>
inline void LinenQuads(double Seconds,double Open,double Yaw,Emit Quad)
{
    const auto Air=Farm::BreezeResponse::Read(Farm::ValleyAir::Sample(Seconds));
    const auto Pair=Farm::BreezeResponse::Curtain(Air,Open,Yaw);
    constexpr int Columns=18,Rows=12;
    double Folds[Columns+1],Curve[Rows+1];
    for(int I=0;I<=Columns;++I)Folds[I]=3*std::sin(I/double(Columns)*21);
    for(int J=0;J<=Rows;++J)Curve[J]=7*std::sin(J/double(Rows)*3);

    for(double S:{-1.,1.}){
        struct Row {double X,Y,Z;} Shape[Rows+1];
        for(int J=0;J<=Rows;++J){
            const double T=J/double(Rows),Drift=Pair.Drift(S,T);
            Shape[J]={27+Curve[J]+Drift*.23,Drift,-120*T+Drift*.17};
        }
        auto At=[&](int I,int J){
            const Row& R=Shape[J];
            return Point(S*(R.X+31.*I/Columns),Folds[I]+R.Y,R.Z);
        };
        for(int I=0;I<Columns;++I)for(int J=0;J<Rows;++J){
            const auto A=At(I,J),B=At(I+1,J),C=At(I+1,J+1),D=At(I,J+1);
            const bool Stripe=J==10;
            Quad(A,B,C,D,Stripe);
            Quad(D,C,B,A,Stripe);
        }
    }
}

#ifndef YONDERWOOD_LINEN_ONLY
struct Opening { FVector Center; double Yaw,Width,Height; };
inline const Opening Windows[]={
    {{-82,-2544,485},180,46,90},
    {{-430,-3243,181},-90,86,110},{{-430,-2725,181},-90,86,110},
    {{-171,-3424,181},0,86,110},{{-171,-2544,181},180,86,110},
    {{83,-3890,160},0,75,92}
};
inline FName Leaf(int I,int S){return FName(S<0?TEXT("ShutterL"):TEXT("ShutterR"),I+1);}

inline Farm::Clay LinenPanels(double Seconds,double Open)
{
    Farm::Clay Fabric;
    const auto Band=Farm::Dye(0x8a6947),Linen=Farm::Dye(0xd5c49e);
    LinenQuads<FVector>(Seconds,Open,Windows[0].Yaw,
        [&](FVector A,FVector B,FVector C,FVector D,bool Stripe){
            Fabric.Quad(A,B,C,D,Stripe?Band:Linen);
        });
    return Fabric;
}
#endif
}
