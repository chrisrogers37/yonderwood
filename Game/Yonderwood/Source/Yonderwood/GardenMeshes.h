#pragma once
#include "CoreMinimal.h"
#include "GardenMeshes.generated.h"

class UProceduralMeshComponent;

USTRUCT()
struct FGardenRowMeshes
{
    GENERATED_BODY()

    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Soil;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Sprouts;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Roots;
};

USTRUCT()
struct FGardenCropMeshes
{
    GENERATED_BODY()

    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Bulb;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Stem;
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Picked;
};

// Keep this on the walker as a transient UPROPERTY so GC sees the entire graph.
USTRUCT()
struct FGardenMeshes
{
    GENERATED_BODY()

    UPROPERTY(Transient) TArray<FGardenRowMeshes> Rows;
    UPROPERTY(Transient) FGardenCropMeshes Crops[3];
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Crumbs[9];
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Basket;

    // Restore any hidden section before replacing bindings. Restart reuses them.
    void Prepare();
    bool IsComplete() const;
    SIZE_T AllocatedBytes() const { return Rows.GetAllocatedSize(); }
};
