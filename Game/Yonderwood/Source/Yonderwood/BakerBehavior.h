#pragma once
#include "ResidentVisit.h"
#include <cmath>

namespace Farm
{
struct BakerBehavior
{
    double Work=0;
    ResidentVisit Attention;

    ResidentVisit::Arrival Advance(double Dt,const ResidentSight::View& Sight)
    {
        // Hands stay on the loaf even while looking up or outside the draw radius.
        if(Dt>0 && std::isfinite(Dt))Work+=Dt;
        return Attention.Advance(Dt,Sight);
    }

    ResidentVisit::Frame Pose() const {return Attention.Pose();}
};
}
