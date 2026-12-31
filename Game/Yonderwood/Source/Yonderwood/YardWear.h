#pragma once
#include "Clay.h"
#include "Valley.h"

namespace Farm::YardWear
{
// Top lies at the unworn ends. Hollow out the tread between the jambs
// and soften the outside lip where boots drag over it.
inline void Sill(Clay& Wood,V Top,double Span,double Depth)
{
    const V Across(0,1,0),Up(0,0,1);
    const Color Heart=Dye(0x66452f),Rubbed=Dye(0xb18a59);
    V Previous[6];
    for(int I=-10;I<=10;++I){
        const double T=I*.1;
        const double Wear=1-Ease(.19,.9,FMath::Abs(T+.07));
        V P=Top+Across*(T*Span)-Up*(Wear*.53);
        const double Lip=1.3+Wear*2+.31*FMath::Cos(4.*I);
        V Row[]={P+V(-Depth,0,-4),P+V(-Depth,0,-.91),P+V(-Depth+Lip,0,0),
                 P+V(Depth-1,0,0),P+V(Depth,0,-.78),P+V(Depth,0,-4)};
        const Color Tone=FMath::Lerp(Heart,Rubbed,float(.74*Wear));
        for(int J=0;J<6;++J){
            if(I>-10 && J<5){
                const float Gain=J==2?1.f:J==1?1.26f:J==3?.8f:.62f;
                Wood.Quad(Previous[J],Previous[J+1],Row[J+1],Row[J],Lumber(Tone*Gain,Across));
            }
            Previous[J]=Row[J];
        }
    }
    for(double S:{-1.,1.}){
        for(double X:{-.51,.49}){
            V Pin=Top+V(X*Depth,S*Span*.85,-.36);
            Wood.Rod(Pin,Pin+Up*.51,1.51,1.32,Surface(Dye(0x493d31),.83f),7);
        }
        // Splits taper inwards from the end grain.
        for(int I=-2;I<=2;++I){
            V Start=Top+V((I*.23+S*.06)*Depth,S*Span*.96,.09);
            V Tip=Start-V(.55,S*Span*(.19+.055*I),.08);
            Wood.Tri(Start,Tip,Start+V(.84*S,0,0),Lumber(Dye(0x483222),Across));
        }
    }
}

// Flattened stems use two faces each, with a crease at the broken end.
// Pockets sit on one local plane, clear of the step edges.
inline void Chaff(Clay& Straw,FRandomStream& G,V Center,double RX,double RY,int Count)
{
    constexpr uint32 Husk[]={0xb89252,0x926735,0xd3b273,0x9e8047,0xc4a165};
    for(int I=0;I<Count;++I){
        const double Angle=G.FRandRange(-1.3,1.3);
        const V Direction(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const V Side(-Direction.Y,Direction.X,0);
        V P=Center+V(G.FRandRange(-RX,RX),G.FRandRange(-RY,RY),G.FRandRange(.09,.31));
        V Bend=P+Direction*G.FRandRange(3,13)+V(0,0,G.FRandRange(.19,.66));
        V End=Bend+Direction*G.FRandRange(2,6)+Side*G.FRandRange(-1,1);
        End.Z=P.Z;
        Color Hue=Dye(Husk[I%5],G.FRandRange(.71,1.12));
        Straw.Quad(P-Side*.28,Bend-Side*.36,Bend+Side*.36,P+Side*.28,Hue);
        Straw.Tri(Bend-Side*.36,End,Bend+Side*.36,Surface(Hue*.73f,1.f));
    }
}
}
