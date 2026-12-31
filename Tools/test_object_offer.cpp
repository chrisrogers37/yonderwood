#include "../Game/Yonderwood/Source/Yonderwood/ObjectOffer.h"
#include <cassert>
#include <cmath>
#include <string_view>

int main()
{
    using namespace Farm;
    CottageObjects Home;
    FarmObjects Yard;
    auto Check=[&](Aim Item, std::string_view Verb){
        for(bool Busy:{false,true})
        for(bool Moving:{false,true})
        for(bool Crouched:{false,true}){
            const auto Offer=DecideOffer(Item,Home,Yard,Moving,Crouched,Busy);
            const bool Ready=!Verb.empty()&&!Busy&&!(Item==Aim::Bench&&(Moving||Crouched));
            assert(Offer.Managed && Offer.Available==Ready);
            assert(Offer.Verb && Offer.Verb==(Ready?Verb:std::string_view{}));
        }
    };
    for(Aim Item:{Aim::None,Aim::Lantern,Aim::Workbox,Aim::HerbBench,Aim::Stone,
                  Aim::Badge,Aim::Hollow,Aim::Greet,Aim::Pail}){
        for(bool Busy:{false,true}){
            const auto Offer=DecideOffer(Item,Home,Yard,false,false,Busy);
            assert(!Offer.Managed && !Offer.Available && Offer.Verb && !*Offer.Verb);
        }
    }
    Check(Aim::Bench,"Sit a while");
    Check(Aim::Lavender,"Brush the lavender");
    Check(Aim::Spinner,"Spin the little bird");
    Check(Aim::Bell,"Ring the yard bell");
    assert(!Home.Sitting && Home.Cooldown==0 && Home.BrushAge==10);
    assert(Yard.Last==Aim::None && Yard.Gesture==10 && Yard.SpinAge==10 && Yard.BellAge==10);

    assert(Home.Sit());
    Check(Aim::Bench,"");
    Check(Aim::Lavender,"");
    Home.Advance(1);
    Home.Leave();
    Check(Aim::Bench,"");
    Home.Advance(.42);
    Check(Aim::Bench,"Sit a while");
    assert(Home.Slide());
    Check(Aim::Lavender,"");
    Home.Advance(Home.Cooldown);
    Check(Aim::Lavender,"Brush the lavender");

    // Pause one representable instant before expiry, then advance to the boundary.
    assert(Home.Brush());
    const double Cooldown=Home.Cooldown;
    Home.Advance(std::nextafter(Cooldown,0.));
    Home.Advance(0);
    Check(Aim::Bench,"");
    Home.Advance(Home.Cooldown);
    Check(Aim::Bench,"Sit a while");
    Check(Aim::Lavender,"");
    Home.Advance(std::nextafter(3.,0.)-Home.BrushAge);
    Home.Advance(0);
    Check(Aim::Lavender,"");
    Home.Advance(3.-Home.BrushAge);
    Check(Aim::Lavender,"Brush the lavender");
    assert(Home.Brush());

    for(Aim Item:{Aim::Spinner,Aim::Bell}){
        Yard=FarmObjects{};
        const bool Spinner=Item==Aim::Spinner;
        const Aim Other=Spinner?Aim::Bell:Aim::Spinner;
        const double Recovery=Spinner?4.:2.8;
        assert(Yard.Use(Item));
        Yard.Advance(std::nextafter(.9,0.));
        Yard.Advance(0);
        Check(Other,"");
        Yard.Advance(.9-Yard.Gesture);
        Check(Other,Spinner?"Ring the yard bell":"Spin the little bird");
        Check(Item,"");
        Yard.Advance(std::nextafter(Recovery,0.)-Yard.Gesture);
        Yard.Advance(0);
        Check(Item,"");
        Yard.Advance(Recovery-Yard.Gesture);
        Check(Item,Spinner?"Spin the little bird":"Ring the yard bell");
        assert(Yard.Use(Item));
    }
}
