#pragma once
#include "ResidentSight.h"

namespace Farm
{
// Own one instance per resident per outing. Time is active seconds. Inventory,
// dialogue selection and the resident's ordinary work clock live elsewhere.
class ResidentVisit
{
public:
    // Working includes occupied hands. Busy defers acquisition for a short
    // incompatible job. Speaking is direct engagement with this resident.
    enum class Activity { Working, Busy, Speaking };
    enum class Arrival { None, First, Return };
    struct Frame
    {
        double Look=0,Dip=0,Age=-1;
        ResidentSight::Point Target{};
        bool Tracking=false;
    };

    static constexpr double Enter=320,Leave=525;
    static constexpr double Acquire=.15,Depart=.75,Cooldown=3.;
    static constexpr double Duration=1.98,Blend=.30;

    Frame Pose() const {return Output;}
    // Passive onsets only. Direct conversation may establish familiarity
    // without incrementing either count.
    int Starts() const {return StartCount;}
    int Returns() const {return ReturnCount;}
    const ResidentSight::View& Sight() const {return LastSight;}

    // Each input holds over Dt. Return a one-tick event, never a sticky pose flag.
    Arrival Advance(double Dt,const ResidentSight::View& View,Activity Doing=Activity::Working)
    {
        if(!std::isfinite(Dt) || Dt<=0)return Arrival::None;
        const bool Cooling=Remaining>TimeEpsilon;
        Remaining=std::max(0.,Remaining-Dt);
        const bool Valid=std::isfinite(View.Distance) && View.Distance>=0 &&
            View.State!=ResidentSight::Result::Unknown && View.Target.Valid();
        LastSight=Valid ? View : ResidentSight::View{};
        const bool Far=Valid && View.Distance>=Leave-RangeEpsilon;
        const bool Clear=Valid && !Far && View.State==ResidentSight::Result::Clear;
        const bool Near=Clear && View.Distance<=Enter+RangeEpsilon;

        // Sight loss, rear crossings and a single frame outside do not rearm.
        Away=Latched && Far ? Away+Dt : 0.;
        if(Away>=Depart-TimeEpsilon){
            Latched=false;
            Away=0;
        }

        const bool Talking=Clear && Doing==Activity::Speaking && (Near || Latched);
        Arrival Event=Arrival::None;
        if(!Latched && Near && (Talking || Cooling)){
            // Direct contact counts even if it precedes a glance. A quick
            // return is consumed now so it cannot start later while idle.
            Latched=true;
            if(Talking)Known=true;
        }
        if(!Latched && Near && Doing==Activity::Working){
            Dwell+=Dt;
            if(Dwell>=Acquire-TimeEpsilon){
                Event=Known?Arrival::Return:Arrival::First;
                Latched=Known=true;
                Returning=Event==Arrival::Return;
                ++StartCount;
                if(Returning)++ReturnCount;
                Mode=Phase::Glance;
                // Carry time beyond the precise threshold into the cue.
                Elapsed=std::max(0.,Dwell-Acquire);
                Remaining=std::max(0.,Cooldown-Elapsed);
                Dwell=0;
            }
        }else Dwell=0;

        if(Talking)Transition(Phase::Conversation);
        else if(Mode==Phase::Conversation ||
                (Mode==Phase::Glance && (!Clear || Doing!=Activity::Working)))
            Transition(Phase::Release);

        if(Event==Arrival::None)Elapsed=std::min(Duration,Elapsed+Dt);
        Sample(View.Target);
        return Event;
    }

private:
    enum class Phase { Idle, Glance, Conversation, Release };
    static constexpr double TimeEpsilon=1.e-9,RangeEpsilon=1.e-8;
    double Dwell=0,Away=0,Remaining=0,Elapsed=0;
    bool Known=false,Latched=false,Returning=false;
    Phase Mode=Phase::Idle;
    Frame Output{},From{};
    int StartCount=0,ReturnCount=0;
    ResidentSight::View LastSight{};

    static double Ease(double A,double B,double T)
    {
        const double U=std::clamp((T-A)/(B-A),0.,1.);
        return U*U*(3.-2.*U);
    }

    void Transition(Phase Next)
    {
        if(Mode==Next)return;
        Mode=Next;
        From=Output;
        Elapsed=0;
    }

    void Sample(ResidentSight::Point Target)
    {
        if((Mode==Phase::Glance && Elapsed>=Duration-TimeEpsilon) ||
           (Mode==Phase::Release && Elapsed>=Blend-TimeEpsilon))Mode=Phase::Idle;
        switch(Mode){
            case Phase::Glance:{
                const double Look=Ease(0.,.46,Elapsed)*(1.-Ease(1.22,Duration,Elapsed));
                const double Dip=Returning?Ease(.54,.72,Elapsed)-Ease(.72,.97,Elapsed):0.;
                Output={Look,Dip,Elapsed,Target,true};
                break;
            }
            case Phase::Conversation:{
                // Stop the nod at its current angle and unwind it as speech takes over.
                const double T=Ease(0.,Blend,Elapsed);
                Output={From.Look+(1.-From.Look)*T,From.Dip*(1.-T),-1.,Target,true};
                break;
            }
            case Phase::Release:{
                // Never track a hidden visitor. Unwind from the last visible target.
                const double Weight=1.-Ease(0.,Blend,Elapsed);
                Output={From.Look*Weight,From.Dip*Weight,-1.,From.Target,false};
                break;
            }
            case Phase::Idle:
                Output={};
                break;
        }
    }
};
}
