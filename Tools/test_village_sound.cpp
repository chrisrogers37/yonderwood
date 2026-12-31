#include "../Game/Yonderwood/Source/Yonderwood/VillageSound.h"
#include <cassert>
using namespace Farm::Windlass;

int main()
{
    static_assert(Lift(0.)==0.&&Lift(Top)==1.&&Lift(Release)==1.&&Lift(Splash)==0.);
    double Last=0.;
    for(int I=0;I<Beads;++I){
        const double Hit=Impact(I);
        assert(DropStart(I)<Hit&&Hit>Last&&Hit<Splash);
        assert(DropHeight(I,Hit-1./30.)>0.&&DropHeight(I,Hit+1./30.)<0.);
        assert(std::abs(DropHeight(I,Hit))<1.e-9);
        Last=Hit;
    }
    for(int Frame=0;Frame<=129;++Frame){
        const double T=Frame/30.;
        const double Height=Travel*Lift(T);
        assert(Height>=0.&&Height<=Travel);
        if(T>=Top&&T<=Release)assert(Height==Travel);
        if(T>=Splash)assert(Height==0.);
    }
}
