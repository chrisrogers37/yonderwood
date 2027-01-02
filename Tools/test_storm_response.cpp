#include "../Game/Yonderwood/Source/Yonderwood/ClimateImport.h"
#include "../Game/Yonderwood/Source/Yonderwood/WeatherEndpoint.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyWeather.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyRain.h"
#include "../Game/Yonderwood/Source/Yonderwood/RainShelter.h"
#include "../Game/Yonderwood/Source/Yonderwood/StormResponse.h"
#include "../Game/Yonderwood/Source/Yonderwood/StormSound.h"
#include "../Game/Yonderwood/Source/Yonderwood/StormCloth.h"
#include "../Game/Yonderwood/Source/Yonderwood/StormWater.h"
#include "../Game/Yonderwood/Source/Yonderwood/PlaceSound.h"
#include "../Game/Yonderwood/Source/Yonderwood/ShutterContact.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

using namespace Farm;

static Climate::Catalog Read()
{
    const auto root=std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream file(root/"Game/Yonderwood/Content/Tuning/climates.json");
    assert(file);
    const std::string json{std::istreambuf_iterator<char>(file),{}};
    Climate::Catalog catalog;
    std::string error;
    if(!Climate::Import(json,catalog,error)){
        std::fprintf(stderr,"%s\n",error.c_str());
        std::abort();
    }
    return catalog;
}

struct Record
{
    double Travel, Trail, Hem, Tilt, Direct;
};

static Record Walk(const Climate::Catalog& catalog,int hz)
{
    Weather::Endpoint weather;
    Storm::Response storm;
    const double yard=RainShelter::Exposure(152,-1210,165);
    constexpr Places::Vec eye{-82,-2650,515}, window{-82,-2544,485};
    const double loft=RainShelter::Exposure(eye.X,eye.Y,eye.Z);
    const double dy=window.Y-eye.Y,dz=window.Z-eye.Z;
    const double distance=std::hypot(window.X-eye.X,dy,dz);
    // Face +Y at pitch -16. The yaw-180 window's inward axis is -Y.
    const double pitch=-16.*std::acos(-1.)/180.;
    const double facing=(dy*std::cos(pitch)+dz*std::sin(pitch))/distance;
    assert(ShutterContact::Aligned(distance,facing,-dy));
    assert(!ShutterContact::Aligned(distance,-facing,-dy));
    assert(!ShutterContact::Aligned(distance,facing,dy));
    assert(yard==1. && loft==0.);
    assert(RainShelter::Exposure(835,-1430,28)==0.);
    assert(RainShelter::Exposure(223,-637,28)==1.);
    double trail=-1.e6,mid=-1;
    for(int i=0;i<=hz*120;++i){
        // The authored valley goes from clear to rain at the start of period 22.
        const double t=double(i)/hz;
        const auto place=t<60 ? "valley.farm" : "valley.glenoran";
        assert(weather.Update(catalog,61226,place,(316680.+12.*t)/3600.));
        const auto& f=weather.Read();
        const double previous=storm.Air.Travel;
        storm.Advance(t,ValleyWeather::Channels(f));
        assert(storm.Air.Travel>=previous);
        const double prior=storm.History.At(t-6.4).Travel;
        assert(prior>=trail && prior<storm.Air.Travel);
        trail=prior;
        assert(storm.Rain==f.Precipitation && storm.WindGain==f.Wind);
        if(i==10*hz)assert(f.Period==22 && f.Blend==0. && storm.Rain==0.);
        if(i==60*hz){ assert(f.Blend==.5); mid=storm.Rain; }
    }
    assert(storm.Rain>0. && mid==storm.Rain*.5);
    const auto air=storm.Air;
    const auto curtain=BreezeResponse::Curtain(storm.Breeze,.5,180.);
    const auto tip=Storm::TipOffset(storm.Breeze,1.);
    assert(curtain.Drift(1.,0.)==0. && curtain.RightCm>0.);
    assert((curtain.RightCm-curtain.LeftCm)*tip.X<0.);
    const auto mix=[&](double open){
        return Storm::RainMix(storm.Rain,loft,open,distance,true,1.,false,false);
    };
    const auto half=mix(.5);
    assert(mix(0.).Outside<half.Outside && half.Outside<mix(1.).Outside);
    assert(mix(0.).Roof==storm.Rain && half.Outside<storm.Rain);
    assert(mix(0.).Outside==0. && mix(1.).Outside==.68*storm.Rain);
    assert(half.Outside==.5*mix(1.).Outside && half.Roof==storm.Rain);
    int visible=0;
    double tilt=0.;
    ValleyRain::Visit(152,-1210,165,120.,air,storm.History.At(120.-ValleyRain::TrailSeconds).Travel,
        storm.Rain, RainShelter::Covered,[&](int,const ValleyRain::Streak& drop){
            if(drop.Alpha>0.){
                assert(drop.DX>0. && drop.DX<50. && std::abs(.32*drop.DX-drop.DY)<1.e-8);
                tilt+=drop.DX;
                ++visible;
            }
        });
    assert(visible>0);
    // A same-time wait changes strength without rescaling the previous distance.
    assert(weather.Update(catalog,61226,"valley.farm",17.));
    storm.Advance(120.,ValleyWeather::Channels(weather.Read()));
    assert(storm.Rain==0. && storm.Air.Travel==air.Travel && storm.History.At(113.6).Travel==trail);
    assert(!mix(0.).Live() && !mix(1.).Live());
    storm.History.Reset();
    storm.Advance(0.,ValleyWeather::Channels(weather.Read()));
    assert(storm.Air.Travel==0. && storm.History.At(-6.4).Travel<0.);
    return {air.Travel, trail, curtain.RightCm, tilt/visible, half.Outside};
}

static void Retire()
{
    PlaceAudio::Playback audio;
    assert(audio.Site.Bind({-14000,4100,-560}));
    const Places::Vec mill{-3970,900,-250};
    const Places::Vec farm{152,-1210,165};
    const auto roof=Storm::RainMix(1.,0.,0.,300.,false,1.,false,false);
    for(int trip=1;trip<=20;++trip){
        audio.Update(mill,0.,.1,1.,false,roof.PlaceGain);
        assert(audio.Mix.Starts==std::size_t(trip));
        auto& voice=audio.Mix.Slots[0];
        assert(voice.Gain>0. && voice.Type==PlaceAudio::Kind::Wheel);
        const auto raw=audio.Site.Listen(mill,0.);
        assert(std::abs(voice.Gain-raw.Signals[0].Gain*(1.-std::exp(-1.))*roof.PlaceGain)<1.e-9);
        audio.Update(mill,0.,0.,1.,false,roof.PlaceGain);
        assert(voice.Paused && !voice.Start);
        audio.Update(farm,0.,.01,1.,false,1.);
        assert(audio.Mix.Stops==audio.Mix.Starts && voice.Id.empty());
    }
}

int main()
{
    const auto catalog=Read();
    const auto a=Walk(catalog,30), b=Walk(catalog,120);
    assert(std::abs(a.Travel-b.Travel)<.005 && std::abs(a.Trail-b.Trail)<.005);
    assert(a.Direct==b.Direct && a.Hem==b.Hem && std::abs(a.Tilt-b.Tilt)<.005);
    Retire();
    std::printf("storm 30/120 Hz: travel %.8f/%.8f trail %.8f/%.8f hem %.3f cm "
                "streak %.3f cm half %.4f, 20 returns\n",a.Travel,b.Travel,a.Trail,b.Trail,a.Hem,a.Tilt,a.Direct);
}
