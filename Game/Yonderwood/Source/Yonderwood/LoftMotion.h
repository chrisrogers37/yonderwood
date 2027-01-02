#pragma once
#include <algorithm>
#include <cmath>

namespace Farm
{
// Sample absolute play time. Menu frames and paused renders hold the same rung.
// The descent follows the identical space curve in reverse, facing the ladder.
struct LoftMotion
{
    static constexpr double Duration=2.8;
    static constexpr double Beats[]={.22,.335,.423,.515};
    double Start=-1.;
    bool Up=true;
    void Begin(double Now,bool Ascending){Start=Now;Up=Ascending;}
    bool Active()const{return Start>=0.;}
    bool Finished(double Now)const{return Active()&&Now>=Start+Duration;}
    // The window and the hatch share the same landing. Keep the old
    // approach limit and require a view within 30 degrees of the hatch.
    static bool AtHatch(double Y,double Cosine)
    {
        return Y>-2860. && Cosine>=.8660254037844386;
    }
    double Path(double Now)const
    {
        const double P=std::clamp((Now-Start)/Duration,0.,1.);
        return Up?P:1.-P;
    }
    static double Ramp(double From,double Until,double T)
    {
        const double U=std::clamp((T-From)/(Until-From),0.,1.);
        return U*U*(3.-2.*U);
    }
    // Beam centreline descends 269 cm over 374 cm. Allow for the
    // 15 cm timber radius and the camera near plane on either side.
    static double ClearEye(double X,double Eye)
    {
        return std::min(Eye,587.-std::abs(X+82.)*(269./374.));
    }
    struct Frame { double Approach,Height,Across,Turn; };
    Frame Sample(double Now)const
    {
        const double T=Path(Now);
        // Duck under the rafters until the shoulders have cleared the hatch.
        // A constant-speed middle keeps even the longest diagonal descent
        // gentle. Match the speed at both ends with a short acceleration.
        const double U=std::clamp((T-.585)/(.984-.585),0.,1.);
        constexpr double EaseTime=.16;
        const double Tail=std::min(U,1.-U);
        const double Travel=(Tail<EaseTime?Tail*Tail/(2.*EaseTime):Tail-EaseTime*.5)/(1.-EaseTime);
        const double Across=U<.5?Travel:1.-Travel;
        return {Ramp(0.,.185,T),.61*Ramp(.16,.61,T)+.39*Across,
                Across,Ramp(.53,1.,T)};
    }
    struct Contact { int Rung; double Reach,Grip; };
    Contact Hand(double Now,int Side)const
    {
        const double U=Path(Now);
        constexpr int Rungs[]={6,8,10,11};
        for(int K=Side;K<4;K+=2){
            const double T=U-Beats[K];
            if(T<-.095||T>.098)continue;
            const double Reach=Ramp(-.095,-.029,T)*(1.-Ramp(.033,.098,T));
            return {Rungs[K],Reach,Reach*Ramp(-.048,-.009,T)*(1.-Ramp(.018,.062,T))};
        }
        return {};
    }
};
}
