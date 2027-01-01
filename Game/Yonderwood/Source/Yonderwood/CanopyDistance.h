#pragma once
#include <algorithm>

namespace Farm::Canopy
{
// Only the small sprays change. Keep the woody silhouette and coarse
// foliage mounted even at level zero. Distances are horizontal centimetres.
inline constexpr int Levels=24;

inline int DetailLevel(double Distance,int Previous)
{
    constexpr double Full=650., Gone=1450.;
    if(!(Distance<Gone)) return 0; // also retire an invalid view
    if(Distance<=Full) return Levels;

    const double T=(Gone-Distance)/(Gone-Full);
    const double Target=Levels*T*T*(3.-2.*T);
    // Hold a little beyond each half-step in both directions to absorb
    // camera jitter. A large jump goes straight to its new band.
    constexpr double Margin=.15;
    const int Lower=static_cast<int>(Target+.5-Margin);
    const int Upper=static_cast<int>(Target+.5+Margin);
    return std::clamp(Previous,Lower,Upper);
}

inline double Growth(int Level)
{
    return static_cast<double>(std::clamp(Level,0,Levels))/Levels;
}

// Vertex alpha for the shared Wind material. Zero slope at the attachment
// keeps the spray rooted while the free end follows the local breeze.
inline double TipWeight(double Flex,double Along)
{
    const double T=std::clamp(Along,0.,1.);
    return std::clamp(Flex,0.,1.)*T*T;
}
}
