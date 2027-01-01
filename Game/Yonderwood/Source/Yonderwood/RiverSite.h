#pragma once
#include <algorithm>
#include <cmath>

namespace Farm::River
{
// The farm channel runs along +Y. Its center falls between two 40 cm
// terrain columns. Keep profile breaks on vertices at 20 + 40n cm.
inline constexpr double CenterX = -5740., GapY = -3440., FordY = -2960.;
inline constexpr double HalfWidth = 145., LaneRadius = 120.;

inline bool NearCrossings(double X, double Y)
{
    return std::abs(X - CenterX) <= 700. && Y >= GapY - 560. && Y <= FordY + 560.;
}

inline bool InGap(double X, double Y)
{
    return std::abs(X - CenterX) <= 360. && std::abs(Y - GapY) <= LaneRadius;
}

// Preserve the full width of each lane for three cells either side.
// Fade back to the existing channel over three more. The original deep
// reach halfway between the lanes stays untouched.
inline double LaneWeight(double Along)
{
    return std::clamp(2. - std::abs(Along) / LaneRadius, 0., 1.);
}

// Local profile, relative to the water plane. Only the gap needs dry
// shelves. Cancel the bank's 44% grade over two cells then gradually
// recover it uphill. Keep the original bank slope at both waterlines.
inline double Profile(double Across, double AlongGap, double AlongFord, double Original)
{
    const double D = std::abs(Across);
    const double Ford = LaneWeight(AlongFord);
    if (Ford > 0. && D < 100.)
    {
        const double T = std::max(0., (D - 60.) / 40.);
        const double Gravel = -24. + T * (24. + .44 * (100. - HalfWidth));
        // Apply a delta so the channel bend in the fade stays continuous.
        return Original + Ford * (Gravel - .44 * (D - HalfWidth));
    }
    const double Shelf = std::max(0., std::min(D - 180., (460. - D) * .4));
    const double Bottom = .44 * std::max(0., 20. - D);
    return Original + LaneWeight(AlongGap) * (Bottom - .44 * Shelf);
}

inline double Bed(double X, double Y, double WaterZ, double OriginalZ)
{
    if (std::abs(X - CenterX) >= 460. || Y <= GapY - 240. || Y >= FordY + 240.)
        return OriginalZ;
    const double Original = OriginalZ - WaterZ;
    const double Height = Profile(X - CenterX, Y - GapY, Y - FordY, Original);
    return OriginalZ + (Height - Original);
}
}
