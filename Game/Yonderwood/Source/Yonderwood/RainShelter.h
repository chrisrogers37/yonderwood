#pragma once

#include "VillagePlans.h"
#include <cmath>
#include <cstddef>

namespace Farm::RainShelter
{
// Local centimetres. Gables fall on both sides of the ridge, lean-tos
// fall toward local -Y. Rotate the whole assembly with its place frame.
enum class Shape { RidgeX, RidgeY, LeanTo };

struct Roof
{
    Places::Vec Peak;
    Shape Form;
    double HalfSpan, Reach, Pitch;

    bool Intersects(Places::Vec p,double radius,bool footprintOnly) const
    {
        const double dx=p.X-Peak.X, dy=p.Y-Peak.Y;
        const double along=Form==Shape::RidgeY ? dy : dx;
        const double run=Form==Shape::LeanTo ? -dy : std::abs(Form==Shape::RidgeY ? dx : dy);
        if(std::abs(along)>HalfSpan+radius || run>Reach+radius || run < -radius)return false;
        // A streak can reach uphill and below its center at the same time.
        const double uphill=run>radius ? run-radius : 0.;
        return footprintOnly || p.Z-radius<=Peak.Z-uphill*Pitch;
    }
};

constexpr Roof Gable(const Village::RoofPlan& roof)
{
    return {roof.Peak,roof.Along.X ? Shape::RidgeX : Shape::RidgeY,
            roof.HalfSpan(),roof.Rows*roof.CourseRun(),roof.Pitch()};
}

struct Building
{
    Places::Frame Frame;
    const Roof* Roofs;
    std::size_t Count;

    template<std::size_t N>
    constexpr Building(Places::Frame frame,const Roof (&roofs)[N]):Frame(frame),Roofs(roofs),Count(N){}

    bool Intersects(Places::Vec world,double radius,bool footprintOnly) const
    {
        const auto p=Frame.Local(world);
        for(std::size_t i=0;i<Count;++i)
            if(Roofs[i].Intersects(p,radius,footprintOnly))return true;
        return false;
    }
};

// Barn.cpp soffit spans -389 to +399 cm. HerbWorkshop.cpp seats its
// high edge 306 cm over the raised floor.
inline constexpr Roof Barn[]={
    {{5,0,623},Shape::RidgeX,394,418,15./22},
    {{-112,-360,22+306},Shape::LeanTo,254,650,2.75/25}
};
// Cottage.cpp main tiles, attic gable, sleeping wing and Porch.cpp eyebrow.
inline constexpr Roof Cottage[]={
    {{0,0,645},Shape::RidgeY,510,429,14.15/21},
    // Eight 22 cm tiles from x=-394, plus the staggered half tile.
    // The first course is 6 cm down the 1:1 slope from the ridge.
    {{-229.5,-234,658},Shape::RidgeX,93.5,118,1},
    {{164,-446,351},Shape::LeanTo,215,506,3./22},
    {{-451,0,361},Shape::RidgeX,90,194,12.6/23}
};
inline constexpr Roof Mill[]={Gable(Village::MillRoof),Gable(Village::AnnexRoof)};
inline constexpr Roof Pottery[]={Gable(Village::PotteryRoof),Gable(Village::DryingRoof)};
inline constexpr Building Buildings[]={
    {{{942,-1210,0},0},Barn},{{{-82,-2984,0},0},Cottage},
    {Village::MillFrame,Mill},{Village::PotteryFrame,Pottery}
};

template<std::size_t N>
struct Candidates
{
    const Building* Items[N]{};
    std::size_t Count=0;

    // Supply a sphere or the projected disk at the lowest end of a streak.
    bool Covered(double x,double y,double z,double radiusCm) const
    {
        for(std::size_t i=0;i<Count;++i)
            if(Items[i]->Intersects({x,y,z},radiusCm,false))return true;
        return false;
    }

    double Exposure(double x,double y,double z) const
    {
        return Covered(x,y,z,0.) ? 0. : 1.;
    }
};

// Rebuild once at the current eye. Include drift and ribbon width in range.
// The building list and roof arrays must outlive the returned view.
template<std::size_t N>
inline Candidates<N> Nearby(double x,double y,double rangeCm,const Building (&buildings)[N])
{
    Candidates<N> result;
    for(const auto& building:buildings)
        if(building.Intersects({x,y,0},rangeCm,true))result.Items[result.Count++]=&building;
    return result;
}

inline auto Nearby(double x,double y,double rangeCm)
{
    return Nearby(x,y,rangeCm,Buildings);
}

inline bool Covered(double x,double y,double z,double radiusCm)
{
    return Nearby(x,y,radiusCm).Covered(x,y,z,radiusCm);
}

// Gameplay indoors is independent. Keep outdoor rain visible from shelter.
inline double Exposure(double x,double y,double z)
{
    return Nearby(x,y,0.).Exposure(x,y,z);
}
}
