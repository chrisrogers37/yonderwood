#pragma once
#include "ValleyAir.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace Farm::Storm
{
// One per active world. Advance once with the already blended weather gain.
// Keep this history across place changes, including the time spent indoors.
class Motion
{
    struct Point
    {
        double Time, Raw, Travel, Incoming, Gain;
    };

    // First and latest endpoint per 1/24 s, plus room for a same-time
    // change. 160 buckets span more than the oldest smoke sample (6.4 s)
    // even at unlimited presentation rates. No catch-up loop after a gap.
    static constexpr int Capacity=3*160;
    // Leave headroom for cm/s, doubled wind and differences of positions.
    static constexpr double MaxSeconds=std::numeric_limits<double>::max()/128.;
    Point History[Capacity]{};
    int First=0, Count=0;

    const Point& Get(int Index) const { return History[(First+Index)%Capacity]; }

    void Append(Point Next)
    {
        if(Count>=2 && std::floor(Get(Count-2).Time*24.)==std::floor(Next.Time*24.)){
            const Point& Last=Get(Count-1);
            const bool Three=Count>=3 && std::floor(Get(Count-3).Time*24.)==std::floor(Next.Time*24.);
            if(Three || Last.Incoming==Last.Gain) --Count;
        }
        if(Count==Capacity){
            First=(First+1)%Capacity;
            --Count;
        }
        History[(First+Count)%Capacity]=Next;
        ++Count;
    }

    static double Extend(const Point& A,double Raw,double Gain)
    {
        if(Gain==1. && A.Travel==A.Raw) return Raw;
        return A.Travel+(Raw-A.Raw)*Gain;
    }

    static ValleyAir::Frame Apply(ValleyAir::Frame Air,double Travel,double Gain)
    {
        Air.Travel=Travel;
        if(Gain==1.) return Air;
        Air.Gust=std::clamp(Air.Gust*Gain,0.,1.);
        Air.Sway=std::clamp(Air.Sway*Gain,-1.,1.);
        Air.Cross=std::clamp(Air.Cross*Gain,-1.,1.);
        return Air;
    }

public:
    void Reset() { Count=0; }

    void Advance(double Seconds,double Wind)
    {
        if(!std::isfinite(Seconds) || Seconds<0. || Seconds>MaxSeconds) return;
        const double Raw=ValleyAir::Sample(Seconds).Travel;
        const double Gain=std::isfinite(Wind)?std::clamp(Wind,0.,2.):1.;
        if(!Count || Seconds<Get(Count-1).Time){
            Reset();
            Append({Seconds,Raw,Raw*Gain,Gain,Gain});
            return;
        }
        Point& Last=History[(First+Count-1)%Capacity];
        if(Seconds==Last.Time){
            // A clock skip can change the forecast while motion is paused.
            Last.Gain=Gain;
            return;
        }
        // Integrate on the exact ValleyAir distance increment. Gain varies
        // linearly over this increment, so a lull never undoes earlier drift.
        const double Travel=Extend(Last,Raw,.5*(Last.Gain+Gain));
        Append({Seconds,Raw,Travel,Gain,Gain});
    }

    ValleyAir::Frame At(double Seconds) const
    {
        if(!std::isfinite(Seconds) || std::abs(Seconds)>MaxSeconds)
            Seconds=Count?Get(Count-1).Time:0.;
        const auto Air=ValleyAir::Sample(Seconds);
        if(!Count) return Air;
        const Point& Last=Get(Count-1);
        if(Seconds>=Last.Time)
            return Apply(Air,Extend(Last,Air.Travel,Last.Gain),Last.Gain);
        const Point& Start=Get(0);
        if(Seconds<Start.Time)
            return Apply(Air,Extend(Start,Air.Travel,Start.Incoming),Start.Incoming);

        int Lo=0, Hi=Count-1;
        while(Hi-Lo>1){
            const int Mid=(Lo+Hi)/2;
            if(Get(Mid).Time<=Seconds) Lo=Mid;
            else Hi=Mid;
        }
        const Point& A=Get(Lo);
        const Point& B=Get(Hi);
        if(Seconds==A.Time || B.Raw<=A.Raw) return Apply(Air,A.Travel,A.Gain);
        const double U=std::clamp((Air.Travel-A.Raw)/(B.Raw-A.Raw),0.,1.);
        const double Gain=A.Gain+(B.Incoming-A.Gain)*U;
        if(A.Gain==B.Incoming && B.Travel==Extend(A,B.Raw,A.Gain))
            return Apply(Air,Extend(A,Air.Travel,A.Gain),A.Gain);
        // Integrate the interpolated gain, normalized to the actual distance
        // between stored endpoints even when frames were coalesced.
        const double Sum=A.Gain+B.Incoming;
        const double Fraction=Sum>0.?U*(A.Gain+Gain)/Sum:U;
        return Apply(Air,A.Travel+(B.Travel-A.Travel)*Fraction,Gain);
    }
};
}
