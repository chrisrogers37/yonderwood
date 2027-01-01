#pragma once
#include <cmath>
#include <cstdint>
#include <optional>

namespace Farm::Weather
{
struct Window
{
    std::int64_t Period;
    double Elapsed;
};

// Same century bound as the absolute outing clock.
inline constexpr double MaxWorldHours = 876000.;

inline double WorldSeconds(double absoluteHours)
{
    if (!(absoluteHours >= 0. && absoluteHours <= MaxWorldHours)) return -1.;

    // Recover integral snapshot seconds after division into hours. Multiplication
    // can also round a neighboring hour onto the edge. Preserve its side without
    // snapping fractional time inside an arbitrary tolerance.
    const double seconds = absoluteHours * 3600.;
    const double edge = std::round(seconds);
    const double edgeHour = edge / 3600.;
    if (absoluteHours == edgeHour) return edge;
    if (seconds == edge)
        return std::nextafter(edge, absoluteHours < edgeHour ? edge - 1. : edge + 1.);
    return seconds;
}

inline std::optional<Window> Locate(double worldSeconds, std::uint32_t periodSeconds)
{
    if (!periodSeconds || !(worldSeconds >= 0. && worldSeconds <= MaxWorldHours * 3600.))
        return std::nullopt;

    // Divide whole seconds so a fractional instant cannot round into the next slot.
    const auto period = static_cast<std::int64_t>(worldSeconds) / periodSeconds;
    return Window{period, worldSeconds - period * periodSeconds};
}
}
