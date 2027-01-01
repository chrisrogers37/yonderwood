#pragma once
#include "Garden.h"
#include <cstdint>

namespace Farm::Distant
{
// The scheduler supplies one event per plot at dawn. Pass the final world
// second (before, dawn] to the same growth rule used during nearby play.
inline void ApplyGardenDawn(Garden& plot, std::int64_t dueSecond)
{
    const double dawn = dueSecond / 3600.;
    plot.Advance(dawn - 1. / 3600., dawn);
}
}
