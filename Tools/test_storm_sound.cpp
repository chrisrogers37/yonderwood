#include "../Game/Yonderwood/Source/Yonderwood/StormSound.h"
#include <array>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace Farm::Storm;

namespace
{
using Clip=std::array<std::int16_t,RainPCM::Rate>;
struct Stats { double Rms, Brightness; int Peak; };

Stats Measure(const Clip& clip)
{
    double power=0.,delta=0.,last=0.;
    int peak=0;
    for(double x:clip){
        power+=x*x;
        delta+=(x-last)*(x-last);
        peak=std::max(peak,int(std::abs(x)));
        last=x;
    }
    return {std::sqrt(power/clip.size())/32768.,power>0.?std::sqrt(delta/power):0.,peak};
}

Stats Listen(const RainLevels& mix)
{
    RainPCM pcm;
    Clip samples{};
    pcm.Render(samples.data(),samples.size(),mix);
    return Measure(samples);
}

Clip Play(int fps)
{
    RainPCM pcm;
    Clip result{};
    const int count=RainPCM::Rate/fps;
    for(int frame=0;frame<fps;++frame){
        const bool sheltered=frame>=fps/4&&frame<3*fps/4;
        const auto levels=RainMix(1.,!sheltered,.5,120.,true,1.,false,false);
        pcm.Render(result.data()+count*frame,count,levels);
    }
    return result;
}
}

int main()
{
    const auto outside=RainMix(1.,1.,0.,0.,false,1.,false,false);
    const auto roof=RainMix(1.,0.,0.,140.,true,1.,false,false);
    const auto half=RainMix(1.,0.,.5,140.,true,1.,false,false);
    const auto open=RainMix(1.,0.,1.,140.,true,1.,false,false);
    assert(outside.Outside==1.&&outside.Roof==0.);
    assert(roof.Outside==0.&&roof.Roof>0.);
    assert(half.Outside>0.&&half.Outside==open.Outside*.5&&open.Outside<1.);
    assert(roof.PlaceGain<half.PlaceGain&&half.PlaceGain<outside.PlaceGain);
    assert(RainMix(1.,0.,1.,280.,true,1.,false,false).Outside==0.);
    assert(RainMix(1.,0.,1.,100.,false,1.,false,false).Outside==0.);
    assert(RainMix(1.,0.,1.,237.5,true,1.,false,false).Outside==half.Outside);
    assert(RainMix(.5,1.,0.,0.,false,1.,false,false).Outside==.5);
    const auto duck=RainMix(1.,1.,0.,0.,false,.5,true,false);
    assert(duck.Gain==.175&&Listen(duck).Rms==Listen(outside).Rms);
    assert(RainMix(2.,2.,0.,0.,false,2.,false,false).Gain==1.);
    assert(RainMix(1.,0.,1.,-1.,true,1.,false,false).Outside==0.);
    const auto dry=RainMix(0.,0.,1.,140.,true,1.,false,false);
    const auto muted=RainMix(1.,1.,0.,0.,false,0.,false,false);
    const auto paused=RainMix(1.,1.,0.,0.,false,1.,false,true);
    assert(Measure(Play(24)).Peak<32767&&Play(24)==Play(120));
    assert(!dry.Live()&&dry.PlaceGain==1.&&!muted.Live()&&paused.Live());
    assert(Listen(dry).Peak==0&&Listen(muted).Peak==0&&Listen(paused).Peak==0);
    const auto bad=std::numeric_limits<double>::quiet_NaN();
    assert(!RainMix(bad,1.,0.,0.,false,1.,false,false).Live());
    assert(!RainMix(1.,bad,0.,0.,false,1.,false,false).Live());
    assert(RainMix(1.,0.,1.,bad,true,1.,false,false).Outside==0.);

    const auto a=Listen(outside), b=Listen(roof), c=Listen(half), d=Listen(open);
    assert(a.Rms>.025&&a.Rms<.075&&a.Peak<26000);
    assert(b.Rms>.005&&b.Rms<a.Rms*.5&&b.Brightness<a.Brightness*.55);
    assert(b.Rms<c.Rms&&c.Rms<d.Rms&&d.Rms<a.Rms);
    assert(b.Brightness<c.Brightness&&c.Brightness<d.Brightness);
    std::printf("RMS outside/roof/half/open %.6f %.6f %.6f %.6f, brightness %.4f %.4f %.4f %.4f\n",
        a.Rms,b.Rms,c.Rms,d.Rms,a.Brightness,b.Brightness,c.Brightness,d.Brightness);

    RainPCM pcm;
    Clip expected{},actual{},silence{};
    pcm.Render(expected.data(),expected.size(),outside);
    assert(std::abs(expected[0])<30); // fade up on fresh entry
    // A sudden change at the listener is smoothed even if the frame was late.
    pcm.Reset();
    pcm.Render(actual.data(),12000,outside);
    pcm.Render(actual.data()+12000,12000,roof);
    assert(std::abs(actual[12000]-expected[12000])<30);
    for(int i=0;i<20;++i){
        pcm.Reset();
        pcm.Render(actual.data(),123,outside);
        actual[123]=1;
        pcm.Render(actual.data()+123,1,paused);
        assert(actual[123]==0);
        pcm.Render(actual.data()+123,actual.size()-123,outside);
        assert(actual==expected);
        pcm.Render(actual.data(),actual.size(),i%2?dry:muted);
        assert(actual==silence);
    }

    const auto start=std::chrono::steady_clock::now();
    int peak=0;
    for(int i=0;i<60;++i){
        pcm.Render(actual.data(),actual.size(),i%2?outside:roof);
        peak=std::max(peak,Measure(actual).Peak);
    }
    const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start);
    assert(peak<26000);
    std::printf("60 s render + measurement %.3f ms, peak %d, state %zu bytes\n",
        elapsed.count()*1000.,peak,sizeof(pcm));
}
