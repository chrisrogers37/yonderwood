#pragma once
#include <algorithm>

namespace Farm
{
// Presentation follows the outing clock, including when a frame repeats
// during pause. The outing owns the final change to the trough.
struct BucketMotion
{
    static constexpr double FlowStart=.33, FlowEnd=.79, Flight=.12;
    static constexpr double ReturnLanding=.40, TipLanding=1.55, ReleaseDuration=.35;
    static constexpr double ReturnDuration=ReturnLanding+ReleaseDuration;
    static constexpr double TipDuration=TipLanding+ReleaseDuration;
    enum class Action { None, Lift, Draw, Tip, Lower };
    Action Kind=Action::None;
    double Start=0.;
    int Home=-1, Trough=-1;
    bool Loaded=false,ReturnQueued=false;

    bool QueueWhileLifting(double Now)
    {
        if(Kind!=Action::Lift||!Active(Now))return false;
        ReturnQueued=true;
        return true;
    }

    void Pickup(double Now){*this={Action::Lift,Now};}
    void Draw(double Now){*this={Action::Draw,Now};}
    void Pour(double Now,int Row,int From){*this={Action::Tip,Now,From,Row,true};}
    void Return(double Now,bool Full,int From){*this={Action::Lower,Now,From,-1,Full};}

    double Duration()const
    {
        switch(Kind){
        case Action::Lift:return .62;
        case Action::Draw:return .94;
        case Action::Tip:return TipDuration;
        case Action::Lower:return ReturnDuration;
        default:return 0.;
        }
    }
    bool Active(double Now)const{return Now>=Start&&Now<Start+Duration();}
    bool Busy(double Now)const{return Home>=0&&Active(Now);}

    static double Smooth(double Age,double From,double To)
    {
        const double T=std::clamp((Age-From)/(To-From),0.,1.);
        return T*T*(3.-2.*T);
    }

    // The same volume leaves the lip one flight time before it lands.
    double Fill(double Now)const
    {
        return Kind==Action::Tip?Smooth(Now-Start-Flight,FlowStart,FlowEnd):0.;
    }

    // The camera stays free during a pour. Fade the stream
    // when the player backs away or lowers the lip below the trough.
    static double Reach(double Run,double Fall)
    {
        return std::clamp((195.-Run)/35.,0.,1.)*std::clamp(Fall/12.,0.,1.);
    }

    struct Frame
    {
        double Dip=0., Lift=0., Tip=0., Stream=0.;
        double Water=0., Curl=1., Settle=0.;
        double Support=0., Head=0., Tail=0.;
        double Approach=1., Ground=0., Across=0., Down=0.;
        double Wrist=1., Extension=0.;
        double HandleHeight()const{return 20.*Lift;}

        // Ease the visible displacement of the grip. Interpolating the
        // depth linearly instead concentrates most of the motion near us.
        static double CarryWeight(double YardDepth,double CarryDepth,double Progress)
        {
            const double Near=std::max(1.,CarryDepth);
            const double Far=std::max(Near,YardDepth);
            const double Travel=Far*(1.-Progress);
            return Travel/(Travel+Near*Progress);
        }
        double PickupBlend(double YardDepth,double CarryDepth)const
        {
            return CarryWeight(YardDepth,CarryDepth,Ground);
        }
    };
    Frame At(double Now,bool Full)const
    {
        Frame F;
        F.Water=Full?1.:0.;
        if(!Active(Now))return F;
        const double Age=Now-Start;
        auto Ease=[Age](double From,double To){return Smooth(Age,From,To);};
        // Reverse the reach only once the pail is planted. Allow the
        // weight to come off the bail before uncurling the fingers.
        auto SetDown=[&](double Landing){
            F.Ground=Ease(Landing-ReturnLanding,Landing);
            F.Across=Ease(Landing-ReturnLanding,Landing-.145);
            F.Down=Ease(Landing-.17,Landing);
            F.Curl=1.-Ease(Landing+.10,Landing+.21);
            F.Approach=1.-Ease(Landing+.21,Duration());
            F.Wrist=F.Approach;
        };
        switch(Kind){
        case Action::Lift:
            // Arrive with the first wooden tap. Let the grip close and
            // take tension before the pail leaves the ground.
            F.Approach=Ease(0.,.13);
            // Let the open wrist trail the reach. Extend toward the back
            // of the hand mid-turn, then straighten before half closure.
            F.Wrist=Ease(0.,.18);
            F.Extension=22.*4.*F.Wrist*(1.-F.Wrist); // degrees
            F.Curl=Ease(.13,.24);
            F.Ground=1.-Ease(.27,Duration());
            F.Settle=Ease(.27,.44)*(1.-Ease(.44,Duration()));
            break;
        case Action::Draw:
            F.Dip=Ease(0.,.34)*(1.-Ease(.44,.86));
            F.Water=Ease(.27,.58);
            F.Settle=Ease(.54,.78)*(1.-Ease(.78,Duration()));
            break;
        case Action::Tip:
            // Get the free palm under the base before rotating the pins.
            // Keep both hands there until the pail is almost upright.
            F.Support=Ease(0.,.17)*(1.-Ease(1.07,1.22));
            F.Lift=Ease(.05,.31)*(1.-Ease(FlowEnd+Flight,1.20));
            F.Tip=Ease(.17,.68)*(1.-Ease(.80,1.12));
            F.Head=std::clamp((Age-FlowStart)/Flight,0.,1.);
            F.Tail=std::clamp((Age-FlowEnd)/Flight,0.,1.);
            F.Stream=Ease(FlowStart,.43)*(1.-Ease(FlowEnd,FlowEnd+Flight));
            F.Water=1.-Ease(FlowStart,FlowEnd);
            SetDown(TipLanding);
            break;
        case Action::Lower:
            F.Water=Loaded?1.:0.;
            SetDown(ReturnLanding);
            break;
        default:break;
        }
        return F;
    }
};
}
