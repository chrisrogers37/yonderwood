#include "../Game/Yonderwood/Source/Yonderwood/NearbyBells.h"
#include <cassert>
#include <limits>

using namespace Farm;

int main()
{
    const std::string home="fixture.home.yard.bell",neighbor="fixture.neighbor.yard.bell";
    Nearby::Bells bells;
    FarmObjects yard;
    auto tick=[&](double dt){
        yard.Advance(dt);
        return bells.Advance(dt);
    };
    assert(!bells.Register("") && !bells.Ring(home,yard));
    assert(bells.Register(home) && bells.Register(neighbor));
    assert(yard.Use(Aim::Bell)); // Native yard and fixture bells share the player's hands only.
    assert(!bells.Ring(home,yard));
    assert(tick(.9).empty() && bells.Ring(home,yard));
    assert(yard.BellAge==.9 && yard.Last==Aim::Bell && yard.Gesture==0);
    assert(!yard.Use(Aim::Badge) && !bells.Ring(neighbor,yard));
    assert(tick(.285).empty());
    assert(std::abs(bells.Motion(home).Swing+14)<1e-9);
    assert(!bells.Register(home) && bells.Motion(neighbor).Swing==0);
    assert(tick(0).empty() && tick(-1).empty());
    assert(bells.Advance(std::numeric_limits<double>::infinity()).empty());
    assert(bells.Advance(std::numeric_limits<double>::quiet_NaN()).empty());
    assert(bells.Age(home)==.285);
    assert(tick(.1051)==home);
    assert(tick(.51).empty() && !bells.Ring(home,yard));
    assert(bells.Ring(neighbor,yard));
    assert(bells.Age(neighbor)==0 && bells.Age(home)>.9);
    assert(tick(.39)==neighbor);
    const auto strike=bells.Motion(neighbor);
    assert(strike.Swing==-28 && strike.Cord==28 && strike.Clapper==23);
    assert(std::abs(bells.Motion(home).Swing)>0 && bells.Motion(home).Swing!=strike.Swing);
    assert(tick(1.50).empty() && !bells.CanRing(home,yard));
    assert(tick(.01).empty() && bells.CanRing(home,yard));
    assert(!bells.CanRing(neighbor,yard) && bells.Motion(home).Swing==0);
    assert(bells.Ring(home,yard));
    assert(tick(12)==home && tick(1).empty() && bells.Age(home)==10);

    assert(bells.Ring(neighbor,yard) && tick(.389).empty());
    assert(bells.Unregister(neighbor) && !bells.Unregister(neighbor));
    assert(bells.Register(neighbor) && bells.Motion(neighbor).Cord==0);
    assert(!bells.Ring(neighbor,yard) && tick(.52).empty());
    assert(bells.Ring(neighbor,yard) && bells.Unregister(home));
    for(int i=1;i<=180;++i){
        const auto sound=tick(1./60.);
        if(i==24)assert(sound==neighbor);
        else assert(sound.empty());
    }
    assert(!bells.Ring(home,yard) && bells.CanRing(neighbor,yard));
    assert(bells.Ring(neighbor,yard));
    for(int i=0;i<10000;++i)
        assert(bells.Register("fixture.town"+std::to_string(i)+".yard.bell"));
    assert(tick(.4)==neighbor && tick(3).empty());
    assert(bells.Ring(neighbor,yard));
    bells={};
    assert(tick(1).empty() && !bells.CanRing(neighbor,yard));
}
