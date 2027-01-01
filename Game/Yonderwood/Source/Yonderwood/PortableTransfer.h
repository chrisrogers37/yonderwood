#pragma once

#include "PortableWorld.h"

namespace Farm::Portable
{
// Report the whole motion (including lift and release), not just the
// interval when BucketMotion::Busy locks an outing's controls.
struct Activity
{
    bool Motion=false, Crossing=false, Interacting=false;
};

inline bool Safe(const Activity& State)
{
    return !State.Motion && !State.Crossing && !State.Interacting;
}

// The caller resolves the reciprocal route before committing this step.
// A carried pail follows the visitor by definition. A resting one stays put.
inline bool Cross(World& W,const Activity& State,const std::string& From,const std::string& To)
{
    if(!Safe(State) || W.Areas.size()!=2 || From!=W.Visitor.Place || From==To ||
       W.Areas.count(To)==0 || !Valid(W,Ids(W)))return false;
    W.Visitor.Place=To;
    return true;
}

inline bool Rest(World& W,const Activity& State,const std::string& WellId)
{
    if(!Safe(State) || !W.Bucket.Rest.empty() || !Valid(W,Ids(W)) ||
       WellId!=W.Visitor.Place+".yard.well")return false;
    W.Bucket.Rest=WellId;
    return true;
}

inline bool Lift(World& W,const Activity& State,const std::string& PailId)
{
    if(!Safe(State) || PailId!=W.Bucket.Id || !Valid(W,Ids(W)) ||
       W.Bucket.Rest!=W.Visitor.Place+".yard.well")return false;
    W.Bucket.Rest.clear();
    return true;
}
}
