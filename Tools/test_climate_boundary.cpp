#include "../Game/Yonderwood/Source/Yonderwood/ClimateBoundary.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace Farm::Climate;

static bool Same(Environment a, Environment b)
{
    return a.Cloud == b.Cloud && a.Precipitation == b.Precipitation &&
           a.Mist == b.Mist && a.Wind == b.Wind;
}

static constexpr Environment Home{0.25, 0., 1., 0.5};
static constexpr Environment Away{0.75, 1., 0., 2.};

static void Endpoints()
{
    assert(AcrossWeight(-260.) == 0. && AcrossWeight(260.) == 1.);
    assert(AcrossWeight(-130.) == 0.15625 && AcrossWeight(130.) == 0.84375);
    assert(AcrossWeight(0.) == 0.5);
    const double far = std::numeric_limits<double>::max();
    assert(AcrossWeight(-far) == 0. && AcrossWeight(far) == 1.);
    const double invalid = std::numeric_limits<double>::quiet_NaN();
    assert(AcrossWeight(invalid) == 0.);
    assert(Same(AcrossBlend(Home, Away, invalid), Home));
    assert(Same(AcrossBlend(Home, Away, -1.), Home));
    assert(Same(AcrossBlend(Home, Away, 2.), Away));
    assert(Same(AcrossBlend(Home, Away, 0.), Home));
    assert(Same(AcrossBlend(Home, Away, 1.), Away));
    const Environment thin{0.013, 0.017, 0.011, 0.023};
    assert(Same(AcrossBlend(Away, thin, 1.), thin));
    assert(Same(AcrossBlend(thin, thin, 0.33), thin));
    assert(Same(AcrossBlend(Home, Away, 0.5), {0.5, 0.5, 0.5, 1.25}));
}

static void Traverse(double speed, double seconds)
{
    // Accepted road projections. Center one complete frame on the steepest part.
    const double step = speed * seconds;
    const int extent = static_cast<int>(260. / step) + 2;
    double peak = 0.;
    for (int i = -extent; i < extent; ++i)
    {
        const double start = (i - 0.5) * step;
        const double end = (i + 0.5) * step;
        const double a = AcrossWeight(start);
        const double b = AcrossWeight(end);
        assert(0. <= a && a <= b && b <= 1.);
        assert(std::abs(AcrossWeight(-end) + b - 1.) < 1e-12);
        assert(b - a <= 1.5 * step / 520. + 1e-12); // Peak smoothstep slope.
        peak = std::max(peak, b - a);

        const Environment before = AcrossBlend(Home, Away, a);
        const Environment after = AcrossBlend(Home, Away, b);
        assert(after.Precipitation == b);
        assert(Same(AcrossBlend(Home, Home, b), Home));
        assert(Same(AcrossBlend(Home, Away, AcrossWeight(end)), after)); // Pause.
        assert(Same(AcrossBlend(Home, Away, AcrossWeight(start)), before)); // Reverse.
    }
    assert(peak > 0.);
    std::printf("%.0f cm/s %.3f ms peak %.9f\n", speed, seconds * 1000., peak);
}

int main()
{
    Endpoints();
    for (double speed : {328., 630.})
        for (double seconds : {1. / 30., 1. / 60., 1. / 120., 0.050, 0.080})
            Traverse(speed, seconds);
}
