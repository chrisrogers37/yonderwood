#include "../Game/Yonderwood/Source/Yonderwood/SheepStroke.h"
#include <cassert>
#include <cmath>

int main()
{
    using Farm::SheepStroke;
    const auto Start=SheepStroke::At(0.);
    const auto End=SheepStroke::At(SheepStroke::Duration);
    assert(Start.Reach==0&&Start.Lean==0&&End.Reach==0&&End.Lean==0);
    auto Previous=Start;
    for(int I=1;I<=2050;++I){
        const double Age=I*.001;
        const auto Now=SheepStroke::At(Age);
        assert(Now.Reach>=0&&Now.Reach<=1&&Now.Press>=0&&Now.Press<=1);
        assert(Now.Curl>0&&Now.Curl<1&&std::abs(Now.Load)<=1);
        assert(std::abs(Now.Travel-Previous.Travel)<.06);
        if(Age>=.42&&Age<=1.68)assert(Now.Reach==1);
        if(Age<1.15)assert(Now.Travel<=Previous.Travel);
        if(Age>1.151)assert(Now.Travel>=Previous.Travel);
        Previous=Now;
    }
    const auto Turn=SheepStroke::At(1.15);
    assert(Turn.Press==1&&Turn.Travel==-14.);
    assert(SheepStroke::At(.51).Travel-Turn.Travel>25.);
    assert(SheepStroke::At(1.66).Travel>4.5);
    assert(Turn.Curl>SheepStroke::At(.46).Curl+.35);
    assert(SheepStroke::At(1.68).Press<Turn.Press);
    // No clipping through protruding locks at the change of direction.
    for(double X:{0.,6.,12.}){
        assert(SheepStroke::Compression(X,0.,-3.)==0.);
        assert(SheepStroke::Compression(X,12.,3.)==0.);
        double Last=-4.;
        for(double Z=-3.;Z<=6.;Z+=.05){
            const double Top=Z-SheepStroke::Compression(X,0.,Z);
            assert(Top>=Last&&Top<=Z&&Top<-1.);
            Last=Top;
        }
    }
    assert(SheepStroke::Compression(21.,0.,3.)==0.);
    assert(SheepStroke::Compression(-13.,0.,3.)==0.);
}
