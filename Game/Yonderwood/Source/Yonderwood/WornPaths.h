#pragma once
#include "Clay.h"
#include "StockLane.h"
#include "LandscapeGrid.h"

namespace Farm::WornPaths
{
// Fade into the existing surface at the bridge approach, village paving,
// stockyard gate and the gravel shelf above the river.
inline double Wear(Point P)
{
    if(P.X< -12600)
        return Ease(770,980,P.Y)*(1-Ease(2900,3230,P.Y));
    return Ease(6140,6460,-P.X)*(1-Ease(11660,11970,-P.X))*
           (1-Ease(3200,3490,-P.Y))*(1-Ease(400,760,P.Y));
}

inline Color Tint(Point P,double Trail,Color Grass,double Variation)
{
    if(Trail>=130)return Grass;
    const double X=P.X,Y=P.Y;
    const double Edge=Wave(X*3,Y*3);
    const Color Original=FMath::Lerp(Grass,Dye(0xae9066),float(1-Ease(46,99,Trail+11*Edge)));
    const double Amount=Wear(P);
    if(Amount<=0)return Original;

    // Broad islands of darker, cooler earth with finer broken margins.
    // Ground already draws Variation once for each 40 cm vertex.
    const double Grain=(Variation-.975)/.085;
    const double Fleck=Wave(Y*7,-X*7);
    const double Wet=Ease(.17,.74,Wave(X*1.8,Y*2.4)+.43*Fleck-.19*Grain);
    const double Offset=Trail+18*Edge+9*Fleck+5*Grain;
    const double Shoulder=Ease(22,84,Offset);
    Color Soil=FMath::Lerp(Dye(0xb99b71),Dye(0x8e714d),float(Shoulder));
    Soil=FMath::Lerp(Soil,Dye(0x765e48),float(.76*Wet));
    Soil*=float(1+.12*Grain+.16*Fleck);
    const Color Track=FMath::Lerp(Grass,Soil,float(1-Ease(43,98,Offset)));
    return FMath::Lerp(Original,Track,float(Amount));
}

// Sample the actual triangles under the track. Bed alone can differ from
// the rendered surface by more than the height of a pressed leaf.
inline V OnGround(Point P,double Lift)
{
    return LandscapeGrid::Soil(P).Foot+V(0,0,Lift);
}

// A chipped stone with irregular facets and a mostly buried rim.
inline void Patch(Clay& Detail,Point P,Point U,double Width,double Height,Color Tone)
{
    const Point N=Point(-U.Y,U.X).GetSafeNormal()*Width;
    const Point Rim[]={U,U*.47+N,U*(-.79)+N*.62,U*(-1.1)-N*.36,U*.23-N};
    const V Top=OnGround(P,Height);
    V Last=OnGround(P+Rim[4],-.22);
    for(Point Corner:Rim){
        const V Next=OnGround(P+Corner,-.22);
        Detail.Tri(Top,Last,Next,Tone);
        Last=Next;
    }
}

inline void Scatter(Clay& Detail,const Valley& Map)
{
    auto Follow=[&](const TArray<Point>& Route){
        if(Route.Num()<2)return;
        // Unrelated trails can be added or reordered without moving the detail.
        FRandomStream G(Map.Seed^0x5931^int32(Route[0].X));
        for(int I=1;I<Route.Num();++I){
            if(FMath::Min(Route[I].X,Route[I-1].X)> -6140)continue;
            const Point Delta=Route[I]-Route[I-1];
            const Point U=Delta.GetSafeNormal(),N(-U.Y,U.X);
            const double Length=Delta.Size();
            for(double T=36;T<Length-35;T+=G.FRandRange(52,137)){
                const Point P=Route[I-1]+U*T;
                if(Wear(P)<.99 || (P-StockLane::Route()[0]).SizeSquared()<Sq(170))continue;
                const double Side=G.FRand()<.5?-1.:1.;
                const Point Pocket=P-N*(Side*G.FRandRange(42,73));
                const bool Leaves=G.FRand()<.48;
                const int Count=G.RandRange(2,5);
                for(int J=0;J<Count;++J){
                    const double Along=G.FRandRange(-21,21);
                    const Point Q=Pocket+U*Along+N*G.FRandRange(-12,12);
                    const double Angle=G.FRandRange(0.,2*UE_PI);
                    const Point Axis(FMath::Cos(Angle),FMath::Sin(Angle));
                    if(Leaves){
                        const Point Tip=Axis*G.FRandRange(5,10),Wing(-Axis.Y*3,Axis.X*3);
                        const Color Leaf=Dye(J%2?0xaf7536:0x8a602e,G.FRandRange(.75,1.22));
                        const V A=OnGround(Q-Tip,-.12),B=OnGround(Q+Tip,.64);
                        Detail.Tri(A,OnGround(Q-Wing,.84),B,Leaf);
                        Detail.Tri(A,B,OnGround(Q+Wing,.47),Leaf);
                    }else{
                        const double Size=G.FRandRange(3,10);
                        Patch(Detail,Q,Axis*Size,Size*.68,Size*.23,
                              Dye(J%2?0x786a56:0xb9a487,G.FRandRange(.75,1.16)));
                    }
                }
            }
        }
    };
    for(const auto& Route:Map.Trails)Follow(Route);
    Follow(StockLane::Route());
}
}
