#pragma once
#include "CoreMinimal.h"

class UProceduralMeshComponent;

namespace Farm
{
// Eye-local palm centres. Pose names are also used by the packaged walks.
enum class Grip { Empty, Reach, Pick, Bowl, Cloth, Handle, Basket, Hay, Bite, Dip, Stir, Stalk, Latch, Rim, Cradle, Stroke, Count };
inline const TCHAR* GripName(Grip Style)
{
    static const TCHAR* Names[]={TEXT("empty"),TEXT("reach"),TEXT("pick"),TEXT("bowl"),
        TEXT("cloth"),TEXT("handle"),TEXT("basket"),TEXT("hay"),TEXT("bite"),TEXT("dip"),
        TEXT("stir"),TEXT("stalk"),TEXT("latch"),TEXT("rim"),TEXT("cradle"),TEXT("stroke")};
    static_assert(UE_ARRAY_COUNT(Names)==int(Grip::Count));
    return Names[int(Style)];
}

struct HandPose
{
    Grip Style=Grip::Empty;
    FVector At=FVector::ZeroVector;
    FRotator Facing=FRotator::ZeroRotator;
    double Curl=1.; // splayed to held
    double Load=0.; // signed wrist effort, -1 to 1
};

// Palm centres relative to the blue bowl foot. Rotate the support
// hand itself another 40 degrees toward the centre after positioning.
inline const FVector RimPalm(-5.7,12.4,4.9);
inline const FVector CradlePalm(-6.,-5.,-1.8);
inline constexpr double CradleYaw=40.;

inline constexpr double StirHeight=56.;
inline constexpr double StirRadius=1.07;
inline const FVector StirAnchor(3.8,-2.95,0);
double HandleSurfaceError(UProceduralMeshComponent& Arm,bool Left);
double StirSurfaceError(UProceduralMeshComponent& Arm,const FTransform& Spoon);
// Sample the posed stroke mesh, from index to little finger.
bool StrokeNails(UProceduralMeshComponent& Arm,FVector (&World)[4]);

// Only the moving fingers need intermediate poses. Both hands reuse
// their scratch buffers across all grips.
struct ArmMotion
{
    struct Frame { TArray<FVector> Points,Normals; };
    struct Rig
    {
        Frame Held;
        TArray<Frame> Flexion;
        double LastCurl=-1,LastLoad=-2;
        FVector LastShoulder=FVector::ZeroVector;
        FVector ForearmBack=-FVector::ForwardVector;
    };
    Rig Shapes[int(Grip::Count)];
    Frame Output;
};
}
