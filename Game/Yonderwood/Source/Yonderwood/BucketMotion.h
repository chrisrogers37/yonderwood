#pragma once
#include <algorithm>

namespace Farm
{
// Visual follow-through only. Inventory and troughs change at the instant
// of use, even when the animation is interrupted by a new action or dawn.
struct BucketMotion
{
    enum class Action { None, Lift, Draw, Tip, Lower };
    Action Kind=Action::None;
    double Start=0.;
    int Home=-1, Trough=-1;
    bool Loaded=false;

    void Pickup(double Now){*this={Action::Lift,Now};}
    void Draw(double Now){*this={Action::Draw,Now};}
    void Pour(double Now,int Row,int From){*this={Action::Tip,Now,From,Row,true};}
    void Return(double Now,bool Full,int From){*this={Action::Lower,Now,From,-1,Full};}

    double Duration()const
    {
        switch(Kind){
        case Action::Lift:return .62;
        case Action::Draw:return .94;
        case Action::Tip:return 1.26;
        case Action::Lower:return .56;
        default:return 0.;
        }
    }
    bool Active(double Now)const{return Now>=Start&&Now<Start+Duration();}
    bool Busy(double Now)const{return Home>=0&&Active(Now);}

    // The camera stays free during a pour. Fade the stream
    // when the player backs away or lowers the lip below the trough.
    static double Reach(double Run,double Fall)
    {
        return std::clamp((195.-Run)/35.,0.,1.)*std::clamp(Fall/12.,0.,1.);
    }

    struct Frame
    {
        double Lower=0., Dip=0., Lift=0., Tip=0., Stream=0.;
        double Water=0., Curl=1., Settle=0.;
    };
    Frame At(double Now,bool Full)const
    {
        Frame F;
        F.Water=Full?1.:0.;
        if(!Active(Now))return F;
        auto Ease=[Age=Now-Start](double From,double To){
            double T=std::clamp((Age-From)/(To-From),0.,1.);
            return T*T*(3.-2.*T);
        };
        switch(Kind){
        case Action::Lift:
            F.Lower=1.-Ease(.05,.46);
            F.Curl=Ease(0.,.19);
            F.Settle=Ease(.23,.44)*(1.-Ease(.44,Duration()));
            break;
        case Action::Draw:
            F.Dip=Ease(0.,.34)*(1.-Ease(.44,.86));
            F.Water=Ease(.27,.58);
            F.Settle=Ease(.54,.78)*(1.-Ease(.78,Duration()));
            break;
        case Action::Tip:
            F.Lift=Ease(0.,.31)*(1.-Ease(.84,1.16));
            F.Tip=Ease(.17,.68)*(1.-Ease(.80,1.12));
            F.Stream=Ease(.33,.43)*(1.-Ease(.70,.82));
            F.Water=1.-Ease(.33,.80);
            F.Lower=Ease(.93,Duration());
            F.Curl=1.-Ease(1.11,Duration());
            break;
        case Action::Lower:
            F.Water=Loaded?1.:0.;
            F.Lower=Ease(0.,.49);
            F.Curl=1.-Ease(.39,Duration());
            break;
        default:break;
        }
        return F;
    }
};
}
