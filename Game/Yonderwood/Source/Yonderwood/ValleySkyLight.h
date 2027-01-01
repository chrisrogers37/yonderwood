#pragma once
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>

namespace Farm::ValleySkyLight
{
// Continuous presentation channels only. A change of event or place never
// changes the position of the moving banks, sampled in active seconds.
struct Channels
{
    double Cloud, Precipitation, Mist;

    bool Changed(Channels Other,double Limit)const
    {
        return std::abs(Cloud-Other.Cloud)>Limit ||
               std::abs(Precipitation-Other.Precipitation)>Limit ||
               std::abs(Mist-Other.Mist)>Limit;
    }
};

struct Lighting
{
    float Shade, Intensity, Depth, Sunlight, Veil;
};

inline Lighting Illuminate(Channels C,double Light,double Warm,double Cover)
{
    // Leave the existing ambient bounce, moon and interior lamps alone.
    // Even a full bank lets a little of the moving cloud shadow through.
    const double Passing=Cover*(.13+.25*Warm)*(1.-.45*C.Cloud);
    const double Shade=Light*(Passing+.32*C.Cloud+.12*C.Precipitation+.06*C.Mist);
    const double Intensity=.48+Light*(3.55+Warm*2.25)*(1.05-Shade);
    // Add depth after interpolating the cached noise. Dim the sun's rim
    // and scatter some cool light across the dome all the way to the hills.
    const double Depth=.47*C.Cloud+.09*C.Precipitation-.09;
    const double Sunlight=1.-.58*C.Cloud-.23*C.Precipitation-.18*C.Mist;
    const double Veil=.39*C.Cloud+.28*C.Precipitation+.27*C.Mist;
    return {float(Shade),float(Intensity),float(Depth),float(Sunlight),float(Veil)};
}

struct Key
{
    std::string_view Region, Profile, Revision;
    std::int64_t Period;
};

struct Refresh
{
    bool Light, Sky;
};

class Cache
{
    // Own the identity even if the caller unloads the catalog.
    std::string Region, Profile, Revision;
    std::int64_t Period=0;
    bool Valid=false;
    double LastWorld=0, LastActive=0, SkyUpdate=0, SkyHour=0, LightHour=0;
    Channels SkyAir{}, LightAir{}, LastAir{};

public:
    void Invalidate(){Valid=false;}
    const std::string& RenderedRegion()const{return Region;}
    std::int64_t RenderedPeriod()const{return Period;}

    Refresh Update(Key K,double WorldSeconds,double Active,double Hour,Channels C)
    {
        // Compare consecutive observations, even on frames that skipped a
        // redraw. The world clock is capped at 96x and waits use no active time.
        const double Elapsed=Active-LastActive, Advance=WorldSeconds-LastWorld;
        const bool Jump=Elapsed<0 || Advance<0 || (Elapsed==0 && Advance!=0) ||
                        Advance>96.*Elapsed+.00001;
        LastActive=Active;
        LastWorld=WorldSeconds;
        const bool Reset=!Valid || Jump || Period!=K.Period ||
                         Region!=K.Region || Profile!=K.Profile || Revision!=K.Revision;
        if(Reset){
            Region=K.Region;
            Profile=K.Profile;
            Revision=K.Revision;
            Period=K.Period;
            Valid=true;
        }
        // Keep the usual sky cadence through a slow front. Bound the error
        // for fast spatial blends and refresh a stationary observer immediately.
        const double Limit=Elapsed==0 && C.Changed(LastAir,0.)?0.:.025;
        LastAir=C;
        const bool Light=Reset || std::abs(Hour-LightHour)>.003 || C.Changed(LightAir,Limit);
        const bool Sky=Reset || Active-SkyUpdate>=.15 || std::abs(Hour-SkyHour)>=.005 ||
                       C.Changed(SkyAir,Limit);
        if(Light){
            LightHour=Hour;
            LightAir=C;
        }
        if(Sky){
            SkyUpdate=Active;
            SkyHour=Hour;
            SkyAir=C;
        }
        return {Light,Sky};
    }
};
}
