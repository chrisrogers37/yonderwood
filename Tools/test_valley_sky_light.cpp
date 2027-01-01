#include "../Game/Yonderwood/Source/Yonderwood/ValleySkyLight.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyAir.h"
#include <cassert>
#include <iostream>

using namespace Farm::ValleySkyLight;

int main()
{
    const Channels clear{.15,0,0}, overcast{.8,0,.08}, rain{1,.85,.16}, mist{.55,0,.8};
    const auto noon=[](Channels c){return Illuminate(c,1,1,.5);};
    assert(noon(clear).Intensity>noon(overcast).Intensity);
    assert(noon(overcast).Intensity>noon(rain).Intensity);
    assert(noon(clear).Sunlight>noon(mist).Sunlight);
    assert(noon(clear).Depth<noon(overcast).Depth);
    assert(noon(overcast).Veil<noon(rain).Veil);
    assert(noon(clear).Veil<noon(mist).Veil);
    for(auto c : {clear,overcast,rain,mist,Channels{1,1,1}}){
        assert(Illuminate(c,0,0,1).Intensity==.48f);
        const auto sun=[c](double t){
            return Illuminate(c,1,1,Farm::ValleyAir::Sample(t).Cover).Intensity;
        };
        assert(std::abs(sun(0)-sun(3.1))>.05);
        assert(Illuminate(c,1,1,1).Intensity>2.);
        assert(Illuminate(c,1,1,0).Intensity>Illuminate(c,1,1,1).Intensity+.5);
        assert(noon(c).Veil>=0 && noon(c).Veil<=1);
        assert(noon(c).Sunlight>=0 && noon(c).Sunlight<=1);
    }

    Cache cache;
    Key key{"weather.valley","climate.valley","valley-1",4};
    double world=60120, active=40, hour=16.7;
    auto update=[&](){return cache.Update(key,world,active,hour,clear);};
    auto both=[](Refresh r){assert(r.Light && r.Sky);};
    auto neither=[](Refresh r){assert(!r.Light && !r.Sky);};
    both(update());
    neither(update()); // paused
    const double lastLight=hour, skyUpdate=active, skyHour=hour;
    world+=86400;
    key.Period+=6;
    hour=std::fmod(world/3600.,24.);
    assert(!(std::abs(lastLight-hour)>.003));
    assert(!(active<skyUpdate || active-skyUpdate>=.15 || std::abs(hour-skyHour)>=.005));
    both(update());
    neither(update());
    key.Region="weather.other";
    both(update());
    key.Profile="climate.other";
    both(update());
    key.Revision="valley-2";
    both(update());
    ++key.Period;
    both(update()); // matching adjacent weather
    hour=12; // preview, no clock change
    both(update());
    world+=1;
    both(update()); // same period, frozen active time
    world-=1;
    both(update());
    active=0;
    both(update());
    cache.Invalidate();
    both(update()); // return at the same endpoint
    neither(update());
    active+=.01;
    world+=3600;
    both(update()); // jump on an advancing frame
    both(cache.Update(key,world,active,hour,rain)); // new spatial blend

    // A 100-active-second transition at 12x with the sun preview fixed.
    cache.Invalidate();
    int sky=0;
    auto previous=noon(clear);
    for(int i=0;i<=6000;++i){
        const double t=i/6000., blend=t*t*(3-2*t);
        Channels c{.15+.85*blend,.85*blend,.16*blend};
        auto current=noon(c);
        assert(current.Intensity<=previous.Intensity && previous.Intensity-current.Intensity<.001);
        assert(std::abs(current.Depth-previous.Depth)<.001);
        assert(std::abs(current.Veil-previous.Veil)<.001);
        previous=current;
        sky+=cache.Update(key,world+1200*t,100*t,hour,c).Sky;
        neither(cache.Update(key,world+1200*t,100*t,hour,c));
    }
    assert(sky>=600 && sky<=667);
    assert(std::abs(previous.Intensity-noon(rain).Intensity)<1.e-8);
    std::cout<<"Sky updates "<<sky<<"/6001. Noon at half cover ";
    for(auto c : {clear,overcast,rain,mist})std::cout<<noon(c).Intensity<<" ";
    std::cout<<"\n";
}
