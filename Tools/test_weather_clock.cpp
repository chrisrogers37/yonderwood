#include "../Game/Yonderwood/Source/Yonderwood/WeatherClock.h"
#include "../Game/Yonderwood/Source/Yonderwood/OutingClock.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

using Farm::Weather::Locate;
using Farm::Weather::WorldSeconds;

constexpr unsigned Slot = 14400;
constexpr double Limit = 876000. * 3600.;

static void Check(double seconds, std::int64_t period, double elapsed)
{
    const auto window = Locate(seconds, Slot);
    assert(window && window->Period == period && window->Elapsed == elapsed);
}

static void CheckConversion(double second)
{
    const double hour = second / 3600.;
    assert(WorldSeconds(hour) == second);
    assert(WorldSeconds(std::nextafter(hour, 0.)) < second);
    assert(WorldSeconds(std::nextafter(hour, hour + 1.)) > second);
}

static void CheckRate(int hz)
{
    using namespace Farm::Distant;
    WorldSum sum;
    double hour = 3.5, active = 0.;
    for (int frame = 0; frame < 150 * hz; ++frame)
    {
        const auto tick = Step(1. / hz, 12., false, false);
        hour = sum.Add(hour, tick.WorldHours);
        active += tick.ActiveSeconds;
    }
    Check(WorldSeconds(hour), 1, 0.);
    assert(std::abs(active - 150.) < 1.e-9);

    const auto frozen = Step(1. / hz, 0., false, false);
    Check(WorldSeconds(sum.Add(hour, frozen.WorldHours)), 1, 0.);
    assert(frozen.ActiveSeconds == 1. / hz);
    const auto paused = Step(1. / hz, 12., false, true);
    Check(WorldSeconds(sum.Add(hour, paused.WorldHours)), 1, 0.);
    assert(paused.ActiveSeconds == 0.);
}

int main()
{
    Check(WorldSeconds(0.), 0, 0.);
    Check(WorldSeconds(16.7), 4, 2520.);
    Check(WorldSeconds(79.), 19, 10800.);
    Check(Limit, 219000, 0.);
    for (std::int64_t i = 1; i < 219000; ++i)
    {
        const double edge = i * Slot;
        const double before = std::nextafter(edge, 0.);
        const double after = std::nextafter(edge, edge + 1.);
        Check(before, i - 1, before - (edge - Slot));
        Check(edge, i, 0.);
        Check(after, i, after - edge);
        CheckConversion(edge);
    }
    Check(Slot - 1., 0, Slot - 1.);
    Check(Slot + 1., 1, 1.);
    CheckConversion(3.);
    CheckConversion(115.);
    CheckConversion(3153599999.);
    assert(Locate(WorldSeconds(115. / 3600.), 115)->Period == 1);
    assert(Locate(Limit, 1)->Period == 3153600000LL);
    assert(!Locate(0., 0));
    for (double invalid : {-1., std::numeric_limits<double>::infinity(),
                           std::numeric_limits<double>::quiet_NaN(),
                           std::nextafter(Limit, Limit + 1.)})
        assert(!Locate(invalid, Slot));
    assert(!Locate(WorldSeconds(std::nextafter(876000., 876001.)), Slot));
    for (int hz : {30, 60, 120}) CheckRate(hz);
    std::cout << "Weather clock passed at 30, 60 and 120 Hz across 219000 slots\n";
}
