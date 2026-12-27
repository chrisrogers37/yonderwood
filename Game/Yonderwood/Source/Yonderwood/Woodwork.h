#pragma once
#include "Clay.h"

namespace Farm
{
// A planed board with the long edges eased on both faces. The bevels
// pick up lamplight and leave a narrow shadow between neighbouring boards.
inline void EasedBoard(Clay& M,V Center,V HalfLength,V HalfWidth,double Thickness,Color Stain)
{
    V Grain=HalfLength.GetSafeNormal(), Across=HalfWidth.GetSafeNormal();
    V Normal=Across^Grain;
    const double W=HalfWidth.Size(),H=Thickness*.5,Bevel=.52;
    const double Edge[][2]={{W-Bevel,H},{-W+Bevel,H},{-W,H-Bevel},{-W,-H+Bevel},
                            {-W+Bevel,-H},{W-Bevel,-H},{W,-H+Bevel},{W,H-Bevel}};
    V Rim[8];
    for(int I=0;I<8;++I)Rim[I]=Across*Edge[I][0]+Normal*Edge[I][1];
    V A=Center-HalfLength,B=Center+HalfLength;
    Color End=Surface(Stain*.77f,.8f);
    for(int I=0;I<8;++I){
        int K=(I+1)%8;
        float Wear=I%2?1.24f:I%4?.64f:1.f;
        M.Quad(A+Rim[I],B+Rim[I],B+Rim[K],A+Rim[K],Lumber(Stain*Wear,Grain));
        M.Tri(A,A+Rim[I],A+Rim[K],End);
        M.Tri(B,B+Rim[K],B+Rim[I],End);
    }
}

// A hewn post with a slight bow, tool marks and clipped corners.
inline void Hew(Clay& M,FRandomStream& G,V Start,V End,double W,double T,Color Stain)
{
    V Dir=(End-Start).GetSafeNormal();
    V Up=FMath::Abs(Dir.Z)>.92?V(0,1,0):V(0,0,1);
    V L=(Dir^Up).GetSafeNormal(),R=L^Dir;
    V Ends[8],Prev[8];
    const double Edge[][2]={{1,.72},{.72,1},{-.75,1},{-1,.73},{-1,-.72},{-.72,-1},{.74,-1},{1,-.76}};
    int Cuts=FMath::Max(3,FMath::RoundToInt((End-Start).Size()/26.));
    for(int J=0;J<=Cuts;++J){
        double F=J/double(Cuts);
        V P=FMath::Lerp(Start,End,F)+L*FMath::Sin(5*F)*1.34+R*FMath::Sin(4*F)*.66;
        for(int I=0;I<8;++I){
            Ends[I]=P+L*Edge[I][0]*W*G.FRandRange(.44,.55)+R*Edge[I][1]*T*G.FRandRange(.45,.54);
        }
        for(int I=0;I<8;++I){
            int K=(I+1)%8;
            if(J)M.Quad(Prev[I],Ends[I],Ends[K],Prev[K],Lumber(Stain*float(I%2?1.08:.92),Dir));
            if(!J||J==Cuts)M.Tri(Ends[I],Ends[K],P,Surface(Stain*.74f,.5f));
        }
        for(int I=0;I<8;++I)Prev[I]=Ends[I];
    }
}

// Unequal courses with recessed joints. Each exposed face has its own arris.
inline void Rubble(Clay& M,FRandomStream& G,V Start,V U,V Vt,V Out,double Length,double Height,int Courses)
{
    const uint32 Hues[]={0x736658,0x877963,0x787060,0x928470,0x807460,0x6e685e,0x978974};
    double DH=Height/Courses;
    V Mortar=Start+Out*3;
    M.Quad(Mortar,Mortar+U*Length,Mortar+U*Length+Vt*Height,Mortar+Vt*Height,Surface(Dye(0x50493c),.5f));
    for(int J=0;J<Courses;++J){
        double At=0;
        while(At<Length-.05){
            double Spacing=FMath::Min(Length-At,double(G.FRandRange(DH*1.15,DH*2.58)));
            if(Length-At-Spacing<DH*.75)Spacing=Length-At;
            V Mid=Start+U*(At+Spacing*.5)+Vt*((J+.5)*DH);
            V Half=U*(Spacing*.5-.24),Rise=Vt*(DH*.5-.22);
            V Top=Mid+Out*G.FRandRange(9,14);
            V A[8],B[8];
            Color Hue=Dye(Hues[G.RandRange(0,6)],G.FRandRange(.72,1.17));
            for(int I=0;I<8;++I){
                double T=(I+.5)*UE_PI/4.,X=FMath::Cos(T),Y=FMath::Sin(T);
                V Offset=Half*FMath::Sign(X)*FMath::Pow(FMath::Abs(X),.34)+Rise*FMath::Sign(Y)*FMath::Pow(FMath::Abs(Y),.34);
                A[I]=Mid+Offset*1.04;
                B[I]=Top+Offset*G.FRandRange(.72,1.02)+Out*G.FRandRange(-2,1);
            }
            for(int I=0;I<8;++I){
                int K=(I+1)%8;
                M.Quad(A[I],B[I],B[K],A[K],Surface(Hue*G.FRandRange(.56,.86),.5f));
                M.Tri(B[I],B[K],Top+Out*1.1,Surface(Hue,.5f));
            }
            At+=Spacing;
        }
    }
}

// Hand-laid clay tiles. Stagger the courses and lift the exposed lip.
inline void Tiling(Clay& M,FRandomStream& G,V Top,V Across,V Fall,int Count,int Rows,double Width)
{
    V Normal=(Across^Fall).GetSafeNormal();
    if(Normal.Z<0)Normal*=-1;
    const uint32 Tiles[]={0x863f2e,0x8a492f,0x954730,0x733c2b,0x884532,0x783b28,0xa05237};
    for(int I=0;I<Rows;++I)for(int J=0;J<Count;++J){
        double Offset=I%2?.48:0.;
        V Center=Top+Across*((J+Offset)*Width)+Fall*double(I)+Normal*G.FRandRange(-1.2,1.3);
        V Side=Across*Width*.504,Down=Fall*G.FRandRange(.56,.67);
        V Near=Center-Down*1.13-Normal*1.4,Far=Center+Down+Normal*3.1;
        V A=Near-Side,B=Near+Side,C=Far+Side,D=Far-Side;
        auto Hue=Dye(Tiles[G.RandRange(0,6)],G.FRandRange(.74,1.24));
        V Mid=Far+Down*.095-Normal*.57;
        M.Quad(A,B,C,D,Surface(Hue,.6f));
        M.Tri(D,C,Mid,Surface(Hue,.6f));
        M.Quad(C,C-Normal*5,D-Normal*5,D,Surface(Hue*.45f,.6f));
        M.Quad(B,B-Normal*4,C-Normal*4,C,Surface(Hue*.55f,.6f));
        M.Quad(A,A-Normal*4,D-Normal*4,D,Surface(Hue*.57f,.6f));
    }
}
}
