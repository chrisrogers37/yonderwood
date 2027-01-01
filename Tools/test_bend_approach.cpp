#include "../Game/Yonderwood/Source/Yonderwood/BendApproach.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using Farm::Bend::Approach;

struct Trial
{
    Approach Rule;
    int Live[2]{};
    double Time=0, CostMs=.1;
    int Calls=0, Reject=0;

    bool Step(double First, double Second=900, bool Paused=false)
    {
        Calls=0;
        const bool Ok=Rule.Tick(First,Second,Paused,[&]{ return Time; },
            [&](int Owner,int Part,bool Acquire){
                assert(!Paused && Owner>=0 && Owner<2 && Part>=0 && Part<4);
                assert(Acquire==Rule.Wanted(Owner));
                assert(Part==Live[Owner]-(Acquire ? 0 : 1));
                Time+=CostMs/1000;
                if(++Calls==Reject) return false;
                Live[Owner]+=Acquire ? 1 : -1;
                return true;
            });
        assert(Calls<=2 && Live[0]==Rule.Count(0) && Live[1]==Rule.Count(1));
        assert(std::abs(Rule.LastMs-Calls*CostMs)<1e-8);
        return Ok;
    }
};

static void Interrupt()
{
    Trial T;
    assert(T.Step(426) && !T.Rule.Wanted(0));
    assert(T.Step(425) && T.Live[0]==2);
    assert(T.Step(550,900,true) && T.Rule.Wanted(0) && T.Live[0]==2);
    assert(T.Step(550) && T.Live[0]==1 && T.Rule.Cancellations==1);
    assert(T.Step(425,900,true) && !T.Rule.Wanted(0) && T.Live[0]==1);
    assert(T.Step(425) && T.Live[0]==3 && T.Rule.Cancellations==2);
    assert(T.Step(549) && T.Live[0]==4);
    assert(T.Step(426) && !T.Calls);
    assert(T.Step(550,400) && T.Live[1]==2 && T.Live[0]==4);
    assert(T.Step(900,550) && !T.Rule.Wanted(1));
    for(int I=0; I<6; ++I) assert(T.Step(900));
    assert(T.Live[0]==0 && T.Live[1]==0 && T.Rule.Operations==14);
}

static void BudgetAndFailure()
{
    Trial T;
    T.CostMs=.65;
    assert(T.Step(420,180) && T.Live[1]==1 && T.Calls==1 && !T.Rule.Overruns);
    T.CostMs=52;
    assert(T.Step(400,179) && T.Live[1]==2 && T.Calls==1);
    assert(T.Rule.Overruns==1 && std::abs(T.Rule.MaxMs-52)<1e-8);
    T.CostMs=.4;
    assert(T.Step(400,179) && T.Live[1]==4 && T.Rule.Overruns==2);
    T.Reject=2;
    assert(!T.Step(400,179) && T.Live[0]==1 && T.Rule.Failures==1);
    assert(T.Rule.Operations==5 && T.Rule.Overruns==3);
    T.Reject=1;
    assert(!T.Step(400,179) && T.Calls==1 && T.Live[0]==1);
    assert(!T.Step(550,179) && T.Live[0]==1);
    T.Reject=0;
    assert(T.Step(550,179) && T.Live[0]==0 && T.Rule.Operations==6);
}

static void Trips(int Hz, int Speed, double CostMs)
{
    Trial T;
    T.CostMs=CostMs;
    constexpr double Span=1200;
    double X=0;
    for(int I=0; I<4; ++I) assert(T.Step(X,Span));
    for(int Leg=0; Leg<40; ++Leg){
        const double End=Leg%2 ? 0 : Span;
        while(X!=End){
            // Include a 100 ms frame on entry, even at sprint speed.
            const double Left=std::abs(End-X);
            const double Travel=Speed*(Left>425 && Left<=450 ? .1 : 1./Hz);
            X=Left<=Travel ? End : X+(End==0 ? -Travel : Travel);
            assert(T.Step(X,Span-X));
            if(X<=180) assert(T.Live[0]==4 && T.Live[1]==0);
            if(Span-X<=180) assert(T.Live[1]==4 && T.Live[0]==0);
        }
        assert(T.Rule.Operations==4+(Leg+1)*8 && !T.Rule.Cancellations);
    }
}

int main()
{
    Interrupt();
    BudgetAndFailure();
    for(int Hz : {30,60,120})
        for(int Speed : {328,630})
            for(double Cost : {.1,.8}) Trips(Hz,Speed,Cost);
}
