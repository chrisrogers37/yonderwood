#pragma once

#include "ClimateCatalog.h"
#include <string>
#include <string_view>

namespace Farm::Climate
{
// On failure Out is unchanged and Error identifies the rejected field.
bool Import(std::string_view Json, Catalog& Out, std::string& Error);
}
