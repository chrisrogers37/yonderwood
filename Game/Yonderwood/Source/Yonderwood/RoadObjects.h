#pragma once
#include "FarmObjects.h"

namespace Farm
{
inline bool IsRoadObject(Aim Item)
{
    return Item==Aim::Rustle||Item==Aim::Chimes||Item==Aim::Scales||Item==Aim::Well||Item==Aim::Boat;
}

// A short reach starts each motion. Walking away lets it finish. The market
// scales and well return to rest without changing any carried goods or water.
struct RoadObjects
{
    double MouseAge=10,ChimeAge=10,ScaleAge=10,WellAge=10,BoatAge=10,Gesture=10;
    Aim Last=Aim::None;
    bool FromPositiveY=false; // Keep the same wrist if the player steps across the pin.

    bool CanUse(Aim Item) const
    {
        if(Gesture<.9)return false;
        switch(Item){
            case Aim::Rustle:return MouseAge>=3.4;
            case Aim::Chimes:return ChimeAge>=3.8;
            case Aim::Scales:return ScaleAge>=3.2;
            case Aim::Well:return WellAge>=4.3;
            case Aim::Boat:return BoatAge>=5.6;
            default:return false;
        }
    }
    bool Use(Aim Item)
    {
        if(!CanUse(Item))return false;
        switch(Item){
            case Aim::Rustle:MouseAge=0;break;
            case Aim::Chimes:ChimeAge=0;break;
            case Aim::Scales:ScaleAge=0;break;
            case Aim::Well:WellAge=0;break;
            case Aim::Boat:BoatAge=0;break;
            default:return false;
        }
        Last=Item;
        Gesture=0;
        return true;
    }
    void Advance(double Dt)
    {
        if(Dt<=0)return;
        for(double* Age:{&MouseAge,&ChimeAge,&ScaleAge,&WellAge,&BoatAge,&Gesture})
            *Age=std::min(10.,*Age+Dt);
    }
};
}
