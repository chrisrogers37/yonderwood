#include "../Game/Yonderwood/Source/Yonderwood/FarmObjects.h"
#include <cassert>
#include <cmath>

int main()
{
    using namespace Farm;
    FarmObjects f;
    assert(!f.Use(Aim::Barn) && !f.Use(Aim::Garden));
    assert(f.Use(Aim::Badge) && f.Night && !f.Use(Aim::Badge));
    f.Advance(.18);
    assert(f.Badge==0 && !f.Use(Aim::Bell));
    f.Advance(.3);
    assert(f.Badge>0 && f.Badge<1);
    const auto before=f.Badge;
    f.Advance(0);
    assert(f.Badge==before);
    f.Advance(.7);
    assert(f.Badge==1 && f.Use(Aim::Hollow));
    f.Advance(1);
    assert(f.Open && f.Door==1 && f.Badge==1);
    assert(f.Use(Aim::Spinner));
    f.Advance(.91);
    assert(!f.Use(Aim::Spinner) && f.Use(Aim::Bell));
    f.Advance(1.1);
    assert(!f.Use(Aim::Bell) && f.Use(Aim::Stone));
    f.Advance(2.25);
    assert(f.Use(Aim::Spinner));
    f.Advance(.95);
    assert(!f.Use(Aim::Stone) && f.Use(Aim::Bell));
    f.Advance(1.2);
    assert(f.Use(Aim::Stone));
    f.Advance(12.);
    assert(f.SpinAge==10 && f.BellAge==10 && f.StoneAge==10);
    assert(f.Use(Aim::Hollow));
    for(int i=0;i<30;++i)f.Advance(1./30.);
    assert(!f.Open && f.Door==0 && f.Badge==1 && f.Use(Aim::Badge));
    f.Advance(1.);
    assert(!f.Night && f.Badge==0);
    f.Use(Aim::Stone);
    f=FarmObjects{};
    assert(f.StoneAge==10 && f.BellAge==10 && f.SpinAge==10 && f.CanUse(Aim::Stone));
    assert(!f.Open && !f.Night && f.Door==0 && f.Badge==0);
}
