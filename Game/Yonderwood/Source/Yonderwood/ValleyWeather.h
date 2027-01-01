#pragma once
#include "WeatherForecast.h"
#include "ValleySkyLight.h"
#include <algorithm>

namespace Farm::ValleyWeather
{
// One observer, one set of continuous controls. The sky and rain never
// select events. A crossing may blend these channels before presentation.
inline Climate::Environment Channels(const Weather::Sample& Sample)
{
    return {Sample.Cloud,Sample.Precipitation,Sample.Mist,Sample.Wind};
}

inline ValleySkyLight::Channels Sky(const Climate::Environment& Air)
{
    return {Air.Cloud,Air.Precipitation,Air.Mist};
}

// A strip of softly edged streaks with a different peak opacity in each
// row. This lets one existing translucent material draw the entire field.
constexpr int Bands=128, Width=16, Height=16, Rows=Height*Bands;
constexpr double Peak=.4;

inline int Band(double Alpha)
{
    return int(std::clamp(Alpha/Peak,0.,1.)*(Bands-1)+.5);
}

inline double Mask(int X,int Y)
{
    const double Across=2.*X/(Width-1)-1.;
    const double Along=2.*(Y%Height)/(Height-1)-1.;
    const double Edge=1.-Across*Across;
    return Peak*(Y/Height)/(Bands-1)*Edge*Edge*(1.-Along*Along);
}
}
