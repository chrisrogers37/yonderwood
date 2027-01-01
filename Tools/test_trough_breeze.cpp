#include "../Game/Yonderwood/Source/Yonderwood/BreezeResponse.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using namespace Farm;

// Barn.cpp builds two world-aligned 144 x 50 x 2 cm water slabs.
// A standing observer on either side must see the far row over the rim,
// even when CanMotion has lowered the slab to 24 cm above the ground.
static void CheckSurface(const ValleyAir::Frame& Frame)
{
    const auto Wave=BreezeResponse::Trough(BreezeResponse::Read(Frame));
    assert(Wave.WidthScale>=.32 && Wave.WidthScale<=1.);
    // Conservative bounds on the tapered strokes in MarketBreeze.
    assert(std::abs(Wave.Xcm)+52.*Wave.WidthScale<71.5);
    assert(std::abs(Wave.Ycm)+15.<24.5);
    for(double Fill:{0.,.25,.5,1.}){
        const double Level=24.+20.*Fill;
        const double Z=Level+Wave.LocalZcm;
        assert(Z>Level+1. && Z<Level+1.3);
        for(double Side:{-1.,1.}){
            // The long glint peaks at local y=+/-11. Positive faces the eye.
            const double FarY=-11.+Side*Wave.Ycm;
            const double AtRim=Z+(171.-Z)*(24.5-FarY)/(180.-FarY);
            assert(AtRim>48.95);
        }
    }
}

int main()
{
    for(double Gust:{0.,1.})
        for(double Sway:{-1.,1.})
            for(double Cross:{-1.,1.})
                CheckSurface({Gust,0.,0.,Sway,Cross});
    for(int I=0;I<=36000;++I)CheckSurface(ValleyAir::Sample(I/60.));

    auto At=[](double T){return BreezeResponse::Trough(BreezeResponse::Read(ValleyAir::Sample(T)));};
    const auto Lull=At(28.02), Front=At(39.8), Return=At(46.7);
    assert(Return.WidthScale>3.*Lull.WidthScale);
    assert(Front.Xcm>5.7 && Front.Ycm>1.4);
    assert(Return.Xcm<-1.1 && Return.Ycm<-.8);
}
