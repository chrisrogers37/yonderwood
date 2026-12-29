#pragma once

namespace Farm
{
inline constexpr const char* FergusBusy()
{
    return "Best let him finish that knot.";
}

inline constexpr const char* FergusGreeting(bool Returning)
{
    return Returning?
        "Back again? You'll know that wheel by ear soon." :
        "There. That'll hold. Good to see you down this way.";
}
}
