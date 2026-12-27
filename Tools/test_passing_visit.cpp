#include "../Game/Yonderwood/Source/Yonderwood/PassingVisit.h"
#include <cassert>
#include <initializer_list>

int main()
{
    for(double Step : {1./120,1./60,1./30,.08}){
        Farm::PassingVisit V;
        auto Walk=[&](double Distance){return V.Advance(Step,Distance,230,320,12);};
        assert(Walk(300)<0);
        assert(V.Advance(0,160,230,320,12)<0 && V.Ready);
        assert(Walk(220)==0);
        for(double T=0;T<2.;T+=Step)Walk(221);
        const double Held=V.Age;
        assert(Held>=2.-1e-10 && Held<2.+Step+.001);
        assert(V.Advance(0,333,230,320,12)==Held && !V.Ready);
        for(double T=0;T<13.;T+=Step)Walk(231);
        assert(Walk(190)<0 && !V.Ready);
        assert(Walk(319)<0 && Walk(205)<0);
        assert(Walk(400)<0 && Walk(220)==0);
        assert(Walk(400)>0 && Walk(220)>0);
        V={};
        assert(V.Ready && V.Age==-1);
    }
}
