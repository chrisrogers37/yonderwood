#include "../Game/Yonderwood/Source/Yonderwood/WheelSound.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace Farm::WheelSound;
using Sample=std::int16_t;
constexpr int Contact=int(Rate*PaddleInterval);
static_assert(PaddleCount==24 && DegreesPerSecond==20 && Rate==24000 && Contact==18000);

static double Rms(const Sample* P,int N)
{
    double Energy=0;
    for(int I=0;I<N;++I){
        const double X=P[I]/32768.;
        Energy+=X*X;
    }
    return std::sqrt(Energy/N);
}

static void Seek(std::int64_t Start)
{
    std::vector<Sample> Whole(3*Contact),Chopped(Whole.size());
    Render(Whole.data(),int(Whole.size()),Start);
    for(int I=int(Whole.size());I>0;){
        const int N=std::min(I,317);
        I-=N;
        Render(Chopped.data()+I,N,Start+I);
    }
    assert(Whole==Chopped);
    assert(Rms(Whole.data(),int(Whole.size()))>.08);
    if(Start>0){
        Render(Chopped.data(),int(Chopped.size()),std::uint32_t(Start));
        assert(Whole!=Chopped);
    }
}

int main()
{
    Seek(0);
    Seek(365LL*86400*Rate-17);
    constexpr int Contacts=4*PaddleCount;
    std::vector<Sample> Wave(Contacts*Contact);
    Render(Wave.data(),int(Wave.size()),0);
    int Peak=0,Seam=0;
    for(Sample S:Wave) Peak=std::max(Peak,std::abs(int(S)));
    double Min=1,Max=0,Attack=0,Tail=0;
    for(int I=0;I<Contacts;++I){
        const Sample* P=Wave.data()+I*Contact;
        if(I>0) Seam=std::max(Seam,std::abs(P[0]-P[-1]));
        const double Hit=Rms(P,Rate/10);
        Min=std::min(Min,Hit);
        Max=std::max(Max,Hit);
        Attack+=Hit;
        Tail+=Rms(P+Contact-Rate/10,Rate/10);
        // Even the same paddle should throw different spray next revolution.
        for(int J=0;J<I;++J)
            assert(!std::equal(P,P+Rate/10,Wave.data()+J*Contact));
    }
    const double Level=Rms(Wave.data(),int(Wave.size()));
    std::printf("%d contacts RMS %.5f peak %.5f largest seam %.5f attack %.5f..%.5f attack/tail %.3f\n",
        Contacts,Level,Peak/32768.,Seam/32768.,Min,Max,Attack/Tail);
    assert(Level>=.10 && Level<=.16 && Peak<30000);
    assert(Seam<2000 && Max>Min*1.15 && Attack>Tail*1.5 && Tail>Contacts*.045);
}
