#pragma once
#include <algorithm>

namespace Farm
{
struct MillVisit
{
    // Dt is active play time in seconds. Waiting for morning does not end a visit.
    void Update(double Dt,double Distance,bool Inside)
    {
        if(Dt<=0)return;
        if(Inside || Distance>(AtMill?480.:350.))
        {
            // Keep the first greeting unchanged until the visitor actually leaves.
            if(Greeted)Remembered=true;
            AtMill=Greeted=false;
            Elapsed=0;
            return;
        }
        AtMill=true;
        Elapsed+=Dt;
        // Frame deltas can sum to just under 2.4 seconds at the last frame.
        if(Elapsed>=ReadyAt-1.e-6)Elapsed=ReadyAt;
    }

    bool Near()const{return AtMill;}
    bool Busy()const{return AtMill && Elapsed<ReadyAt;}
    bool Ready()const{return Elapsed>=ReadyAt && !Greeted;}
    bool Familiar()const{return Remembered;}
    bool Spoken()const{return Greeted;}
    bool Talk()
    {
        if(!Ready())return false;
        Greeted=true;
        return true;
    }

    double Tie()const{return std::min(Elapsed/KnotAt,1.);}
    double Attention()const
    {
        const double T=std::max(0.,(Elapsed-KnotAt)/(ReadyAt-KnotAt));
        return T*T*(3.-2.*T);
    }

private:
    static constexpr double KnotAt=2.,ReadyAt=2.4;
    double Elapsed=0;
    bool AtMill=false,Greeted=false,Remembered=false;
};
}
