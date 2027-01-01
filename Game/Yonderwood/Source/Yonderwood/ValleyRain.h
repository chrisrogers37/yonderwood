#pragma once
#include "ValleyAir.h"
#include <algorithm>
#include <cmath>

namespace Farm::ValleyRain
{
// One horizontal camera-facing ribbon per slot. Add D to the top to
// obtain the lower end. Collapse slots with zero alpha to a point.
struct Streak
{
    double X,Y,Z,DX,DY,DZ,HalfWidth,Alpha;
    bool Veil;
};

// The broad phase also allows for end drift and the widest ribbon.
constexpr double FarRadius=3800., FieldReach=FarRadius+300.;
constexpr int NearCount=512, VeilCount=192, Count=NearCount+VeilCount;

// Nearest periodic image of a world coordinate. The outer fade reaches
// zero before the image swaps, even when the observer crosses the origin.
inline double Offset(double World,double Eye,double Span)
{
    const double Delta=World-Eye;
    return Delta-Span*std::floor(Delta/Span+.5);
}

// Fixed low-discrepancy positions, independent of the forecast and place.
inline double Fraction(double Value)
{
    return Value-std::floor(Value);
}

template<class CoverTest,class EmitSlot>
void Visit(double EyeX,double EyeY,double EyeZ,double Seconds,const ValleyAir::Frame& Air,
           double Precipitation,CoverTest&& Covered,EmitSlot&& Emit)
{
    const double Weight=std::clamp(Precipitation,0.,1.);
    const double Drift=2.2*Air.Travel;
    // Derive the streak angle from the recent path, even after a pause
    // or wait. This needs no previous frame or duplicate breeze equation.
    constexpr double TrailSeconds=.04;
    const double Speed=Weight>0. ?
        (Drift-2.2*ValleyAir::Sample(Seconds-TrailSeconds).Travel)/TrailSeconds : 0.;
    for(int I=0;I<Count;++I){
        const bool Veil=I>=NearCount;
        Streak S{};
        S.Veil=Veil;
        if(Weight>0.){
            const double Radius=Veil?FarRadius:950., Height=Veil?1500.:550.;
            const double K=I+1.;
            const double Size=Fraction(K*.618033989);
            const double Fall=520.+160.*Size;
            const double X=Offset(2.*Radius*Fraction(K*.819172513)+Drift,EyeX,2.*Radius);
            const double Y=Offset(2.*Radius*Fraction(K*.671043606)+.32*Drift,EyeY,2.*Radius);
            const double Z=Offset(2.*Height*Fraction(K*.549700478)-Seconds*Fall,EyeZ,2.*Height);
            const double Distance=std::sqrt(X*X+Y*Y);
            const double Inner=Veil?700.:75.;
            const double Rise=std::clamp((Distance-Inner)/(Veil?500.:130.),0.,1.);
            const double Edge=std::clamp((.98-std::max(Distance/Radius,std::abs(Z)/Height))*5.,0.,1.);
            const double Alpha=Weight*Rise*Edge*(Veil?.066:.39)*(.65+.35*Size);
            if(Alpha>0.){
                const double Length=(Veil?175.:17.)*(1.+.52*Size);
                const double DX=Speed*Length/Fall, DY=.32*DX;
                const double HalfWidth=(Veil?.004:.0021)*Distance;
                // A disk at the lower end's elevation encloses the whole
                // projected ribbon, including its windward top and both edges.
                const double Reach=.5*std::sqrt(DX*DX+DY*DY)+HalfWidth;
                if(!Covered(EyeX+X+.5*DX,EyeY+Y+.5*DY,EyeZ+Z-Length,Reach))
                    S={EyeX+X,EyeY+Y,EyeZ+Z,DX,DY,-Length,HalfWidth,Alpha,Veil};
            }
        }
        Emit(I,S);
    }
}
}
