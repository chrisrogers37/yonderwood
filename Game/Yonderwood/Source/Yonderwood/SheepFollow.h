#pragma once
#include <algorithm>
#include <cmath>

namespace Farm
{
enum class Sheep {Grazing,Following,Lost,Waiting,Settled,Staying,Roaming};

constexpr Sheep SheepOnRequest(Sheep State)
{
    if(State==Sheep::Following)return Sheep::Staying;
    if(State==Sheep::Staying||State==Sheep::Roaming)return Sheep::Following;
    return State;
}

// Cottage waiting is temporary. After a stay, only an invitation resumes following.
constexpr Sheep SheepOnWalk(Sheep State,double Gap,bool AtGate)
{
    if(State==Sheep::Following&&Gap>980&&!AtGate)return Sheep::Lost;
    if(State==Sheep::Waiting&&Gap<960)return Sheep::Following;
    if((State==Sheep::Grazing||State==Sheep::Lost)&&Gap<375)return Sheep::Following;
    return State;
}

// Distances in centimetres, time in active seconds independent of clock speed.
struct PastureRoam
{
    static constexpr double StaySeconds=45.,Radius=420.;
    double Speed=0;

    void Dawn(){StayLeft=0;}

    template<class Position,class ClearPath>
    void Advance(Sheep& State,double Dt,Position& Here,double& Heading,double& Stride,
                 bool Busy,ClearPath Clear)
    {
        if(Dt<=0)return;
        if(State==Sheep::Staying){
            StayLeft-=Dt;
            if(StayLeft>1.e-7)return;
            Dt=std::max(0.,-StayLeft);
            State=Sheep::Roaming;
            HomeX=Here.X; HomeY=Here.Y;
        }
        if(State!=Sheep::Roaming)return;
        if(Busy){Speed=0;return;}
        while(Dt>0){
            if(Rest>0){
                const double Graze=std::min(Rest,Dt);
                Rest-=Graze;
                Dt-=Graze;
                if(Dt<=0)return;
            }
            if(!Walking&&!ChoosePatch(Here,Clear)){
                Rest=3.;
                continue;
            }

            const double Step=std::min(Dt,1./30.);
            Dt-=Step;
            const double DX=GoalX-Here.X,DY=GoalY-Here.Y;
            const double Turn=std::remainder(std::atan2(DY,DX)*180./Pi-Heading,360.);
            Heading+=std::clamp(Turn,-100.*Step,100.*Step);
            if(std::abs(Turn)>100.*Step)continue;

            const double Gap=std::hypot(DX,DY);
            constexpr double Accel=90.;
            Speed=std::min({60.,Speed+Accel*Step,std::sqrt(2.*Accel*Gap)});
            const double Travel=std::min(Gap,Speed*Step);
            const Position Next{Here.X+DX*(Travel/Gap),Here.Y+DY*(Travel/Gap)};
            if(!Clear(Here,Next)){
                Stop(3.);
                continue;
            }
            Here=Next;
            Stride+=Travel;
            if(Gap-Travel<1.e-6)Stop(12.+(Patch*4)%7);
        }
    }

private:
    static constexpr double Pi=3.141592653589793;
    double StayLeft=StaySeconds,Rest=2.;
    double HomeX=0,HomeY=0,GoalX=0,GoalY=0;
    unsigned Patch=0;
    bool Walking=false;

    void Stop(double Seconds){Rest=Seconds; Speed=0; Walking=false;}

    template<class Position,class ClearPath>
    bool ChoosePatch(Position Here,ClearPath Clear)
    {
        // Rotate successive walks by the golden angle. Probe the whole route
        // before turning, then check each step again in case someone moves.
        for(int Try=0;Try<16;++Try){
            const double Angle=Patch*2.399963229728653;
            const double Length=115.+(Patch*53)%120;
            ++Patch;
            GoalX=Here.X+std::cos(Angle)*Length;
            GoalY=Here.Y+std::sin(Angle)*Length;
            if(std::hypot(GoalX-HomeX,GoalY-HomeY)>Radius)continue;
            Position Prev=Here;
            const int Count=static_cast<int>(std::ceil(Length/6.));
            for(int I=1;I<=Count;++I){
                const Position Next{Here.X+(GoalX-Here.X)*I/Count,Here.Y+(GoalY-Here.Y)*I/Count};
                if(!Clear(Prev,Next))break;
                if(I==Count){Walking=true;return true;}
                Prev=Next;
            }
        }
        return false;
    }
};
}
