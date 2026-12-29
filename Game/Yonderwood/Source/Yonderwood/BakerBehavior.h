#pragma once
#include "PassingVisit.h"
#include <algorithm>

namespace Farm
{
struct BakerBehavior
{
    double Look=0,Work=0;

    void Advance(double Dt,double Distance,bool InFront)
    {
        // Behind the counter counts as leaving, even at close range.
        const double Age=Visit.Advance(Dt,InFront?Distance:10000.,320.,525.,3.);
        Look=Age<0?0.:Ease(0.,.54,Age)*(1.-Ease(1.7,2.96,Age));
        Work+=Dt*(1.-Look);
    }

private:
    PassingVisit Visit;

    static double Ease(double A,double B,double Value)
    {
        const double T=std::clamp((Value-A)/(B-A),0.,1.);
        return T*T*(3-2*T);
    }
};
}
