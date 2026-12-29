#pragma once
#include "HandForm.h"

namespace Farm::Hands
{
// The little finger gathers first and the index lets go first. Let the
// knuckles lead the tips without easing the whole action a second time.
inline void Release(Joint (&Finger)[5],int Index,double Curl,bool Latch)
{
    V Last=Finger[1].Center;
    for(int J=2;J<=4;++J){
        V Segment=Finger[J].Center-Last;
        Last=Finger[J].Center;
        // The latch leaves the knuckles first. Delay the outer pads
        // and retain more flexion towards the shorter little finger.
        const double Lead=Latch?.31*(Index-1.5)+.14*(J-3):.16*(Index-1.5)+.10*(3-J);
        const double Closed=Curl+Lead*Curl*(1.-Curl);
        constexpr double Rest[]={-.16,-.52,-.76};
        const double Open=Latch?Rest[J-2]-.075*Index:-.09-.12*(J-2)-.047*Index;
        const double Angle=FMath::Atan2(Segment.Y,Segment.X);
        // A fingertip wrapped past -pi reads as a positive angle.
        const double Yaw=Open+Closed*FMath::FindDeltaAngleRadians(Open,Angle);
        V Direction(FMath::Cos(Yaw),FMath::Sin(Yaw),
            FMath::Lerp((1.5-Index)*(Latch?.085:.14),Segment.Z/Segment.Size2D(),Closed));
        Finger[J].Center=Finger[J-1].Center+Direction.GetSafeNormal()*Segment.Size();
    }
}

// Swing the thumb away from the bar at the saddle, then soften the tip.
// Keep each length from the contact pose, including the short middle link.
inline void RelaxLatchThumb(V B,V& C,V& D,V& E,double Curl)
{
    auto Swing=[](V Bone,V Rest,double Open){
        return FMath::Lerp(Bone,Rest,Open).GetSafeNormal()*Bone.Size();
    };
    const V Base=C-B,Middle=D-C,Tip=E-D;
    const double Open=1.-Ease(.08,.98,Curl);
    C=B+Swing(Base,{1.85,-1.74,1.65},Open);
    D=C+Swing(Middle,{.35,-1.35,.1},Open);
    E=D+Swing(Tip,{1.23,-1.55,-.88},1.-Ease(.02,.88,Curl));
}
}
