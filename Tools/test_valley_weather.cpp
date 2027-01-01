#include "../Game/Yonderwood/Source/Yonderwood/ClimateImport.h"
#include "../Game/Yonderwood/Source/Yonderwood/RainShelter.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyMist.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyRain.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyWeather.h"
#include "../Game/Yonderwood/Source/Yonderwood/WeatherEndpoint.h"
#include <cassert>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace Farm;

static Climate::Catalog ReadClimate()
{
    const auto root=std::filesystem::path(__FILE__).parent_path().parent_path();
    std::ifstream file(root/"Game/Yonderwood/Content/Tuning/climates.json");
    assert(file);
    const std::string json{std::istreambuf_iterator<char>(file),{}};
    Climate::Catalog catalog;
    std::string error;
    if(!Climate::Import(json,catalog,error)){
        std::cerr<<error<<'\n';
        std::abort();
    }
    return catalog;
}

static void SkyAndClock(const Climate::Catalog& catalog)
{
    const auto* region=catalog.ForPlace("valley.farm");
    assert(region && region==catalog.ForPlace("valley.glenoran"));
    auto sample=[&](double hour){
        const auto point=Weather::At(catalog,61226,region->Id,Weather::WorldSeconds(hour));
        assert(point);
        return *point;
    };
    using namespace ValleyWeather;
    using Climate::Event;
    // These are observation points in the authored valley schedule, never
    // instructions to the renderer to select a particular condition.
    const Event targets[]={Event::Overcast,Event::Clear,Event::Mist,Event::Rain};
    int i=0;
    for(double hour:{17.,21.,41.,49.}){
        const auto point=sample(hour);
        assert(point.Current==targets[i++] && point.Blend==1);
        const auto env=Channels(point);
        assert(env.Cloud==point.Cloud && env.Precipitation==point.Precipitation &&
               env.Mist==point.Mist && env.Wind==point.Wind);
        const auto sun=ValleySkyLight::Illuminate(Sky(env),1.,1.,.5);
        const auto fog=ValleyMist::Blend(env.Cloud,env.Precipitation,env.Mist,1.f,sun.Shade);
        std::cout<<hour<<" h, period "<<point.Period<<", light "<<sun.Intensity
                 <<", veil "<<sun.Veil<<", fog "<<fog.Density<<", rain "<<env.Precipitation<<'\n';
    }

    // Last clear second, first overcast second and the whole gradual front.
    auto prior=Sky(Channels(sample(24.-1./3600)));
    const double start=prior.Cloud;
    assert(!Sky(Channels(sample(24.))).Changed(prior,0.));
    for(int second=0;second<=1200;++second){
        const auto air=Sky(Channels(sample(24.+second/3600.)));
        assert(air.Cloud>=prior.Cloud && !air.Changed(prior,.001));
        prior=air;
    }
    assert(prior.Cloud>start+.5);
    ValleySkyLight::Cache cache;
    auto observe=[&](double hour,double visible){
        const auto point=sample(hour);
        return cache.Update({region->Id,region->ProfileId,catalog.Revision,point.Period},
                            Weather::WorldSeconds(hour),12.,visible,Sky(Channels(point)));
    };
    auto first=observe(18,18), paused=observe(18,18), tomorrow=observe(42,18);
    assert(first.Sky && first.Light && !paused.Sky && !paused.Light);
    assert(tomorrow.Sky && tomorrow.Light);
    assert(sample(18).Current!=sample(42).Current);
    assert(observe(42,12).Sky && !observe(42,12).Sky);
    cache.Invalidate();
    assert(observe(42,12).Sky && observe(18,18).Light);
}

static void Returning(const Climate::Catalog& catalog)
{
    Weather::Endpoint endpoint;
    ValleySkyLight::Cache cache;
    auto visit=[&](const char* place,int second){
        const double hour=second/3600.;
        assert(endpoint.Update(catalog,61226,place,hour));
        const auto& region=endpoint.Area();
        const auto& point=endpoint.Read();
        auto redraw=cache.Update({region.Id,region.ProfileId,catalog.Revision,point.Period},
            Weather::WorldSeconds(hour),20.,12.,ValleyWeather::Sky(ValleyWeather::Channels(point)));
        assert(cache.RenderedRegion()==region.Id && cache.RenderedPeriod()==point.Period);
        return redraw.Sky && redraw.Light;
    };
    // The trial changes its own committed second while Day.Hour, the
    // preview, active time and all four continuous channels are fixed.
    assert(visit("fixture.home",111600));
    const auto before=endpoint.Read();
    assert(!visit("fixture.home",111600));
    assert(visit("fixture.home",111601));
    const auto after=endpoint.Read();
    assert(before.Period==after.Period && before.Cloud==after.Cloud &&
           before.Precipitation==after.Precipitation && before.Mist==after.Mist);
    assert(visit("fixture.home",111600));
    for(int trip=0;trip<20;++trip){
        assert(visit("fixture.neighbor",111600));
        assert(visit("fixture.home",111600));
        assert(!visit("fixture.home",111600));
    }
}

static void Shelter(const Climate::Catalog& catalog)
{
    const auto point=Weather::ForPlace(catalog,61226,"valley.farm",49.*3600).value();
    const auto env=ValleyWeather::Channels(point);
    assert(env.Precipitation>0.);
    const Places::Vec eyes[]={{622,-1210,174},{942,-1210,174},{-578,-2984,185},
                              {-412,-2984,185},Village::MillFrame.World({500,-22,175})};
    int active=0, clipped=0;
    for(auto eye:eyes){
        assert(RainShelter::Exposure(eye.X,eye.Y,eye.Z)==0);
        const auto roofs=RainShelter::Nearby(eye.X,eye.Y,ValleyRain::FieldReach);
        assert(roofs.Count>0 && roofs.Count<4);
        for(int frame=0;frame<60;++frame){
            const double time=frame/30.;
            int nearCount=0, farCount=0;
            ValleyRain::Visit(eye.X,eye.Y,eye.Z,time,ValleyAir::Sample(time),ValleyAir::Sample(time-ValleyRain::TrailSeconds).Travel,env.Precipitation,
                [&](double x,double y,double z,double r){
                    assert(std::hypot(x-eye.X,y-eye.Y)+r<=ValleyRain::FieldReach);
                    const bool hit=roofs.Covered(x,y,z,r);
                    assert(hit==RainShelter::Covered(x,y,z,r));
                    clipped+=hit;
                    return hit;
                },
                [&](int,const ValleyRain::Streak& drop){
                    if(!ValleyWeather::Band(drop.Alpha))return;
                    if(drop.Veil)++farCount;
                    else ++nearCount;
                    const double x=eye.X-drop.X,y=eye.Y-drop.Y;
                    const double scale=drop.HalfWidth/std::sqrt(x*x+y*y);
                    for(double side:{-scale,scale})for(double t:{0.,.5,1.})
                        assert(RainShelter::Exposure(drop.X+drop.DX*t-y*side,
                            drop.Y+drop.DY*t+x*side,drop.Z+drop.DZ*t)==1);
                });
            assert(nearCount>0 && farCount>0 && nearCount<=ValleyRain::NearCount &&
                   farCount<=ValleyRain::VeilCount);
            active+=nearCount+farCount;
        }
    }
    assert(active>0 && clipped>0);
    std::cout<<"300 sheltered frames, "<<active<<" active, "<<clipped<<" clipped\n";
}

int main()
{
    using namespace ValleyWeather;
    const auto catalog=ReadClimate();
    SkyAndClock(catalog);
    Returning(catalog);
    Shelter(catalog);
    assert(Band(0.)==0 && Band(.01)>0 && Band(1.)==Bands-1);
    for(int y=0;y<Rows;++y)for(int x=0;x<Width;++x){
        const double a=Mask(x,y);
        assert(a>=0. && a<=Peak);
        if(!x||x==Width-1||y%Height==0||y%Height==Height-1||y<Height)assert(a==0.);
    }
}
