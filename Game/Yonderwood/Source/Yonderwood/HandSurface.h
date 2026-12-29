#pragma once
#include "Clay.h"
#include "Valley.h"

namespace Farm::Hands
{
inline Color Skin(float Shade,double Flush=0)
{
    const float Warmth=float(FMath::Clamp(Flush,0.,1.));
    return Surface(FMath::Lerp(Dye(0xb47b5e),Dye(0xb86555),Warmth)*Shade,.85f);
}

// The thick skin where a handle rests is paler than the surrounding pads.
inline Color WornSkin(double Shade,double Flush,double Wear)
{
    return FMath::Lerp(Skin(float(Shade),Flush),Surface(Dye(0xdba47c,float(Shade)),.85f),float(Wear));
}

inline Color DigitColor(double T,double A,bool Thumb,double Light,double Flush)
{
    const double Back=FMath::Sin(A),Side=FMath::Cos(A);
    const double Inside=FMath::Max(0.,-Back);
    // HandForm shades the deeper folds underneath. Taper the finer lines
    // across the backs of the knuckles before they reach the sides.
    const double Bend=T+.095*Sq(Side)-.035*Side;
    const double Lines=FMath::Max(0.,Back)*(FMath::Exp(-Sq((Bend-2.)*11.))
        +.7*FMath::Exp(-Sq((Bend-3.)*11.)));
    const double Pad=Inside*FMath::Exp(-Sq((T-3.52)*(Thumb?2.8:3.5)));
    // A short, oblique crease borders the callus on each flexor pad.
    // Keep the contact strip on the original mesh.
    const double Crease=Inside*Inside*(FMath::Exp(-Sq((T-2.09+.08*Side)*12.))
        +.74*FMath::Exp(-Sq((T-2.81-.063*Side)*12.)));
    Light-=.115*Crease;
    const double Wear=.17*Inside*Ease(.8,1.5,T)+.36*Pad;
    return WornSkin(Light-.14*Lines,Flush+.19*Lines+.15*Ease(3.,3.6,T),Wear);
}

inline Color NailColor(double F,double U,bool Thumb)
{
    // Seven intervals from root to tip. Reserve the first for a pale crescent
    // and the last for a short, curved free edge. Soften both into the side folds.
    const double Side=Sq(U);
    const double Crescent=1.-Ease(.03,Thumb?.32:.24,F+.26*Side);
    const double Edge=Ease(.79,.99,F+.075*Side);
    const double Fold=Ease(.56,1.,Side);
    auto Bed=FMath::Lerp(Dye(0xd79d8c),Dye(0xe9bdab),float(.82*Crescent));
    Bed=FMath::Lerp(Bed,Dye(0xefd5b6),float(Edge));
    Bed=FMath::Lerp(Bed,Dye(0xaf7058),float(.72*Fold));
    // The proximal fold shades the first row. A broad, pale centre
    // keeps the plate distinct even under the warm hearth light.
    const double Root=1.-Ease(0.,.16,F);
    return Surface(Bed*float(1.08-.22*Side-.21*Root),.85f);
}

inline Color ArmColor(double X,double A,double W,double H,double Shade,double Flush)
{
    // Local centimetres keep these broad colour changes in place as the hand
    // turns. M_Detail supplies the finer grain.
    const double Back=FMath::Sin(A);
    const double Inside=FMath::Max(0.,-Back);
    const double Tan=FMath::Sin(.72*X+.83*W)*FMath::Cos(1.21*H-.39*X);
    const double Palm=Inside*Ease(-7.,-3.,X);
    const double Fold=Palm*FMath::Exp(-Sq((X-1.25+.22*W+.065*Sq(W))*2.6));
    const double Pads=Palm*FMath::Exp(-Sq((X-2.6+.067*Sq(W))*1.13));
    const double Wear=.34*Palm+.25*Pads;
    const double Roots=Palm*Ease(2.65,4.23,X);
    Shade+=.04*Tan-.16*Fold+.055*Pads-.14*Roots;
    Flush+=.09*Tan+.29*Fold;
    return WornSkin(Shade,Flush,Wear);
}
}
