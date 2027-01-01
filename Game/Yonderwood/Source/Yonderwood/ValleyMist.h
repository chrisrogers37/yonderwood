#pragma once

namespace Farm::ValleyMist
{
struct Fog
{
    float Density, StartCm, Directional;
};

// Use the same blended channels and passing shade as the sky. Shelter
// affects nearby drops only, so the hills stay visible through openings.
inline Fog Blend(double Cloud,double Precipitation,double Mist,float Light,float Shade)
{
    const float Twilight=4.f*Light*(1.f-Light);
    const float Density=.025f+.012f*Twilight+.005f*(1.f-Light)+.009f*Shade;
    const float Directional=Light*(.075f+.19f*Twilight)*(1.f-Shade);

    // Mist carries most of the depth. Rain has its own distant veil.
    // Keep the first 13 m clear even where both channels reach full power,
    // and ease the added density at dusk when the valley is already hazy.
    const float Depth=float((.88*Mist+.12*Precipitation)*(.85+.15*Cloud));
    return {Density+Depth*(.09f-.012f*Twilight),1950.f-650.f*Depth,
            Directional*(1.f-.65f*Depth)};
}
}
