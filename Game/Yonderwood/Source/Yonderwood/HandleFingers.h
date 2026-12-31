#pragma once
#include "HandleGrip.h"
#include <algorithm>
#include <cmath>

namespace Farm::HandleFingers
{
// Model the right hand once. In palm space X reaches forward, Y faces
// out of the back of the hand, and Z runs along the bar to the index.
// The arm builder mirrors skin, nails and normals together for the left.
enum class Profile { Bail, Upright, Rung };

template<class Joint>
auto Pose(Joint (&Bones)[5],int Index,double Curl,Profile Kind=Profile::Bail)
{
    using V=decltype(Bones[0].Center);
    const V Bar=HandleGrip::Anchor<V>();
    const bool Thumb=Index==4;
    if(Thumb){
        // Fan out from the heel, then cross the bar on the opposite side
        // to the fingertips. The upright grip bears high by the index,
        // the loaded bail locks lower and the rung sits between the two.
        Bones[0]={Bar+V{-7.35,2.75,1.52},1.10};
        Bones[1]={Bar+V{-6.36,2.23,2.53},1.86};
        // The three links measure 3.03, 1.94 and 2.30 cm in each grip.
        struct Opposition { V Base,JointCenter,Tip; };
        const Opposition Upright={{-4.70,.55,4.43},{-2.98,-.31,4.15},{-1.82,-2.15,3.40}};
        const Opposition Rung={{-4.58,.34,4.09},{-2.91,-.62,3.86},{-1.70,-2.12,2.60}};
        const Opposition Bail={{-4.37,.19,3.55},{-2.75,-.88,3.59},{-1.71,-2.10,1.94}};
        const Opposition& At=Kind==Profile::Upright?Upright:Kind==Profile::Rung?Rung:Bail;
        Bones[2]={Bar+At.Base,1.57};
        Bones[3]={Bar+At.JointCenter,1.24};
        Bones[4]={Bar+At.Tip,1.06};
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
        // Stagger the wrap around the cylinder. Give the index room for
        // the opposing thumb and let the little finger curl under the load.
        constexpr double Upright[]={.16,.09,.04,-.06};
        constexpr double Rung[]={.07,.06,.03,-.09};
        constexpr double Bail[]={.04,.07,.015,-.11};
        const double Roll=(Kind==Profile::Upright?Upright:Kind==Profile::Rung?Rung:Bail)[Index];
        const double S=std::sin(Roll),C=std::cos(Roll);
        auto Wrap=[&](V P){return Bar+V{P.X*C-P.Y*S,P.X*S+P.Y*C,P.Z};};
        Bones[1]={Wrap(A.Knuckle),1.04*A.R};
        Bones[2]={Wrap(A.Proximal),.96*A.R};
        Bones[3]={Wrap(A.Distal),.87*A.R};
        Bones[4]={Wrap(A.Tip),.80*A.R};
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
            const V Rest[]={{1.86,-1.82,2.12},{1.08,-1.62,.84},{1.15,-1.90,-.22}};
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
    return Thumb?V{.22,-.39,.86}.GetSafeNormal():V{0.,0.,-1.};
}
}
