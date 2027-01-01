#pragma once

#include "CoreMinimal.h"

class AWalker;
class FJsonObject;
struct FPlaceTrial;

// Only the explicit rehearsal command creates the fixture. It never enters Life,
// the map's seeded generation, the player's inventory or a save.
namespace Farm::Places
{
void ConfigureTrial(AWalker& Walker,const TArray<FString>& Words);
void ClearTrial(AWalker& Walker);
bool PlayTrial(AWalker& Walker,double Dt,bool Press);
void RecordTrial(const AWalker& Walker,FJsonObject& State);
}
