#pragma once

#include "ClimateCatalog.h"
#include "Containers/UnrealString.h"

namespace Farm::Climate
{
// BeginPlay performs the first access. Restarting the evening reuses the same data.
const Catalog& PackagedCatalog();
const FString& PackagedClimateHash();
}
