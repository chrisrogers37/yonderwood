#pragma once
#include "VillageExterior.h"
#include "Woodwork.h"

namespace Farm::Village
{
// Work one side at a time. The joinery between sides consumes the same
// weathering stream as the tiles, in each building's own order.
struct RoofSlope
{
    V Along, Step, A, B, Drop, Eave;

    RoofSlope(Clay& Mesh, FRandomStream& Rand, const RoofPlan& Plan, double Side)
        : Along(Vector(Plan.Along)), Step(Vector(Plan.Fall(Side))),
          A(Vector(Plan.Peak)-Along*Plan.HalfSpan()),
          B(Vector(Plan.Peak)+Along*Plan.HalfSpan()),
          Drop(Step*Plan.Rows), Eave(Vector(Plan.Eave(Side)))
    {
        Mesh.Quad(A,B,B+Drop,A+Drop,Lumber(Dye(Plan.Soffit),Along));
        const int First=Mesh.Colors.Num();
        Tiling(Mesh,Rand,A+Along*6+V(0,0,5)+Step*Plan.Offset,Along,Step,Plan.Tiles,Plan.Rows,24);
        // Tint only this slope, preserving the irregular wear beneath the glaze or slate.
        for(int I=First;I<Mesh.Colors.Num();++I){
            Color& C=Mesh.Colors[I];
            C.R*=Plan.Red; C.G*=Plan.Green; C.B*=Plan.Blue;
        }
    }

    void EaveBeam(Clay& Mesh, FRandomStream& Rand, V Offset, double Extension,
                  double Width, double Height, Color Stain) const
    {
        const V Overhang=Along*Extension;
        Hew(Mesh,Rand,A+Drop+Offset-Overhang,B+Drop+Offset+Overhang,Width,Height,Stain);
    }
};
}
