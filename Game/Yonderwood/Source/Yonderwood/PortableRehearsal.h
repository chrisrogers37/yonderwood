#pragma once

#include "CoreMinimal.h"

class AHands;
class AWalker;
class FJsonObject;
struct FPortableTrial;
namespace Farm::Nearby { struct Target; }

namespace Farm::Portable
{
// Only the "portable begin" rehearsal command creates a trial.
void Command(AWalker& walker, AHands& hands, const FString& operation);
void Describe(const AWalker& walker, FJsonObject& output);
void Clear(AWalker& walker);
void Rang(AWalker& walker);
const Nearby::Target* VisitingBell(const AWalker& walker);
FVector RestPoint(const AWalker& walker);
}
