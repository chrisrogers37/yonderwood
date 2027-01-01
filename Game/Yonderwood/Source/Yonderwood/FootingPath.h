#pragma once

#include "Footing.h"
#include <algorithm>
#include <cmath>

namespace Farm::FootingPath
{
using Footing::XY;

namespace Detail
{
inline XY Minus(XY A,XY B){return {A.X-B.X,A.Y-B.Y};}
inline double Dot(XY A,XY B){return A.X*B.X+A.Y*B.Y;}
inline double Cross(XY A,XY B){return A.X*B.Y-A.Y*B.X;}

// Squared distance to a closed segment. Avoid reconstructing the nearest
// world point, which loses precision on translated tangencies.
inline double GapSquared(XY P,XY A,XY B)
{
    const XY D=Minus(B,A), AP=Minus(P,A), BP=Minus(P,B);
    if(Dot(AP,D)<=0)return Dot(AP,AP); // includes A == B
    if(Dot(BP,D)>=0)return Dot(BP,BP);
    const double Area=Cross(D,AP);
    return Area*Area/Dot(D,D);
}

inline bool Straddles(XY A,XY B,XY P,XY Q)
{
    const XY D=Minus(B,A);
    const double U=Cross(D,Minus(P,A)),V=Cross(D,Minus(Q,A));
    return (U<0 && V>0) || (U>0 && V<0);
}

// Clip the range of path times inside an open rectangle. A path confined
// to an edge, or touching just a corner, remains clear.
inline bool Enters(XY From,XY To,XY Low,XY High)
{
    double First=0,Last=1;
    auto Clip=[&](double A,double B,double L,double H){
        if(A==B)return L<A && A<H;
        double Start=(L-A)/(B-A),End=(H-A)/(B-A);
        First=std::max(First,std::min(Start,End));
        Last=std::min(Last,std::max(Start,End));
        return First<Last;
    };
    return Clip(From.X,To.X,Low.X,High.X) && Clip(From.Y,To.Y,Low.Y,High.Y);
}
}

// Sweep a circular footprint against a fixed, ordered box. With radius
// zero only the open interior blocks (e.g. a closed doorway threshold).
inline bool ClearsBox(XY From,XY To,XY Low,XY High,double Radius)
{
    const XY Min{Low.X-Radius,Low.Y-Radius},Max{High.X+Radius,High.Y+Radius};
    if(std::max(From.X,To.X)<=Min.X || std::min(From.X,To.X)>=Max.X ||
       std::max(From.Y,To.Y)<=Min.Y || std::min(From.Y,To.Y)>=Max.Y)return true;

    // Two strips and four circular caps form the exact rounded expansion.
    if(Detail::Enters(From,To,{Min.X,Low.Y},{Max.X,High.Y}) ||
       Detail::Enters(From,To,{Low.X,Min.Y},{High.X,Max.Y}))return false;
    const double R2=Radius*Radius;
    return Detail::GapSquared(Low,From,To)>=R2 && Detail::GapSquared(High,From,To)>=R2 &&
           Detail::GapSquared({Low.X,High.Y},From,To)>=R2 &&
           Detail::GapSquared({High.X,Low.Y},From,To)>=R2;
}

// A closing gate may catch someone between its X faces. From inside,
// require progress toward the nearer face (either at the exact midpoint).
// A diagonal must reach that face before or at any lateral exit.
inline bool ClearsGate(XY From,XY To,XY Low,XY High)
{
    if(From.X<=Low.X || From.X>=High.X || From.Y<=Low.Y || From.Y>=High.Y)
        return ClearsBox(From,To,Low,High,0.);

    const double Left=From.X-Low.X,Right=High.X-From.X;
    const double DX=To.X-From.X;
    if(DX==0 || (DX<0 && Left>Right) || (DX>0 && Right>Left))return false;
    if(To.Y>Low.Y && To.Y<High.Y)return true;

    const double FaceGap=DX<0 ? Left : Right;
    const double SideGap=To.Y<=Low.Y ? From.Y-Low.Y : High.Y-From.Y;
    return FaceGap*std::abs(To.Y-From.Y)<=SideGap*std::abs(DX);
}

// The obstacle stays at its current pose during this move. A == B models
// a resident. A moving obstacle can leave the player inside the radius.
inline bool ClearsSegment(XY From,XY To,XY A,XY B,double Radius)
{
    using namespace Detail;
    const double R2=Radius*Radius;
    const double Start=GapSquared(From,A,B),End=GapSquared(To,A,B);
    if(Start<R2){
        if(End<=Start)return false;
        // Squared distance to a convex obstacle is convex along the path.
        // A nonnegative initial derivative precludes any inward excursion.
        const XY D=Minus(B,A),Move=Minus(To,From),AF=Minus(From,A),BF=Minus(From,B);
        if(Dot(AF,D)<=0)return Dot(AF,Move)>=0;
        if(Dot(BF,D)>=0)return Dot(BF,Move)>=0;
        return Cross(D,AF)*Cross(D,Move)>=0;
    }
    // Disjoint planar segments attain minimum distance at an endpoint
    // of at least one segment. Check proper crossings separately.
    return End>=R2 && GapSquared(A,From,To)>=R2 && GapSquared(B,From,To)>=R2 &&
           !(Straddles(From,To,A,B) && Straddles(A,B,From,To));
}
}
