#pragma once
#include "BreezeResponse.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Farm::Storm
{
struct RainLevels
{
    double Outside=0., Roof=0., Gain=0., PlaceGain=1.;
    bool Paused=false;

    // Retain an existing wet voice through a pause. Never start it until resume.
    bool Live() const { return Gain>0.&&(Outside>0.||Roof>0.); }
};

// Read the same camera exposure as visible rain. Only the loft has an audible
// aperture. Other shelters (even outdoor ones) still receive roof patter.
inline RainLevels RainMix(double precipitation,double exposure,double open01,double distanceCm,
                          bool localLoft,double volume,bool talking,bool paused)
{
    if(!std::isfinite(precipitation)||!std::isfinite(exposure)||!std::isfinite(volume))return {};
    const double rain=std::clamp(precipitation,0.,1.);
    const double sky=std::clamp(exposure,0.,1.);
    // Match the 195..280 cm falloff of WindowWind at the measured hinge.
    const double window=localLoft&&std::isfinite(distanceCm)&&distanceCm>=0.
        ? BreezeResponse::Exposure(open01)*BreezeResponse::Exposure((280.-distanceCm)/85.) : 0.;
    const double direct=sky+(1.-sky)*.68*window;
    // PlaceGain acts on already selected local sources before their envelopes.
    // Leave their distance, screening, master volume and dialogue rules intact.
    return {rain*direct,rain*(1.-sky),std::clamp(volume,0.,1.)*(talking?.35:1.),
            1.-.25*rain*(1.-direct),paused};
}

// One mono stream per listener. Never key it by region, place or weather event.
// Levels.Gain belongs on the component so mute and duck also affect queued PCM.
class RainPCM
{
public:
    static constexpr int Rate=24000;

    void Reset() { *this={}; }

    void Render(std::int16_t* out,int count,const RainLevels& levels)
    {
        if(count<=0)return;
        if(!levels.Live()||levels.Paused){
            std::fill_n(out,count,0);
            return;
        }
        for(int i=0;i<count;++i){
            // Sample-time smoothing keeps crossings and restarts independent of frame rate.
            Direct+=(levels.Outside-Direct)/600.;
            Covered+=(levels.Roof-Covered)/600.;
            const double noise=Texture();
            Fine+=.62*(noise-Fine);
            Wash+=.12*(noise-Wash);
            Timber+=.08*(Wash-Timber);
            // Short spatters on leaves and slower, lower impacts through the roof.
            const double drop=Texture();
            Spatter=drop>.995?(drop-.995)*42.:Spatter*.986;
            Tap=drop<-.998?(-drop-.998)*270.:Tap*.994;
            const double field=(.15+Spatter)*Fine+.07*Wash;
            const double roof=(.13+Tap)*Timber+.028*Wash;
            const double sample=.70*(Direct*field+Covered*roof);
            out[i]=std::int16_t(32767.*std::clamp(sample,-.98,.98));
        }
    }

private:
    // Local audio texture only, independent of the weather sampler and play seeds.
    double Texture()
    {
        Seed^=Seed<<13;
        Seed^=Seed>>17;
        Seed^=Seed<<5;
        return double(Seed)/2147483648.-1.;
    }

    std::uint32_t Seed=0xa034722bu;
    double Direct=0.,Covered=0.,Fine=0.,Wash=0.,Timber=0.,Spatter=0.,Tap=0.;
};
}
