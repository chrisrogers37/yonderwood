#pragma once

#include <string_view>

class FJsonObject;

namespace Farm::Climate
{
// Rehearsal snapshots only. Report the loaded data without advancing weather.
void Observe(FJsonObject& State, std::string_view PlaceId);
}
