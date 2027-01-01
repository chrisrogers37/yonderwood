#pragma once

namespace Farm::Bend
{
// One scheduler per pair of visible owner bindings. The caller keeps the
// bindings stable while any part is live and ticks once per game frame.
class Approach
{
public:
    static constexpr double EnterCm=425, ExitCm=550, NearCm=180, BudgetMs=.65;
    static constexpr int Parts=4;
    double LastMs=0, MaxMs=0;
    int Overruns=0, Cancellations=0, Operations=0, Failures=0;

    int Count(int Owner) const { return Live[Owner]; }
    bool Wanted(int Owner) const { return Want[Owner]; }

    // Apply must either complete a single unit or leave it unchanged on
    // failure. It runs synchronously, so the last unit can exceed budget.
    template<class Clock,class Apply>
    bool Tick(double FirstCm,double SecondCm,bool Paused,Clock NowSeconds,Apply ApplyPart)
    {
        LastMs=0;
        if(Paused) return true;
        const double Start=NowSeconds();
        const double Deadline=Start+BudgetMs/1000;
        Update(0,FirstCm);
        Update(1,SecondCm);

        const int Nearest=FirstCm<=SecondCm ? 0 : 1;
        for(int Unit=0; Unit<2; ++Unit){
            int Owner=Next(Nearest);
            if(Owner<0) break;
            const bool Acquire=Want[Owner];
            // Only the live prefix is retained. Reversals grow or shrink
            // that same prefix without queuing requests from earlier frames.
            const int Part=Live[Owner]-(Acquire ? 0 : 1);
            const bool Ok=ApplyPart(Owner,Part,Acquire);
            const double End=NowSeconds();
            LastMs=(End-Start)*1000;
            if(LastMs>MaxMs) MaxMs=LastMs;
            if(End>Deadline) ++Overruns;
            if(!Ok){
                ++Failures;
                return false;
            }
            Live[Owner]+=Acquire ? 1 : -1;
            ++Operations;
            if(!Acquire || End>=Deadline) break;
        }
        return true;
    }

private:
    int Live[2]{};
    bool Want[2]{};

    void Update(int Owner,double Distance)
    {
        const bool Before=Want[Owner];
        if(Distance<=EnterCm) Want[Owner]=true;
        else if(Distance>=ExitCm) Want[Owner]=false;
        if(Before!=Want[Owner] && Live[Owner]!=(Before ? Parts : 0))
            ++Cancellations;
    }

    int Next(int Nearest) const
    {
        const int Farther=1-Nearest;
        if(Want[Nearest] && Live[Nearest]<Parts) return Nearest;
        if(Want[Farther] && Live[Farther]<Parts) return Farther;
        if(!Want[Farther] && Live[Farther]) return Farther;
        if(!Want[Nearest] && Live[Nearest]) return Nearest;
        return -1;
    }
};
}
