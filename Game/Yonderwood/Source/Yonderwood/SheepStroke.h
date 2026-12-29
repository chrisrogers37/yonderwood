#pragma once
#include <algorithm>

namespace Farm
{
// A single continuous pass from the shoulder into the wool and partway back.
// The palm stays down across the change of direction. The elbow leads the lift.
struct SheepStroke
{
    static constexpr double Duration=2.05;
    static constexpr double Withdraw=.22;
    double Reach,Lean,Travel,Press,Curl,Load;

    static double Smooth(double From,double To,double Age)
    {
        const double X=std::clamp((Age-From)/(To-From),0.,1.);
        return X*X*(3.-2.*X);
    }

    // Hand-local centimetres. Yield to the heel of the palm and the four
    // pads. Fade outside the edge of the hand, leaving deeper fibres alone.
    static double Compression(double X,double Y,double Z)
    {
        if(X<=-12.||X>=21.||Y<=-14.||Y>=12.||Z<=-3.)return 0.;
        const double Across=Smooth(-14.,-7.,Y)*(1.-Smooth(6.,12.,Y));
        const double Along=Smooth(-12.,-5.,X)*(1.-Smooth(14.,21.,X));
        const double Pad=1.65+.65*Smooth(3.,12.,X);
        const double Depth=std::max(0.,Z+Pad);
        return Across*Along*Depth*(.91+.05*Smooth(0.,5.,Depth));
    }

    static SheepStroke At(double Age)
    {
        const double Sweep=Smooth(.42,1.15,Age);
        const double Return=Smooth(1.15,1.68,Age);
        const double Land=Smooth(.29,.64,Age);
        const double Lift=Smooth(1.48,1.82,Age);
        const double Press=Land*(1.-Lift);
        return {
            Smooth(.035,.42,Age)*(1.-Smooth(1.68,Duration,Age)),
            Smooth(0.,.45,Age)*(1.-Smooth(1.62,Duration,Age)),
            14.-28.*Sweep+19.*Return,
            Press,
            .22-.15*Smooth(.04,.28,Age)+.48*Press+.18*Sweep*(1.-Return)+.25*Lift,
            .65*Smooth(.04,.34,Age)-1.3*Sweep+1.15*Return
        };
    }
};
}
