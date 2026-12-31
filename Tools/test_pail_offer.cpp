#include "../Game/Yonderwood/Source/Yonderwood/PailOffer.h"
#include <cassert>
#include <string_view>

int main()
{
    using namespace Farm;
    auto Check=[](Aim Item,int Row,int Held,bool Full,bool TroughFull,int Occupant,std::string_view Verb){
        for(bool Busy:{false,true}){
            const auto Offer=DecidePailOffer(Item,Row,Held,Full,TroughFull,Occupant,Busy);
            const bool Ready=!Busy&&!Verb.empty();
            assert(Offer.Managed && Offer.Available==Ready);
            assert(Offer.Verb && Offer.Verb==(Ready?Verb:std::string_view{}));
        }
    };
    Check(Aim::PailRest,-1,-1,false,false,-1,"");
    Check(Aim::DrawWater,-1,-1,false,false,-1,"");
    for(int Id:{0,1}){
        const int Other=1-Id;
        Check(Aim::Pail,Id,-1,false,false,Other,"Take the bucket");
        Check(Aim::Pail,Id,-1,false,false,Id,"");
        Check(Aim::PailRest,Id,-1,false,false,Id,"Take the bucket");
        Check(Aim::PailRest,Other,-1,false,false,Id,"");
        Check(Aim::DrawWater,-1,Id,false,false,Other,"Fill bucket at well");
        Check(Aim::DrawWater,-1,Id,true,false,-1,"");
        for(bool Full:{false,true}){
            Check(Aim::Pail,Id,Id,Full,false,Other,"Return the bucket");
            Check(Aim::Pail,Other,Id,Full,false,-1,"");
            Check(Aim::PailRest,-1,Id,Full,false,-1,"Set down the bucket");
            Check(Aim::PailRest,Other,Id,Full,false,Other,"");
            Check(Aim::PailRest,-1,Id,Full,false,Other,"");
        }
        Check(Aim::Trough,Id,-1,false,false,-1,"Check water");
        for(int Held:{0,1}){
            Check(Aim::Trough,Id,Held,false,false,-1,"Check water");
            Check(Aim::Trough,Id,Held,true,true,-1,"Check water");
            Check(Aim::Trough,Id,Held,true,false,-1,"Pour water into trough");
        }
    }
    for(int Bad:{-2,2}){
        Check(Aim::Pail,Bad,-1,false,false,-1,"");
        Check(Aim::Trough,Bad,0,true,false,-1,"");
        Check(Aim::DrawWater,-1,Bad,false,false,-1,"");
        Check(Aim::PailRest,Bad,-1,false,false,Bad,"");
    }
    for(Aim Item:{Aim::Bench,Aim::Lavender,Aim::Spinner,Aim::Bell,Aim::Garden,Aim::Well,Aim::Greet}){
        const auto Offer=DecidePailOffer(Item,-1,-1,false,false,-1,false);
        assert(!Offer.Managed && !Offer.Available && !*Offer.Verb);
    }
}
