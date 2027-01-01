#pragma once
#include "Footing.h"
#include <cmath>

// Farm-specific support in world centimetres. A new town supplies its own
// sampler and patch IDs. Walkability, including rails and doors, stays separate.
namespace Farm::GroundSurface
{
enum Region { Terrain = 0, Bridge, Workshop, Sill, Terrace, House, LowerStep, UpperStep };
enum Material { Earth = 0, Timber = 1, Stone = 2 };

inline bool Indoors(Footing::XY P)
{
    return (P.X > -430 && P.X < 267 && P.Y > -3424 && P.Y < -2544) ||
           (P.X > -100 && P.X < 267 && P.Y > -3890 && P.Y <= -3424);
}

inline bool IsBridge(Footing::XY P)
{
    return std::abs(P.X + 5344) <= 497 && std::abs(P.Y + 1016) <= 147;
}

inline double Deck(Footing::XY P)
{
    return -518 + 36 * std::cos((P.X + 5344) * .00315);
}

template<class BedFn>
Footing::Support Sample(Footing::XY P, const BedFn& Bed)
{
    if (IsBridge(P)) return {Deck(P), Bridge, Timber};

    // Both workshop patches sound like planks, but the sill is a step down.
    if (P.X >= 616 && P.X <= 1052 && P.Y >= -2180 && P.Y <= -1570)
        return {22., Workshop, Timber};
    if (P.X >= 568 && P.X < 616 && std::abs(P.Y + 1880) < 106)
        return {11., Sill, Timber};

    const double DX = P.X - 499, DY = P.Y + 2778;
    if (P.X >= 267 && DX * DX + DY * DY <= 266. * 266.)
        return {11., Terrace, Stone};

    // The house overlaps the upper stone tread. Its timber floor takes priority.
    if (Indoors(P)) return {22., House, Timber};
    // Cottage.cpp box centres minus half their X lengths match the worn
    // edges in Porch.cpp. Keep the upper support level with the house floor.
    constexpr double LowerEdge = -555. - 52. / 2.;
    constexpr double UpperEdge = -487. - 119. / 2.;
    if (P.X >= LowerEdge && P.X <= -420 && std::abs(P.Y + 2984) < 141)
    {
        if (P.X >= UpperEdge) return {22., UpperStep, Stone};
        return {11., LowerStep, Stone};
    }
    return {Bed(P), Terrain, Earth};
}
} // namespace Farm::GroundSurface
