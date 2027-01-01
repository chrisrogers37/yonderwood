#pragma once

#include "CoreMinimal.h"
#include "CanopyMesh.h"
#include <vector>

class FJsonObject;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;

namespace Farm
{
struct Clay;

struct CanopyCounts
{
    int32 Trees=0,Components=0,Vertices=0,Triangles=0;
    int32 WoodVertices=0,WoodTriangles=0,LeafVertices=0,LeafTriangles=0;
    int64 Bytes=0;
};

// The permanent crown shares the existing scenery batches. This owner only
// retires the fine tips it mounted. Neither path participates in collision.
class LivingCanopy
{
public:
    void Plant(Clay& Wood,Clay& Leaves,const Canopy::Site& Site);
    void Bind(USceneComponent* Parent,UMaterialInterface* Wind);
    void Update(const FVector& View);
    void Retire();
    CanopyCounts Counts() const;
    void Record(FJsonObject& State) const;

private:
    struct Tree
    {
        Canopy::Site Site;
        TWeakObjectPtr<UProceduralMeshComponent> Tips;
        TArray<Canopy::Spray> Sprays;
        int32 Level=0;

        void Release();
        void Show(int32 Next,USceneComponent* Parent,UMaterialInterface* Wind);
    };
    // Site carries a standard string. Use C++ moves when the collection
    // grows, including implementations with self-referencing short strings.
    std::vector<Tree> Trees;
    TWeakObjectPtr<USceneComponent> Ground;
    TWeakObjectPtr<UMaterialInterface> Foliage;
    CanopyCounts Permanent;
};
}
