#include "../Game/Yonderwood/Source/Yonderwood/RiverSite.h"
#include <cassert>

namespace
{
using namespace Farm::River;

// The straight valley cut is linear up to 50 cm beyond the waterline.
// Extend that grade for the idealized shelf test. Integration exercises
// the rolling bank, its actual mesh and the full collision query.
double Cut(double Across)
{
    return .44 * (std::abs(Across) - HalfWidth);
}

double Relative(double Across, double Y, double Water = -800.)
{
    return Bed(CenterX + Across, Y, Water, Water + Cut(Across)) - Water;
}

bool Close(double A, double B) { return std::abs(A - B) < 1.e-9; }

void Lane(double Y, bool Gap)
{
    for (int Offset = -120; Offset <= 120; Offset += 5)
    {
        const double Along = Y + Offset;
        for (int D = -360; D <= 360; ++D)
        {
            const double Z = Relative(D, Along);
            assert(Close(Z, Relative(-D, Along, 170.)));
            assert(NearCrossings(CenterX + D, Along));
            assert(InGap(CenterX + D, Along) == Gap);
            assert((Z < 0.) == (std::abs(D) < 145));
            if (!Gap) assert(Z >= -24.000001);
            if (Gap && std::abs(D) >= 180 && std::abs(D) <= 260)
                assert(Close(Z, 15.4));
            // The authored cross section must agree with the rendered
            // 40 cm faces, including the two columns spanning the center.
            const double Left = 40. * std::floor((D - 20.) / 40.) + 20.;
            const double A = Relative(Left, Along), B = Relative(Left + 40., Along);
            assert(Close(Z, A + (B - A) * (D - Left) / 40.));
        }
        assert(Close(Relative(0., Along), Gap ? -55. : -24.));
    }
}
}

int main()
{
    using namespace Farm::River;
    Lane(FordY, false);
    Lane(GapY, true);
    for (double Y : {GapY - 240., -3200., FordY + 240.})
        for (int X = -460; X <= 460; ++X)
            assert(Bed(CenterX + X, Y, -819., -765.3) == -765.3);
    for (int Side : {-1, 1})
    {
        assert(!InGap(CenterX, GapY + Side * 120.01));
        assert(!InGap(CenterX + Side * 360.01, GapY));
        assert(!NearCrossings(CenterX + Side * 701., FordY));
        assert(Close(Relative(0., FordY + Side * 180.), -43.9));
        assert(Close(Relative(Side * 460., GapY), Cut(460.)));
    }
    assert(!NearCrossings(-4810., -1016.));
    assert(!NearCrossings(-13850., 3520.));
    assert(!NearCrossings(CenterX, -4001.));
    assert(!NearCrossings(CenterX, -2399.));
}
