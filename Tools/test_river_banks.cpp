#include "../Game/Yonderwood/Source/Yonderwood/RiverBanks.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace Farm::River;
    int Rows = 0, Shifted = 0;
    double Deepest = 0.;
    for (int I = 1; I <= 432; ++I)
    {
        const double Y = -9650. + 40. * I;
        const bool Open = OpenWaterRow(Y - 20.);
        if (Open) ++Rows;
        for (int J = -2; J <= 2; ++J)
        {
            const double X = CenterX + J * 94.;
            const double Edge = Y + LipOffset(X, Y);
            const double Previous = Y - 40. + LipOffset(X, Y - 40.);
            assert(Edge - Previous > 10.);
            if (Edge != Y)
            {
                ++Shifted;
                assert(std::abs(Y - FordY) <= LaneRadius + 20.);
                // Endpoints bound the linear mesh edge across the current.
                assert(std::abs(Edge - FordY) <= 150.);
            }
            if (Open)
            {
                // The deepest point on the straight wet profile is the center.
                for (double Along : {Previous, Edge})
                {
                    const double Depth = -Bed(CenterX, Along, 0., -.44 * HalfWidth);
                    assert(Depth < 39.);
                    Deepest = std::max(Deepest, Depth);
                }
            }
        }
    }
    assert(Rows == 6 && Shifted == 10);
    for (double X : {CenterX - 195., CenterX + 195.})
    {
        const auto Gravel = BankTint(X, FordY, -20.);
        const auto Stone = BankTint(X, GapY, -15.);
        assert(Gravel.Weight > .8 && Stone.Weight > .8 && Gravel.Hex != Stone.Hex);
        assert(BankTint(X, (FordY + GapY) * .5, 0.).Weight == 0.);
    }
    const auto Wet = BankTint(CenterX, FordY, 24.);
    assert(Wet.Weight == 1. && Wet.Hex != BankTint(CenterX, FordY, 40.).Hex);
    assert(Wet.Hex != BankTint(CenterX, FordY + LaneRadius, 24.).Hex);
    assert(BankTint(CenterX + 320., FordY, 0.).Weight == 0.);
    std::printf("Ford rows %d, edge vertices %d, exposed ideal peak depth %.3f cm\n",
                Rows, Shifted, Deepest);
}
