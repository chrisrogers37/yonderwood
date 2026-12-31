#pragma once
#include <algorithm>
#include <cmath>

namespace Farm
{
// Pose only. Travel drives the gait and BucketMotion supplies the timed
// envelopes, so a paused frame needs no integration or wall clock.
struct PailWeight
{
    double Swing,Side,Bob; // unit gait signals
    double Load,Rise;      // cm below carry and above pickup path

    static PailWeight At(double /*Time*/,double Travel,bool Moving,double Lift,
                         double Water,double Ground,double Settle)
    {
        const double Full=std::clamp(Water,0.,1.);
        const double Free=1.-std::clamp(Ground,0.,1.);
        const double Walk=Moving?Free*(1.-std::clamp(Lift,0.,1.))*(1.-.42*Full):0.;
        // A full pail trails the stride by about 9 cm. Keep its swing
        // inside the existing envelope while the arm steadies to pour.
        const double Step=Travel*.0325-.30*Full;
        // The pickup arc already eases from zero at contact. Reduce its
        // crest under load without shifting the grip or landing times.
        const double Arc=Free>0.?std::clamp(Settle,0.,1.):0.;
        return {Walk*std::sin(Step),Walk*std::cos(Step),Walk*std::sin(2.*Step-.6),
                2.1*Full*Free,(11.-4.*Full)*Arc};
    }
};
}
