#pragma once
#include <algorithm>
#include <cmath>

namespace Farm
{
// Local centimetres on the shelf. Only the carry component is scaled.
struct BlanketFold
{
    static constexpr double Scale=.46,SupportX=22.,SupportY=8.;
    double Draw=0.,Bob=0.,Sway=0.;
    static double Reach(double Remaining)
    {
        const double T=std::clamp((.85-Remaining)/.36,0.,1.);
        return T*T*(3.-2.*T);
    }

    // Returns true only when the carried mesh needs a fresh deformation.
    bool Advance(double Dt,double Touch,double Travel,bool Moving)
    {
        if(Dt<=0.)return false;
        const double T=std::clamp(1.-Touch/.47,0.,1.);
        auto Smooth=[](double A){return A*A*(3.-2.*A);};
        Draw=Smooth(T);
        Walk=std::clamp(Walk+Dt*(Moving?6.:-4.),0.,1.);
        const double Step=Smooth(Walk)*Draw;
        const double Phase=Travel*.058;
        Bob=Step*std::sin(Phase);
        Sway=Step*std::sin(Phase-.6);

        // The middle hangs back as the hands lift. The loose hem trails
        // the stride by a little more, then settles when the feet stop.
        const double Load=Smooth(std::min(T/.64,1.));
        const double Lag=Load*Smooth(std::min((1.-T)/.40,1.));
        const double Middle=4.15*Load+1.1*Lag+.66*Step*std::cos(Phase-.48);
        const double Loose=1.5*Load+.58*Lag+.49*Step*std::cos(Phase-.94);
        const bool Changed=Middle!=Sag||Loose!=Hem;
        Sag=Middle;
        Hem=Loose;
        return Changed;
    }

    // Drop and its slopes for the surface normals. Each palm supports
    // a local maximum. Continue bending past it to soften the corners.
    struct Bend { double Drop,Dx,Dy; };
    Bend Drape(double X,double Y)const
    {
        const double U=X/SupportX,Span=std::max(0.,1.-U*U);
        const double End=(X-std::clamp(X,-SupportX,SupportX))/7.;
        const double Edge=(Y-SupportY)/27.;
        return {Sag*Span*Span+Hem*(End*End+Edge*Edge),
                -4.*Sag*U*Span/SupportX+2.*Hem*End/7.,2.*Hem*Edge/27.};
    }
private:
    double Walk=0.,Sag=0.,Hem=0.;
};
}
