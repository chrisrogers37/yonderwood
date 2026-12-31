#pragma once
#include "ObjectOffer.h"

namespace Farm
{
// Row identifies the aimed pail or trough. At the stand it is the visible
// occupant, or -1 for an empty stand. Busy excludes the held pail itself.
inline ObjectOffer DecidePailOffer(Aim Item,int Row,int Held,bool Full,bool TroughFull,
                                   int WellOccupant,bool Busy)
{
    auto Valid=[](int Id){return Id==0||Id==1;};
    const bool Carrying=Valid(Held);
    auto Offer=[&](bool Allowed,const char* Verb){
        const bool Ready=Allowed&&!Busy&&(Held==-1||Carrying);
        return ObjectOffer{true,Ready,Ready?Verb:""};
    };
    switch(Item){
        case Aim::Pail:
            return Carrying?Offer(Row==Held,"Return the bucket"):
                            Offer(Valid(Row)&&Row!=WellOccupant,"Take the bucket");
        case Aim::PailRest:
            return Carrying?Offer(Row==-1&&WellOccupant==-1,"Set down the bucket"):
                            Offer(Valid(Row)&&Row==WellOccupant,"Take the bucket");
        case Aim::DrawWater:
            return Offer(Carrying&&!Full,"Fill bucket at well");
        case Aim::Trough:
            return Offer(Valid(Row),Carrying&&Full&&!TroughFull?"Pour water into trough":"Check water");
        default:return {};
    }
}
}
