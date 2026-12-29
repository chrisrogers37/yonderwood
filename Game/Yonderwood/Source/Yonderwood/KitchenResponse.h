#pragma once
#include <algorithm>

namespace Farm
{
// Recipe bits follow the garden rows. Sharp radishes get a questioning
// tilt, softer roots a gentler look, a full pot a wider gesture.
struct SupperExpression
{
    double Tilt, Lift, Brows;
};

inline const SupperExpression& RemarkFor(int Recipe)
{
    static constexpr SupperExpression Remarks[]={
        {-3.,.74,.58},
        {8.,.93,1.},
        {-5.,.81,.66},
        {5.,.86,.83},
        {-7.,.93,.94},
        {7.,.96,.96},
        {-6.,.89,.77},
        {6.,1.,1.}
    };
    return Remarks[Recipe>=0 && Recipe<8?Recipe:0];
}

struct SupperGesture
{
    double Bowl,Hand,Brow,Nod,Tilt;
};

inline SupperGesture SupperResponse(int Recipe,double Seconds)
{
    const auto& Reply=RemarkFor(Recipe);
    auto Rise=[Seconds](double Start,double End){
        const double U=std::clamp((Seconds-Start)/(End-Start),0.,1.);
        return U*U*(3.-2.*U);
    };
    return {
        Rise(.46,1.18)*(1.-Rise(1.55,2.21)),
        Reply.Lift*Rise(1.68,2.53)*(1.-Rise(2.83,3.88)),
        Reply.Brows*Rise(1.86,2.34)*(1.-Rise(2.72,3.38)),
        Rise(3.01,3.37)*(1.-Rise(3.44,3.96)),
        Reply.Tilt*Rise(1.49,2.43)*(1.-Rise(2.92,4.28))
    };
}
}
