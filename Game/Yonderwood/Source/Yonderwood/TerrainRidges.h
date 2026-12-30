#pragma once
#include "Clay.h"
#include "LandscapeGrid.h"

namespace Farm::TerrainRidges
{
using LandscapeGrid::H;
using LandscapeGrid::W;
using LandscapeGrid::WestCells;

// Walk the actual Landscape dirt mesh counterclockwise, counting each corner once.
constexpr int Across=H+WestCells, Along=W, Perimeter=2*(Across+Along), Columns=Perimeter/4;
static_assert(Across%4==0 && Along%4==0, "Shoulder columns must include all four corners");
inline int BoundaryIndex(int I)
{
    int Row=-WestCells,Column=0;
    if(I<Across)Row+=I;
    else if(I<Across+Along){Row=H;Column=I-Across;}
    else if(I<2*Across+Along){Row=H-(I-Across-Along);Column=W;}
    else Column=Perimeter-I;
    return (Row+WestCells)*(W+1)+Column;
}

// Offset the foothills from the high watershed so their saddles open onto
// different peaks. Sample rock fractures in world space across each flank.
inline void Range(Clay& Ridge,V Dir,double Start,double End,int Rows,bool High)
{
    const double X=Dir.X,Y=Dir.Y;
    const double Offset=High?0.:3150.;
    const double Fold=Wave(X*4100.+Offset,Y*4100.);
    const double Crest=Wave(X*9300.+3600.,Y*9300.-4700.+Offset);
    const double Peak=(High?6870.:2970.)*(1.+.43*Fold+.22*Crest+.12*Wave(X*18700.,Y*18700.));
    for(int K=1;K<=Rows;++K)
    {
        const double T=double(K)/Rows;
        const double Drift=(1-T)*(1120.+640.*Fold);
        const double Spur=Wave(X*14600.-Y*Drift,Y*14600.+X*Drift);
        const double Rill=Wave(X*34500.+T*360.,Y*34500.-T*610.);
        const double Cut=FMath::Abs(Spur+.28*Rill);
        const double Radius=FMath::Lerp(Start,End,T);
        const double Rise=T*(1.+(1.-T)*(.76*Cut-.26));
        const double U=X*Radius,Vy=Y*Radius;
        const double Fault=Wave(U*.47+Spur*220.,Vy*.54+Fold*330.);
        const double Shale=Wave(U*.93+Rill*160.,Vy*.76-Fault*170.);
        const double Ledge=Ease(-.14,.22,Fault+.23*Shale)-.5;
        const double Z=Peak*(Rise+T*(.17*Cut+.043*Rill-.073))
            +T*(High?420.:205.)*(Ledge+.6*Shale);
        const float Exposure=float(Ease(.08,.91,Cut+.24*Fault+.19*Shale+.27*T));
        Color Tint=FMath::Lerp(Dye(High?0x566879:0x405c53),Dye(High?0x898b90:0x6e726b),Exposure);
        Ridge.Add(V(U,Vy,Z),V::ZeroVector,Surface(Tint*float(.95+.07*Shale+.08*Spur),.8f));
    }
}

inline void Build(Clay& Ridge,const Clay& Ground)
{
    const int Base=Ridge.Points.Num();
    for(int I=0;I<Perimeter;++I)
    {
        // Share the exact position, normal and pigment across the two mesh batches.
        const int K=BoundaryIndex(I);
        Ridge.Add(Ground.Points[K],Ground.Normals[K],Ground.Colors[K]);
    }

    constexpr int Shoulder=10, Middle=19, Distant=30, Stride=Shoulder+Middle+Distant;
    const int First=Base+Perimeter;
    for(int I=0;I<Columns;++I)
    {
        const V P=Ridge.Points[Base+4*I];
        const double R=P.Size2D();
        const V Dir(P.X/R,P.Y/R,0.);
        const double Roll=Wave(P.X*.46,P.Y*.46);
        const double Knoll=Wave(P.X*.13,P.Y*.13);
        const double Foot=R+4450.+720.*Knoll;
        // Carry the high outer banks around the corners before dropping
        // into the next valley. Keep the pass behind Glenoran low.
        for(int K=1;K<=Shoulder;++K)
        {
            const double T=double(K)/Shoulder;
            const double Radius=FMath::Lerp(R,Foot,T);
            const double Rib=Wave(P.X*.93+T*780.,P.Y*.93-T*260.);
            const double Rise=(710.+440.*Knoll+290.*Roll+130.*Rib)*FMath::Sin(UE_DOUBLE_PI*T);
            const double Z=P.Z*(1.-Ease(.34,1.,T))+Rise;
            const float Stone=float(Ease(740.,2840.,Z+490.*Rib));
            Color Tint=FMath::Lerp(Dye(0x486345),Dye(0x837e73),Stone);
            Tint=FMath::Lerp(Ridge.Colors[Base+4*I],Tint,float(Ease(0.,.36,T)));
            Ridge.Add(V(Dir.X*Radius,Dir.Y*Radius,Z),V::ZeroVector,Surface(Tint*float(1.+.11*Rib),.8f));
        }
        const double Divide=FMath::Max(Foot+3400.,25300.+1350.*Roll);
        Range(Ridge,Dir,Foot,Divide,Middle,false);
        Range(Ridge,Dir,Divide,36400.+1930.*Knoll,Distant,true);
    }

    // Share indices across columns, including the wrap. Face takes the
    // outward edge first for the same upward winding as the dirt mesh.
    auto Triangle=[&](int A,int B,int C){
        const V Normal=((Ridge.Points[B]-Ridge.Points[A])^(Ridge.Points[C]-Ridge.Points[A])).GetSafeNormal();
        if(A>=First)Ridge.Normals[A]+=Normal;
        if(B>=First)Ridge.Normals[B]+=Normal;
        if(C>=First)Ridge.Normals[C]+=Normal;
        Ridge.Face(A,B,C);
    };
    for(int I=0;I<Columns;++I)
    {
        const int A=First+Stride*I,B=First+Stride*((I+1)%Columns);
        const int Edge=Base+4*I;
        Triangle(Edge,A,Edge+1);
        Triangle(Edge+1,A,Edge+2);
        Triangle(Edge+2,A,B);
        Triangle(Edge+2,B,Edge+3);
        Triangle(Edge+3,B,Base+(4*I+4)%Perimeter);
        for(int K=1;K<Stride;++K)
        {
            Triangle(A+K-1,A+K,B+K);
            Triangle(A+K-1,B+K,B+K-1);
        }
    }
    for(int I=First;I<Ridge.Normals.Num();++I)
    {
        V& N=Ridge.Normals[I];
        N.Normalize();
        if((I-First)%Stride<Shoulder+Middle)continue;
        // Leave exposed faces on steep crags, with snow collecting on ledges.
        const V P=Ridge.Points[I];
        const double Drift=Wave(P.X*.67,P.Y*.58);
        const double Line=6040.+960.*Drift+1900.*(1.-N.Z);
        const float Snow=float(Ease(Line-530.,Line+720.,P.Z)*Ease(.24,.73,N.Z));
        Ridge.Colors[I]=Surface(FMath::Lerp(Ridge.Colors[I],Dye(0xedeff0),Snow),.8f);
    }
}
}
