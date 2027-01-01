#include "../Game/Yonderwood/Source/Yonderwood/GroundSurface.h"
#include <cassert>
#include <cmath>
#include <cstdio>

using namespace Farm::GroundSurface;
namespace Footing = Farm::Footing;
using Footing::XY;

// Local test beds only. The real height field remains in Valley.
static double Bed(XY P)
{
    if (P.X > -4000.) return 0.;
    return P.Y == -868. ? -577.276 : -525.;
}

static auto Ground(XY P) { return Sample(P, Bed); }

static void Check(XY P, Region Patch, Material Surface, double Z)
{
    int Calls = 0;
    const auto Floor = Sample(P, [&](XY At) {
        assert(At.X == P.X && At.Y == P.Y);
        ++Calls;
        return Bed(At);
    });
    assert(Calls == (Patch == Terrain ? 1 : 0));
    assert(Indoors(P) == (Patch == House));
    assert(IsBridge(P) == (Patch == Bridge));
    assert(Floor.Region == Patch && Floor.Material == Surface);
    assert(std::abs(Floor.Z - Z) < 1.e-9);
}

static void Cross(XY A, XY B)
{
    auto S = Footing::Spawn(A, Ground(A));
    for (XY To : {B, A})
    {
        const auto Result = Footing::TryMove(S, To, .01, 328., false, true, Ground);
        assert(Result.Accepted && Result.Count == 0 && !S.Airborne);
        const auto Expected = Ground(To);
        assert(S.Floor.Region == Expected.Region && S.Floor.Material == Expected.Material);
        assert(S.Z == Expected.Z && S.Floor.Z == S.Z);
    }
}

int main()
{
    for (int Side : {-1, 1})
    {
        const XY Bank{-5344. + Side * 498., -1016.};
        const XY Edge{-5344. + Side * 497., -1016.};
        Check(Bank, Terrain, Earth, -525);
        Check(Edge, Bridge, Timber, -518 + 36 * std::cos(497 * .00315));
        Cross(Bank, Edge);
    }
    Check({-5344,-1016}, Bridge, Timber, -482);
    Check({-5344,-882}, Bridge, Timber, -482); // Rail still blocks admission.
    Check({-5344,-869}, Bridge, Timber, -482);
    Check({-5344,-868}, Terrain, Earth, -577.276);
    Check({-584,-2984}, Terrain, Earth, 0);
    Check({-583,-2984}, Terrain, Earth, 0);
    Check({-539,-2984}, UpperStep, Stone, 22);
    Check({-538,-2984}, UpperStep, Stone, 22);
    Check({-430,-2984}, UpperStep, Stone, 22);
    Check({-429,-2984}, House, Timber, 22);
    Check({266,-2778}, House, Timber, 22);
    Check({267,-2778}, Terrace, Stone, 11);
    Check({765,-2778}, Terrace, Stone, 11);
    Check({766,-2778}, Terrain, Earth, 0);
    Check({567,-1880}, Terrain, Earth, 0);
    Check({568,-1880}, Sill, Timber, 11);
    Check({615,-1880}, Sill, Timber, 11);
    Check({616,-1880}, Workshop, Timber, 22);
    Check({600,-1774}, Terrain, Earth, 0);
    Check({600,-1775}, Sill, Timber, 11);

    Check({-5344,-1163}, Bridge, Timber, -482);
    Check({-5344,-1164}, Terrain, Earth, -525);
    Check({-582,-2984}, Terrain, Earth, 0);
    Check({-581.001,-2984}, Terrain, Earth, 0);
    Check({-581,-2984}, LowerStep, Stone, 11);
    Check({-546.501,-2984}, LowerStep, Stone, 11);
    Check({-546.5,-2984}, UpperStep, Stone, 22);
    Check({-542,-2984}, UpperStep, Stone, 22);
    Check({-542,-3125}, Terrain, Earth, 0);
    Check({-542,-2843}, Terrain, Earth, 0);
    Check({-100,-3424}, Terrain, Earth, 0);
    Check({-99,-3424}, House, Timber, 22);
    Check({0,-3890}, Terrain, Earth, 0);
    Check({0,-2544}, Terrain, Earth, 0);
    Check({616,-2180}, Workshop, Timber, 22);
    Check({1052,-1570}, Workshop, Timber, 22);
    Check({1053,-1570}, Terrain, Earth, 0);
    Check({600,-1986}, Terrain, Earth, 0);
    Check({499,-2512}, Terrace, Stone, 11);
    Check({499,-2511}, Terrain, Earth, 0);

    Cross({-582,-2984}, {-581,-2984});
    Cross({-547.5,-2984}, {-546.5,-2984});
    Cross({-430,-2984}, {-429,-2984});
    Cross({266,-2778}, {267,-2778});
    Cross({765,-2778}, {766,-2778});
    Cross({567,-1880}, {568,-1880});
    Cross({615,-1880}, {616,-1880});

    // A stride on the stone just before entering the kitchen keeps its surface.
    const XY Start{-432,-2984};
    auto S = Footing::Spawn(Start, Ground(Start));
    S.Phase = .745;
    const auto Walk = Footing::TryMove(S, {-427,-2984}, .016, 328., false, true, Ground);
    assert(Walk.Accepted && Walk.Count == 1 && Walk.Events[0].Type == Footing::Kind::Step);
    assert(Walk.Events[0].Floor.Material == Stone && S.Floor.Material == Timber);

    // The lateral drop behind a rail also fails the support height limit.
    const XY Rail{-5344,-869};
    S = Footing::Spawn(Rail, Ground(Rail));
    const auto Drop = Footing::TryMove(S, {-5344,-868}, .01, 328., false, true, Ground);
    assert(!Drop.Accepted && Drop.Count == 0 && S.At.Y == Rail.Y && S.Time == 0.);
    std::puts("Farm support, two-way seams and contact material passed");
}
