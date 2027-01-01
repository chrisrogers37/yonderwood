#pragma once
#include "HomesteadSound.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Farm::WheelSound
{
inline constexpr int Rate=24000,PaddleCount=24;
inline constexpr double DegreesPerSecond=20.;
inline constexpr double PaddleInterval=360./PaddleCount/DegreesPerSecond;
inline constexpr int ContactSamples=int(PaddleInterval*Rate);
static_assert(ContactSamples==PaddleInterval*Rate);

namespace Detail
{
// Index the noise directly so returning to the river needs no filter warm-up.
// Separate streams keep the water independent of the strikes and play seeds.
inline double Noise(std::uint64_t Index,std::uint64_t Stream)
{
    auto X=Index+Stream*0x9e3779b97f4a7c15ULL;
    X=(X^(X>>30))*0xbf58476d1ce4e5b9ULL;
    X=(X^(X>>27))*0x94d049bb133111ebULL;
    return double((X^(X>>31))>>32)/2147483648.-1.;
}

inline double Water(std::uint64_t Sample,int Span,std::uint64_t Stream)
{
    const auto I=Sample/Span;
    const double U=double(Sample%Span)/Span;
    return Noise(I,Stream)*(1.-U)+Noise(I+1,Stream)*U;
}
}

// FirstSample is active play time in samples, never scaled by the world clock.
// The wash continues through each boundary. Only the impact envelopes reset.
inline void Render(std::int16_t* Out,int Count,std::int64_t FirstSample)
{
    using namespace Farm::Acoustics;
    using Detail::Noise;
    using Detail::Water;
    std::uint64_t Sample=FirstSample>0?std::uint64_t(FirstSample):0;
    while(Count>0){
        const auto Strike=Sample/ContactSamples;
        const int Offset=int(Sample%ContactSamples);
        const int N=std::min(Count,ContactSamples-Offset);
        const double Wood=147.+19.*Noise(Strike%PaddleCount,1);
        // The wheel has a spoke every third board. Let the brace take the
        // load with a deeper knock and an occasional little settling creak.
        const bool Brace=Strike%3==0;
        const double Settle=Brace?.34+.23*Noise(Strike,8):0.;
        const double Delay=.075+.024*Noise(Strike,9);
        const double Load=(Brace?1.28:.86)+.30*Noise(Strike,2);
        const double Spill=1.+.40*Noise(Strike,3);
        const double Return=.269+.021*Noise(Strike,4);
        const double Bubble=585.+228.*Noise(Strike,5);
        const double Drip=.39+.115*Noise(Strike,10);
        const double Drips=.56+.43*Noise(Strike,11);
        for(int I=0;I<N;++I,++Sample){
            const double T=double(Offset+I)/Rate;
            const double Low=Water(Sample,53,6);
            const double Mid=Water(Sample,12,7);
            const double Fine=Water(Sample,3,8);
            const double Wash=.124*Low+.082*Mid+.033*Fine;
            const double U=T-Delay;
            const double Timber=.29*Tap(T,Wood,.063,Mid)
                +.17*Tap(T-.009,Wood*2.81,.032,Fine)
                +Settle*(.34*Tap(U,Wood*.72,.056,Low)
                    +.066*Envelope(U,.23)*Tone(320.-153.*U+.95*Tone(18.,U),U));
            const double Spray=Smooth(0,.014,T)*Smooth(.29,.035,T);
            // ShowMillWheel's spray rises 132*T - 490*T*T cm before falling back.
            const double Fall=T-Return;
            const double Splash=Envelope(Fall,.31)*(.070*Low+.061*Mid+.031*Fine)
                +.094*Droplet(Fall,Bubble)+.073*Droplet(Fall-.043,1.74*Bubble)
                +Drips*(.155*Droplet(T-Drip,1.21*Bubble)
                    +.063*Droplet(T-Drip-.084,2.8*Bubble));
            const double X=Wash+Load*(Timber+Spray*(.117*Mid+.083*Fine))+Spill*Splash;
            *Out++=std::int16_t(32767.*X/std::sqrt(1.+X*X));
        }
        Count-=N;
    }
}
}
