#pragma once
#include "Clay.h"

namespace Farm
{
inline void ThrownBowl(Clay& M)
{
    // Turn up from the recessed base, over the rolled lip and back to the well.
    // Keep the bearing face flat and the soup contact between 7.53 and 8.2 cm.
    struct Band { double Radius,Z; uint32 Glaze; bool Dab=false; };
    constexpr Band Profile[]={
        {0,.45,0x836248},{4.6,.45,0x72533d},{4.9,0,0xa57a55},{5.6,0,0xb08a63},
        {5.74,.28,0xca9e73},{5.73,.46,0x92674a},{5.8,.63,0x634632},{6.,.8,0x203950},
        {7.1,2.3,0x294f6e},{7.66,3.36,0x305978},{8.,4.,0x345f80,true},
        {8.55,4.66,0x356387},{9.5,5.8,0x417599},{10.8,7.22,0x305774},
        {11.02,7.45,0x254d6a},{11.26,7.67,0xdec18c},{11.48,7.9,0x2a5476},
        {12.13,8.5,0x487d99},{12.3,8.78,0xcbb58c},{12.2,8.96,0xffebc6},
        {11.8,9.,0xe1c79e},{11.54,8.81,0x578da8},{11.1,8.2,0x294e72},
        {10.5,7.53,0x5087a7},{8.8,5.65,0x38698e},{7.,3.8,0x2c5876},
        {5.4,2.7,0x214360},{3.6,2.15,0x284e6a},{0,1.9,0x396988}
    };
    constexpr int Steps=72, Last=UE_ARRAY_COUNT(Profile)-1;
    const int Base=M.Points.Num();
    M.Add({0,0,Profile[0].Z},{0,0,-1},Dye(Profile[0].Glaze));
    for(int J=1;J<Last;++J){
        const Band& B=Profile[J];
        for(int I=0;I<Steps;++I){
            const double A=I*2.*UE_PI/Steps;
            const V Radial(FMath::Cos(A),FMath::Sin(A),0);
            auto Point=[&](const Band& Row){
                const double R=Row.Radius*(1.+.005*FMath::Sin(A*3.+.23*Row.Z));
                return Radial*R+V(0,0,Row.Z*(1.+.004*FMath::Cos(2.*A)));
            };
            const V P=Point(B);
            // Bisect the two profile directions so even narrow rims catch the light.
            const V Along=(P-Point(Profile[J-1])).GetSafeNormal()+(Point(Profile[J+1])-P).GetSafeNormal();
            const V Normal=(V(-Radial.Y,Radial.X,0)^Along).GetSafeNormal();

            // Twelve cream brush dabs, with a little drag on the trailing edge.
            Color C=Dye(B.Glaze);
            if(B.Dab){
                if(I%6==0)C=Dye(0xe4cea2);
                if(I%6==1)C=Dye(0x6c8692);
            }
            const double Flow=FMath::Sin(5.*A+.47*B.Z)+.52*FMath::Cos(11.*A-.31*B.Z);
            const float Gain=1.f+float(.065*Flow+.029*FMath::Sin(23.*A+1.4*B.Z));
            C.R*=Gain; C.G*=Gain; C.B*=Gain;
            M.Add(P,Normal,C);
        }
    }
    // Weld the seam and both poles. The decoration shares the Lit surface.
    const int Well=M.Add({0,0,Profile[Last].Z},{0,0,1},Dye(Profile[Last].Glaze));
    for(int I=0;I<Steps;++I){
        int A=Base+1+I,B=Base+1+(I+1)%Steps;
        M.Face(Base,B,A);
        for(int J=1;J<Last-1;++J,A+=Steps,B+=Steps){
            M.Face(A,B,B+Steps);
            M.Face(A,B+Steps,A+Steps);
        }
        M.Face(A,B,Well);
    }
}
}
