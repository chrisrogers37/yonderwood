#pragma once
#include "BreezeResponse.h"
#include <algorithm>
#include <cmath>

namespace Farm::StormWater
{
// In dry air keep the existing breeze on both open-sided troughs.
// Under a full downpour the barn shelters the water from 55% of the gust.
inline double WetTrough(double Rain,double Exposure)
{
    return 1.-.55*std::clamp(Rain,0.,1.)*(1.-std::clamp(Exposure,0.,1.));
}

// One local section. Even the unused arcs collapse to a real contact point,
// so bounds never stretch back to the world origin as the observer moves.
inline constexpr int Capacity=128, Segments=12, Vertices=2*Segments;
inline constexpr double Reach=780., Pitch=96., Clearance=25.;
struct Surface
{
    double Z, SlopeY, Exposure;
};
struct Ring
{
    double X,Y,Z,SlopeY,Radius,Width;
    double Height(double Ycm) const {return Z+SlopeY*(Ycm-Y);}
};

inline double Fraction(double Value){return Value-std::floor(Value);}

// Stagger geometry in world cells. Only the delivered precipitation sets
// intensity. No simulation, forecasts or retained raindrops on re-entry.
template<class Contact,class Emit>
int Visit(double Seconds,double Rain,const BreezeResponse::Wind& Air,
          double EyeX,double EyeY,double EyeZ,double ForwardX,double ForwardY,double ForwardZ,
          Contact At,Emit Draw)
{
    if(!(Rain>0.)||!std::isfinite(Seconds))return 0;
    const double BaseX=std::floor(EyeX/Pitch),BaseY=std::floor(EyeY/Pitch);
    int Count=0;
    for(int Row=-9;Row<=9;++Row)for(int Column=-9;Column<=9;++Column){
        const double I=BaseX+Column,J=BaseY+Row;
        const double Seed=Fraction(I*.754877666+J*.569840296);
        const double Beats=Seconds*(1.45+.53*Seed)+Seed;
        const double Age=Fraction(Beats);
        const double Cycle=std::floor(Beats);
        const double X=Pitch*(I+.12+.76*Fraction(17.*Seed+.381966*Cycle));
        const double Y=Pitch*(J+.12+.76*Fraction(31.*Seed+.618034*Cycle+J*.413));
        const double DX=X-EyeX,DY=Y-EyeY,D2=DX*DX+DY*DY;
        if(D2>=Reach*Reach)continue;
        const Surface Site=At(X,Y);
        if(!(Site.Exposure>0.))continue;
        const double DZ=Site.Z-EyeZ;
        const double Distance=std::sqrt(D2+DZ*DZ);
        if(Distance>=Reach||DX*ForwardX+DY*ForwardY+DZ*ForwardZ < .55*Distance-Clearance)continue;
        const double Wet=std::min(1.,Rain*Site.Exposure);
        const double Strength=std::clamp((Wet-.84*Fraction(Seed*53.+Cycle*.283))/.16,0.,1.);
        const double Fade=std::min(1.,(Reach-Distance)/135.);
        const double Width=2.45*Strength*Fade*std::min({1.,Age*10.,(1.-Age)*2.});
        if(Width<.15)continue;
        // Wind skims the expanding lip downwind. The stream slopes, so
        // moving the lip in Y must also move it along the surface in Z.
        const double Drift=.47*Age*Site.Exposure;
        const double OffsetY=Air.Y*Drift;
        Draw(Ring{X+Air.X*Drift,Y+OffsetY,Site.Z+Site.SlopeY*OffsetY,Site.SlopeY,
                  2.+Age*(12.+3.*Seed),Width});
        if(++Count==Capacity)return Count;
    }
    return Count;
}
}
