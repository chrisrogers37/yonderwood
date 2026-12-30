#include "../Game/Yonderwood/Source/Yonderwood/ValleyAir.h"
#include <cassert>
#include <initializer_list>
int main()
{
    using Farm::ValleyAir::Sample;
    assert(Sample(0).Travel==0);
    for(double t : {0., 1., 16., 99., 43000.}){
        const auto a=Sample(t);
        const auto b=Sample(t);
        assert(a.Cover==b.Cover && a.Travel==b.Travel && a.Gust==b.Gust);
        assert(a.Sway==b.Sway && a.Cross==b.Cross);
        const double speed=(Sample(t+.001).Travel-Sample(t-.001).Travel)/.002;
        assert(std::abs(speed-25.*(1.+.9*(a.Gust-.5)))<.0001);
    }
    bool gust=false, calm=false, cloud=false, sun=false;
    for(int i=0;i<18000;++i){
        const double t=i/30.;
        const auto a=Sample(t), b=Sample(t+1./30.);
        assert(a.Gust>=0 && a.Gust<=1 && a.Cover>=0 && a.Cover<=1);
        assert(std::abs(a.Sway)<=1 && std::abs(a.Cross)<=1);
        assert(b.Travel>a.Travel && b.Travel-a.Travel<1.21);
        assert(std::abs(b.Cover-a.Cover)<.003);
        gust|=a.Gust>.9;
        calm|=a.Gust<.1;
        cloud|=a.Cover>.9;
        sun|=a.Cover<.1;
    }
    assert(gust && calm && cloud && sun);
}
