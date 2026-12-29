#pragma once
#include "Clay.h"

namespace Farm
{
inline void WateringTin(Clay& Can)
{
    // Spin the folded base, pressed ribs and rolled edge as one sheet.
    // Keep the roll centred on (r=11, z=21) for the lake dip. The return
    // down the inside leaves room for the separate 10.8 cm water disc.
    struct Fold { double R,Z,Radial,Up; uint32 Paint; };
    constexpr Fold Sheet[]={
        {11,0,.8,-.6,0x394f4c},{11.24,.23,1,0,0x817861},
        {11.24,.65,1,0,0x948568},{11,.85,.8,.6,0x385853},
        {11,2.3,1,0,0x446963},{11,3.1,1,0,0x355550},
        {11.16,3.36,.8,-.6,0x50746c},{11.16,3.58,.8,.6,0x709287},
        {11,3.82,1,0,0x527e77},{11,11,1,0,0x58857c},
        {11,17,1,0,0x4c756e},{11,17.32,1,0,0x375853},
        {11.16,17.58,.8,-.6,0x50746c},{11.16,17.8,.8,.6,0x709287},
        {11,18.04,1,0,0x527e77},{11,20.28,1,0,0x324c49},
        {11.51,20.49,.707,-.707,0x8c7859},{11.72,21,1,0,0xc1a980},
        {11.51,21.51,.707,.707,0xe0caa1},{11,21.72,0,1,0xead6ae},
        {10.49,21.51,-.707,.707,0xc6b18a},{10.28,21,-1,0,0x95805e},
        {10.49,20.49,-.707,-.707,0x685c49},{10.94,20.28,-1,0,0x2e4945},
        {10.94,18,-1,0,0x43665e},{10.94,2,-1,0,0x203e3d}
    };
    constexpr int Sides=32;
    const V Up(0,0,1);
    const Color Tarnish=Dye(0x766447),Brass=Dye(0xc1a171),Tin=Dye(0x527e77);
    const int Bottom=Can.Add({0,0,0},-Up,Dye(0x344945));
    const int Floor=Can.Add({0,0,2},Up,Dye(0x37524e));
    int Last=INDEX_NONE;
    for(const Fold& F:Sheet){
        const int Row=Can.Points.Num();
        for(int I=0;I<Sides;++I){
            const double A=2*UE_PI*I/Sides;
            const V Out(FMath::Cos(A),FMath::Sin(A),0);
            const double Patina=.07*FMath::Sin(3*A+.25*F.Z)+.04*FMath::Cos(7*A-F.Z);
            Color C=Dye(F.Paint,1.+Patina);
            // Paint wears through first on projecting folds, particularly
            // beside the seam. Keep the broad painted panels quiet.
            if(F.R>11.1 && (I==14 || I==20 || (I==18 && F.Z<4)))
                C=FMath::Lerp(C,Tarnish,.6f);
            Can.Add(Out*F.R+Up*F.Z,Out*F.Radial+Up*F.Up,C);
        }
        for(int I=0;I<Sides;++I){
            const int J=(I+1)%Sides;
            if(Last==INDEX_NONE)Can.Face(Bottom,Row+J,Row+I);
            else{
                Can.Face(Last+I,Last+J,Row+J);
                Can.Face(Last+I,Row+J,Row+I);
            }
        }
        Last=Row;
    }
    for(int I=0;I<Sides;++I)Can.Face(Floor,Last+I,Last+(I+1)%Sides);

    // Lap seam on the near side, with pairs of peened heads.
    Can.Rod({-10.98,0,.7},{-10.98,0,20.4},.19,.19,Dye(0x416660),6);
    for(double Z:{2.,5.,16.,19.})
        Can.Rod({-10.94,.57,Z},{-11.16,.57,Z},.32,.22,Brass,8);

    const V Root(0,-9,5),Neck(9,-26,23),Rose(11,-30,26);
    const V Stem=(Neck-Root).GetSafeNormal(),Axis=(Rose-Neck).GetSafeNormal();
    Can.Rod(Root,Neck,4,2,Tin,12);
    Can.Rod(Root+Stem*5.,Root+Stem*5.6,3.85,3.72,Dye(0x385854),12);
    Can.Rod(Neck-Stem*.7,Neck,2.21,2.25,Tarnish,12);
    Can.Rod(Neck,Rose,2,4,Dye(0xb28f5c),16);
    Can.Rod(Rose-Axis*.56,Rose-Axis*.12,3.92,4,Brass,16);
    // Dark punched dots on the spray plate. Keep the spray origin at Rose.
    V U,W;
    Axis.FindBestAxisVectors(U,W);
    W=Axis^U;
    for(int I=0;I<18;++I){
        const double T=2*UE_PI*I/(I<12?12:6);
        const V P=Rose+Axis*.035+(U*FMath::Cos(T)+W*FMath::Sin(T))*(I<12?2.88:1.42);
        const int Start=Can.Points.Num();
        for(int J=0;J<6;++J){
            const double A=J*UE_PI/3;
            Can.Add(P+(U*FMath::Cos(A)+W*FMath::Sin(A))*.2,Axis,Dye(0x42392e));
            if(J>=2)Can.Face(Start,Start+J-1,Start+J);
        }
    }

    // Riveted sockets and rubbed grip. Keep both elbows and the full
    // 1.5 cm grip radius fixed to the hand pose.
    for(double Z:{3.,17.}){
        Can.Rod({0,10.45,Z},{0,11.32,Z},2.44,2.2,Dye(0x395953),12);
        for(double X:{-1.76,1.76})
            Can.Rod({X,11.24,Z},{X,11.51,Z},.32,.22,Brass,8);
    }
    Can.Rod({0,10,17},{-4,19,18},1.3,1.3,Tin);
    Can.Rod({-4,19,18},{-4,19,6},1.5,1.5,Dye(0x68867a));
    Can.Rod({-4,19,6},{0,10,3},1.3,1.3,Tin);
}
}
