#pragma once
#include "CoreMinimal.h"
#include "NearbyIndex.h"
#include "Footing.h"

class FJsonObject;

namespace Farm
{
using Point=FVector2D;
inline double Ease(double A,double B,double V)
{
    double T=FMath::Clamp((V-A)/(B-A),0.,1.);
    return T*T*(3-2*T);
}
inline double Sq(double A){return A*A;}
inline double Wave(double X,double Y)
{
    return FMath::Sin(X*.002+Y*.0013)*.48+FMath::Cos(X*.004-Y*.002)*.27+FMath::Sin(X*.006+Y*.008)*.18;
}
inline Point XY(FVector A){return {A.X,A.Y};}
inline Point Pixel(double U,double V){return Point((512-V)*15.625,(U-768)*15.625);}

struct Valley
{
    // Keep the authored traversal order for the map and seeded detail passes.
    TArray<TArray<Point>> Trails;
    const TArray<Point>& Trail(const FString& Key) const;
    TArray<TArray<Point>> MeadowTrails() const;
    TArray<FBox2D> Walls;
    Nearby::Index WallIndex;
    Point Step,Berry,Stray,Gate,Bridge,Shelf,Places[2],Chair,Mending;
    double ShelfZ=154,TableZ=103;
    int Seed=0;
    void Read(const FJsonObject& Data);
    static double TrailDistance(Point P,const TArray<Point>& Route);
    double Path(Point P) const;
    static Point Plant(int Row,int Column){return {-785.-Column*88,-2605.+Row*118};}
    static double Lake(Point P);
    static double Stream(double Y);
    static double OriginalStream(double Y);
    static double Water(Point P);
    static double CreekSide(Point P);
    static double Bed(Point P);
    static Footing::Support Ground(Footing::XY P);
    static double Height(Point P);
    static const char* PlaceId(Point P);
    static bool Indoors(Point P);
    static bool IsBridge(Point P);
    static double Deck(Point P);
    static FVector At(Point P,double Z=0){return FVector(P,Height(P)+Z);}
    void Block(Point P,double W,double L)
    {
        const Point Half(W*.5,L*.5);
        Walls.Add(FBox2D(P-Half,P+Half));
        const auto& box=Walls.Last();
        const auto handle=WallIndex.Insert({box.Min.X,box.Min.Y,box.Max.X,box.Max.Y});
        if(!handle)UE_LOG(LogTemp,Fatal,TEXT("Invalid wall extents"));
    }
    static bool InBounds(Point P);
    bool ClearWalls(Point P,double Radius,const Point* From) const;
    bool CanStand(Point P,double Radius=26,const Point* From=nullptr) const;
    double Depth(Point P) const;
    Point HisChair()const{return Places[0]-Point(86.,0.);}
    static Point HayRack(){return {-355,-452};}

    bool InPen(Point P) const {return P.X>-600&&P.X<815&&P.Y>-820&&P.Y<680;}
private:
    TMap<FString,int32> TrailIndices;
};
}
