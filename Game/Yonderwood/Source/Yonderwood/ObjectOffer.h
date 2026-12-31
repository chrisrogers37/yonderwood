#pragma once
#include "CottageObjects.h"
#include "FarmObjects.h"

namespace Farm
{
struct ObjectOffer
{
    bool Managed=false;
    bool Available=false;
    const char* Verb="";
};

inline ObjectOffer DecideOffer(Aim Item, const CottageObjects& Home, const FarmObjects& Yard,
                               bool Moving, bool Crouched, bool Busy)
{
    auto Offer=[Busy](bool Allowed, const char* Verb){
        const bool Ready=Allowed && !Busy;
        return ObjectOffer{true,Ready,Ready?Verb:""};
    };
    switch(Item){
        case Aim::Bench:return Offer(Home.Available()&&!Moving&&!Crouched,"Sit a while");
        case Aim::Lavender:return Offer(Home.CanBrush(),"Brush the lavender");
        case Aim::Spinner:return Offer(Yard.CanUse(Item),"Spin the little bird");
        case Aim::Bell:return Offer(Yard.CanUse(Item),"Ring the yard bell");
        default:return {};
    }
}
}
