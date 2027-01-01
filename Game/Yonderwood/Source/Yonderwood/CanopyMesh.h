#pragma once

#include "CanopyCrown.h"
#include "CanopyDistance.h"
#include "CanopyPlacement.h"
#include "PlaceDefinition.h"
#include <array>
#include <cmath>

namespace Farm::Canopy
{
// A site owns a seed and a pose. Its branches and leaves stay in tree space.
// Only the site registration knows where a tree grows in the valley.
struct Site
{
    Profile Shape;
    Places::Frame Pose;
    Point3 Fork;
    std::string Id;
    std::uint32_t Seed() const {return DetailSeed(Id);}
};

inline Site At(const Profile& Shape,Places::Frame Pose,Point3 Fork,
               std::string_view Place,std::string_view Tree)
{
    return {Shape,Pose,Fork,Places::Join(Place,Tree)};
}

struct LeafPoint
{
    Point3 Position;
    double Light,Weight;
};

// Two unequal blades share a lifted ridge. Fading contracts each blade into
// the supporting twig, including its wind response. The branch never scales.
inline std::array<LeafPoint,7> Fold(const Spray& S,double Flex,double Scale)
{
    const auto A=S.Root,B=S.Tip,W=S.Wing;
    const double Rise=std::sqrt(W.X*W.X+W.Y*W.Y+W.Z*W.Z);
    auto Point=[&](double T,double Side,double Lift,double Light){
        Point3 P{A.X+Scale*((B.X-A.X)*T+W.X*Side),
                 A.Y+Scale*((B.Y-A.Y)*T+W.Y*Side),
                 A.Z+Scale*((B.Z-A.Z)*T+W.Z*Side+Rise*Lift)};
        return LeafPoint{P,S.Light*Light,Scale*TipWeight(Flex,T)};
    };
    return {Point(0,0,0,.77),Point(.42,-1,.08,.97),Point(.53,0,.47,1.21),
            Point(.57,.88,.11,1.06),Point(.84,-.58,-.07,1.11),
            Point(1,0,0,1.33),Point(.92,.36,-.12,1.18)};
}

inline constexpr int Faces[][3]={{0,1,2},{0,2,3},{1,4,2},{2,4,5},{2,5,6},{2,6,3}};
}
