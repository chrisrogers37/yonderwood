#pragma once

class USceneComponent;
class UMaterialInterface;

namespace Farm
{
struct Valley;
void BuildWayfinding(Valley& Map, USceneComponent* Land, UMaterialInterface* Grain);
}
