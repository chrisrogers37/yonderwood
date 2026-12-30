#pragma once
#include "Clay.h"

namespace LoftWindow
{
struct Opening { FVector Center; double Yaw,Width,Height; };
inline const Opening Windows[]={
    {{-82,-3424,485},0,46,90},
    {{-430,-3243,181},-90,86,110},{{-430,-2725,181},-90,86,110},
    {{-171,-3424,181},0,86,110},{{-171,-2544,181},180,86,110},
    {{83,-3890,160},0,75,92}
};
inline FName Leaf(int I,int S){return FName(S<0?TEXT("ShutterL"):TEXT("ShutterR"),I+1);}
inline const FName Closed(TEXT("Shut"));

inline Farm::Clay LinenPanels(double Seconds,double Open)
{
    Farm::Clay Fabric;
    for(double S:{-1.,1.}){
        auto At=[&](double U,double T){
            double Wave=FMath::Sin(Seconds*2.6-4*T+U+S);
            double Drift=Open*T*(9+6*Wave+3*FMath::Sin(Seconds*4+S+U*3));
            return FVector(S*(27+31*U+7*FMath::Sin(T*3)+Drift*.23),
                3*FMath::Sin(U*21)+Drift, -120*T+Drift*.17);
        };
        for(int I=0;I<18;++I)for(int J=0;J<12;++J){
            double U=I/18.,T=J/12.;
            auto A=At(U,T),B=At(U+1./18,T),C=At(U+1./18,T+1./12),D=At(U,T+1./12);
            auto Tint=Farm::Dye(J==10?0x8a6947:0xd5c49e);
            Fabric.Quad(A,B,C,D,Tint);
            Fabric.Quad(D,C,B,A,Tint);
        }
    }
    return Fabric;
}
}