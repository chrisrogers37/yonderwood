#pragma once
#include <cmath>

namespace Farm::ValleyAir
{
// All outdoor motion samples the same seconds of active play. A sky preview
// changes the sun's position without advancing the front or the breeze.
struct Frame
{
    double Gust, Cover, Travel, Sway, Cross;
};

inline Frame Sample(double Seconds)
{
    // The leading edge of the gust arrives a little before the cloud shadow.
    const double Slow=Seconds*.19-.8, Fast=Seconds*.83+.4;
    const double Gust=.5+.34*std::sin(Slow)+.16*std::sin(Fast);
    const double Cover=.5+.32*std::sin(Slow-.54)+.18*std::sin(.079*Seconds-1.58);
    // Integrate velocity exactly. Multiplying instantaneous speed by total
    // elapsed time would send the smoke backwards when a gust subsides.
    const double Travel=25.*(Seconds+.9*(
        .34*(std::cos(-.8)-std::cos(Slow))/.19+
        .16*(std::cos(.4)-std::cos(Fast))/.83));
    const double Weight=.32+.68*Gust;
    return {Gust,Cover,Travel,
            Weight*(.66*std::sin(Seconds*2.24)+.34*std::sin(Seconds*3.04+.3)),
            Weight*(.72*std::cos(Seconds*1.71)+.28*std::sin(Seconds*3.72))};
}
}
