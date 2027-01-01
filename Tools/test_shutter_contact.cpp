#include "../Game/Yonderwood/Source/Yonderwood/ShutterContact.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <string_view>

namespace S = Farm::ShutterContact;

static void Silent(double age)
{
    for(bool closed : {false,true})
        for(bool press : {false,true})
            for(bool click : {false,true}){
                const auto result=S::Decide(age,closed,press,click);
                assert(!result.Activate && !*result.Verb);
            }
}

static void Travel(int hz, bool closing)
{
    double angle=closing?90.:0.;
    const double goal=closing?0.:90.;
    const double dt=1./hz;
    for(int tick=1;tick<=hz;++tick){
        const double age=tick*dt;
        // As in FirstWalk, the frame crossing the catch uses the entire delta.
        if(age>=S::LatchDelay)
            angle+=std::clamp(goal-angle,-S::TravelRate*dt,S::TravelRate*dt);
        if(age<.13)assert(angle==(closing?90.:0.));
        if(age<.74)Silent(age);
        else {
            assert(angle==goal);
            assert(S::Decide(age,closing,false,true).Activate);
            return;
        }
    }
    assert(false);
}

int main()
{
    static_assert(S::LatchDelay==.13 && S::TravelRate==152. && S::RepeatDelay==.74);
    assert(S::Aligned(195.,.94,-.001));
    assert(!S::Aligned(std::nextafter(195.,196.),1.,-140.));
    assert(!S::Aligned(154.,std::nextafter(.94,0.),-140.));
    assert(!S::Aligned(154.,1.,0.));
    assert(!S::Aligned(154.,1.,140.));
    assert(!S::Aligned(0.,1.,-1.));
    assert(!S::Aligned(-1.,1.,-1.));
    const double inf=std::numeric_limits<double>::infinity();
    for(double bad : {inf,-inf,std::numeric_limits<double>::quiet_NaN()}){
        assert(!S::Aligned(bad,1.,-140.));
        assert(!S::Aligned(154.,bad,-140.));
        assert(!S::Aligned(154.,1.,bad));
        Silent(bad);
    }
    Silent(-.01);
    Silent(0.);
    Silent(std::nextafter(.74,0.));
    for(double age : {.74,std::nextafter(.74,1.),10.})
        for(bool closed : {false,true})
            for(bool press : {false,true})
                for(bool click : {false,true}){
                    const auto result=S::Decide(age,closed,press,click);
                    assert(result.Activate==(press||click));
                    const char* expected=closed?"Open shutters":"Close shutters";
                    assert(std::string_view(result.Verb)==((press||click)?"":expected));
                }

    // Two independent targets share the player's existing reach cooldown.
    bool loft=false, bedroom=false;
    if(S::Decide(10.,loft,true,true).Activate)loft=!loft;
    assert(loft && !bedroom);
    for(int frame=0;frame<120;++frame)Silent(.35); // active age frozen through pause
    assert(!S::Decide(.739,bedroom,true,false).Activate);
    const auto resumed=S::Decide(.74,bedroom,false,false);
    assert(!resumed.Activate && std::string_view(resumed.Verb)=="Close shutters");
    if(S::Decide(.75,bedroom,false,true).Activate)bedroom=!bedroom;
    assert(loft && bedroom);
    if(S::Decide(.74,loft,true,false).Activate)loft=!loft;
    assert(!loft && bedroom);
    Silent(.02);
    // Restart resets the caller's start stamp to -10 and opens all leaves.
    assert(std::string_view(S::Decide(10.,false,false,false).Verb)=="Close shutters");
    for(int hz : {15,30,60,120}){
        Travel(hz,true);
        Travel(hz,false);
    }
}
