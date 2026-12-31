#pragma once
#include <algorithm>

namespace Farm
{
// Existing identifiers are also used in saved rehearsal observations.
enum class Aim {None,Shelf,Near,Far,Berries,Lake,Door,Greet,Pat,Garden,Post,Barn,Pot,Table,Occupied,Hay,Blanket,Parcel,Eat,Join,Seeds,Pantry,Crock,Potter,Fergus,Lantern,Workbox,Lavender,Bench,
                Spinner,Bell,Stone,Badge,Hollow,Rustle,Chimes,Scales,Well,Boat,Chamomile,HerbBench,ClimbLoft,LeaveLoft,Marigold,Yarrow,Pail,DrawWater,Trough,PailRest};
inline bool IsFarmObject(Aim Item)
{
    return Item==Aim::Spinner||Item==Aim::Bell||Item==Aim::Stone||Item==Aim::Badge||Item==Aim::Hollow;
}

// Three motions settle independently. The badge and oak door remember their
// position until the outing ends. None of these actions spends a resource.
struct FarmObjects
{
    double SpinAge=10, BellAge=10, StoneAge=10, Gesture=10;
    double Badge=0,Door=0;
    bool Night=false,Open=false;
    Aim Last=Aim::None;

    bool CanUse(Aim Item) const {
        if(Gesture<.9)return false;
        switch(Item){
            case Aim::Spinner:return SpinAge>=4.;
            case Aim::Bell:return BellAge>=2.8;
            case Aim::Stone:return StoneAge>=3.8;
            case Aim::Badge:case Aim::Hollow:return true;
            default:return false;
        }
    }
    bool Use(Aim Item){
        if(!CanUse(Item))return false;
        switch(Item){
            case Aim::Spinner:SpinAge=0;break;
            case Aim::Bell:BellAge=0;break;
            case Aim::Stone:StoneAge=0;break;
            case Aim::Badge:Night=!Night;break;
            case Aim::Hollow:Open=!Open;break;
            default:return false;
        }
        Last=Item; Gesture=0;
        return true;
    }
    void Advance(double Dt){
        if(Dt<=0)return;
        const double Previous=Gesture;
        for(double* Age:{&SpinAge,&BellAge,&StoneAge,&Gesture})*Age=std::min(10.,*Age+Dt);
        const double Motion=std::clamp((Gesture-.2)/.6,0.,1.);
        if(Previous>=.8)return;
        if(Last==Aim::Badge)Badge=Night?Motion:1.-Motion;
        if(Last==Aim::Hollow)Door=Open?Motion:1.-Motion;
    }
};
}
