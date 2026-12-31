#pragma once
#include "Arms.h"
#include "HandleGrip.h"

namespace Farm
{
// Convert the eye-space contact frame to a rig pose in exactly one place.
// Side is -1 for the left hand and +1 for the right. Curl and effort are
// independent. A resting load can be held with little wrist effort.
inline HandPose OnHandle(const HandleGrip::Pose<FVector>& Frame,double Curl,double Effort,
                         HandleFingers::Profile Support=HandleFingers::Profile::Bail)
{
    return {Grip::Handle,Frame.Palm,FRotationMatrix::MakeFromXY(Frame.Forward,Frame.Back).Rotator(),
            Curl,Effort,Support};
}
}
