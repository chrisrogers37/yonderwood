#pragma once
#include "Clay.h"
#include "Valley.h"

namespace Farm::LandscapeGrid
{
constexpr int WestCells=204, H=480, W=680, Cell=40;
// Only the distant corners beyond the stockyard and the far river bank.
// Keep the playable surface and the full extent of the near woods intact.
inline double FarBankWeight(Point P)
{
    return Ease(8200.,9820.,-P.X)*Ease(10400.,12600.,FMath::Abs(P.Y));
}
inline double GroundZ(Point P)
{
    const double X=P.X,Y=P.Y;
    double Z=Valley::Bed(P);
    if(X>7950||FMath::Abs(Y)>11930)Z+=FMath::Max(0.,FMath::Max(X-7950.,FMath::Abs(Y)-11930.))*.58;
    const double Blend=FarBankWeight(P);
    if(Blend>0){
        const double Rise=Ease(10400.,13800.,FMath::Abs(Y));
        const double Fold=Wave(X*.33,Y*.41)+.39*Wave(Y*.78,X*.81);
        Z=FMath::Lerp(Z,180.+Rise*(460.+510.*Fold)+120.*Wave(X,Y),Blend);
    }
    return Z;
}

// Match the two triangles of Landscape's 40 cm cells. The analytic height
// can miss the actual face along the steep cuts beside the stock lane.
struct Soil
{
    V Foot,Normal;
    explicit Soil(Point P)
    {
        double X=Cell*FMath::FloorToDouble(P.X/Cell),Y=Cell*FMath::FloorToDouble(P.Y/Cell);
        double A=GroundZ({X,Y}),B=GroundZ({X+Cell,Y+Cell});
        bool East=P.X-X>P.Y-Y;
        double C=GroundZ(East?Point(X+Cell,Y):Point(X,Y+Cell));
        double DX=(East?C-A:B-C)/Cell,DY=(East?B-C:C-A)/Cell;
        Foot=V(P,A+DX*(P.X-X)+DY*(P.Y-Y));
        Normal=V(-DX,-DY,1).GetSafeNormal();
    }
    V Along(double Angle) const
    {
        V D(FMath::Cos(Angle),FMath::Sin(Angle),0);
        return (D-Normal*(D|Normal)).GetSafeNormal();
    }
};
}
