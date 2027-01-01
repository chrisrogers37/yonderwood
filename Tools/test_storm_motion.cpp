#include "../Game/Yonderwood/Source/Yonderwood/StormMotion.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using Farm::Storm::Motion;
using Farm::ValleyAir::Sample;

static void CheckNeutral(const Motion& Air,double T)
{
    // Allow last-bit differences from inlining fused multiply-adds.
    const auto A=Air.At(T), B=Sample(T);
    assert(std::abs(A.Gust-B.Gust)<1e-12 && std::abs(A.Sway-B.Sway)<1e-12);
    assert(std::abs(A.Cross-B.Cross)<1e-12 && std::abs(A.Cover-B.Cover)<1e-12);
    assert(std::abs(A.Travel-B.Travel)<1e-10);
}

static void CheckJump(int Rate)
{
    Motion Air;
    Air.Advance(0.,2.);
    for(int I=1;I<=10*Rate;++I) Air.Advance(double(I)/Rate,2.);
    const double Peak=Air.At(10.).Travel;
    const double Before=Air.At(9.99).Travel;
    Air.Advance(10.,0.);
    assert(Air.At(10.).Travel==Peak && Air.At(10.).Gust==0.);
    assert(Air.At(9.99).Travel==Before);
    for(int I=1;I<=6*Rate;++I){
        const double T=10.+double(I)/Rate;
        Air.Advance(T,0.);
        assert(Air.At(T).Travel==Peak);
        for(double Age : {.48, 6.4}){
            const double Past=T-Age;
            const auto A=Air.At(Past);
            assert(std::abs(A.Travel-2.*Sample(std::min(Past,10.)).Travel)<1e-8);
            assert(std::abs(A.Gust-(Past<10.?std::min(1.,2.*Sample(Past).Gust):0.))<1e-12);
        }
    }
}

// Smooth rise and fall, with 6.4 s history crossing both ends of the change.
static double CheckRamp(int Rate)
{
    Motion Air;
    double Last=-1., Delayed=-1000.;
    for(int I=0;I<=20*Rate;++I){
        const double T=double(I)/Rate;
        const double Gain=1.-std::cos(.1*3.141592653589793*T);
        Air.Advance(T,Gain);
        const auto A=Air.At(T);
        const auto B=Air.At(T-6.4);
        assert(A.Travel>=Last && B.Travel>=Delayed && A.Travel>=B.Travel);
        assert(A.Gust>=0. && A.Gust<=1. && std::abs(A.Sway)<=1. && std::abs(A.Cross)<=1.);
        assert(std::abs(A.Cover-Sample(T).Cover)<1e-12);
        Air.Advance(T,Gain);
        assert(Air.At(T).Travel==A.Travel && Air.At(T-6.4).Travel==B.Travel);
        Last=A.Travel;
        Delayed=B.Travel;
    }
    std::printf("%d Hz travel %.9f delayed %.9f cm\n",Rate,Last,Delayed);
    return Last-Delayed;
}

static void CheckUneven()
{
    Motion Air;
    Air.Advance(0.,1.);
    double T=0.;
    for(int I=1;I<=5000;++I){
        T+=I%5==0?.029:.001;
        Air.Advance(T,1.);
    }
    const double Stop=T;
    Air.Advance(Stop,0.);
    for(int I=1;I<=6000;++I){
        T=Stop+I*.001;
        Air.Advance(T,0.);
        const double Expected=Sample(Stop).Travel-Sample(T-6.4).Travel;
        assert(std::abs(Air.At(T).Travel-Air.At(T-6.4).Travel-Expected)<1.e-9);
        assert(Air.At(Stop).Gust==0.);
    }
}

int main()
{
    static_assert(sizeof(Motion)<=20*1024);
    Motion Air;
    CheckNeutral(Air,-6.4);
    for(int I=0;I<2000;++I){
        const double T=I/120.;
        Air.Advance(T,1.);
        CheckNeutral(Air,T);
        CheckNeutral(Air,T-6.4);
    }
    Air.Reset();
    Air.Advance(1.,.5);
    assert(Air.At(-5.4).Travel==.5*Sample(-5.4).Travel);
    assert(Air.At(-5.4).Sway==.5*Sample(-5.4).Sway);
    Air.Advance(43000.,.5);
    assert(std::abs(Air.At(42993.6).Travel-.5*Sample(42993.6).Travel)<1e-8);
    Air.Advance(43000.,-1.);
    Air.Advance(43001.,-1.);
    assert(Air.At(43000.).Travel==Air.At(43001.).Travel);
    Air.Advance(0.,4.);
    assert(Air.At(-1.).Travel==2.*Sample(-1.).Travel);
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    Air.Advance(Bad,Bad);
    assert(std::isfinite(Air.At(Bad).Travel));
    Air.Reset();
    Air.Advance(10.,Bad);
    CheckNeutral(Air,10.);
    CheckUneven();
    const double Reference=CheckRamp(1000);
    for(int Rate : {24,30,60,120,240,1000}){
        CheckJump(Rate);
        // Less than a tenth of a millimetre over a plume's full length.
        assert(std::abs(CheckRamp(Rate)-Reference)<.01);
    }
    std::printf("Motion %zu bytes, passed\n",sizeof(Motion));
}
