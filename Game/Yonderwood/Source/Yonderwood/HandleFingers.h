#pragma once
#include "HandleGrip.h"
#include <algorithm>
#include <cmath>

namespace Farm::HandleFingers
{
// Model the right hand once. In palm space X reaches forward, Y faces
// out of the back of the hand, and Z runs along the bar to the index.
// The arm builder mirrors skin, nails and normals together for the left.
template<class Joint>
auto Pose(Joint (&Bones)[5],int Index,double Curl)
{
    using V=decltype(Bones[0].Center);
    const V Bar=HandleGrip::Anchor<V>();
    const bool Thumb=Index==4;
    if(Thumb){
        // The saddle sits high in the heel. The distal pad bears against
        // the near side of the bar between the first two fingertips.
        Bones[0]={Bar+V{-7.35,2.75,1.52},1.10};
        Bones[1]={Bar+V{-6.20,2.00,3.00},1.86};
        Bones[2]={Bar+V{-3.87,-.11,3.87},1.57};
        Bones[3]={Bar+V{-2.64,-1.16,2.88},1.24};
        Bones[4]={Bar+V{-1.68,-1.95,.93},1.06};
    }else{
        // Knuckle, proximal and distal joints, then tip. Follow the
        // knuckle arch and leave the shorter little finger less wrapped.
        // These offsets include the lofted skin over a 3 cm diameter bar.
        struct Arc { V Knuckle,Proximal,Distal,Tip; double R; };
        const Arc Held[]={
            {{ .42,2.71, 3.17},{2.41,.77, 3.23},{1.68,-1.85, 3.20},{-.52,-2.41, 3.10},1.03},
            {{ .58,2.74, 1.06},{2.44,.48, 1.08},{1.34,-2.06, 1.04},{-.62,-2.28, 1.04}, .99},
            {{ .35,2.72, -.96},{2.39,.53, -.98},{1.39,-1.99,-1.03},{-.68,-2.24,-1.01}, .94},
            {{-.11,2.72,-2.86},{2.24,.95,-2.92},{1.91,-1.44,-2.98},{ .16,-2.24,-2.97},.877}
        };
        const Arc& A=Held[Index];
        Bones[0]={Bar+V{-1.15-.1*Index,3.22-.06*Index,3.12-2.08*Index},1.14*A.R};
        Bones[1]={Bar+A.Knuckle,1.04*A.R};
        Bones[2]={Bar+A.Proximal,.96*A.R};
        Bones[3]={Bar+A.Distal,.87*A.R};
        Bones[4]={Bar+A.Tip,.80*A.R};
    }

    // The little finger gathers first. Let the knuckles lead the distal
    // joints and the thumb close last. Reverse the sequence on release.
    // Rotate each link at constant length, retaining a curl in repose.
    V Last=Bones[1].Center;
    for(int J=2;J<=4;++J){
        const V Bone=Bones[J].Center-Last;
        Last=Bones[J].Center;
        const double Start=(Thumb?.21:.05*(3-Index))+.025*(J-2);
        // The seventh of eight baked steps holds the four fingers shut.
        const double T=std::clamp((Curl-Start)/(Thumb?.74:.675),0.,1.);
        V Direction;
        if(Thumb){
            const V Rest[]={{2.15,-1.76,1.69},{.82,-1.85,.38},{1.06,-1.96,-.54}};
            Direction=Rest[J-2]*(1.-T)+Bone*T;
        }else{
            constexpr double Rest[]={-.14,-.48,-.78};
            const double Open=Rest[J-2]-.07*Index;
            const double Yaw=Open+(std::atan2(Bone.Y,Bone.X)-Open)*T;
            const double Fan=(1.5-Index)*.095;
            Direction=V{std::cos(Yaw),std::sin(Yaw),Fan+(Bone.Z/std::hypot(Bone.X,Bone.Y)-Fan)*T};
        }
        Bones[J].Center=Bones[J-1].Center+Direction.GetSafeNormal()*Bone.Size();
    }
    // Digit builds the nail normal from the tangent crossed with this axis.
    return Thumb?V{.32,-.66,.67}.GetSafeNormal():V{0.,0.,-1.};
}
}
