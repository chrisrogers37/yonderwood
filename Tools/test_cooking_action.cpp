#include "../Game/Yonderwood/Source/Yonderwood/CookingAction.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using namespace Farm;

static void CommitAndInterrupt()
{
    Garden plot;
    FamilyMemory memory;
    CookingAction stir;
    stir.Advance(.08);
    assert(!stir.Active() && stir.Remaining()==0 && stir.Elapsed()==2.4);
    assert(!stir.Start(plot,memory,3));

    // Two bunches of type 2 plus two of type 0, picked last from row 5.
    for(int row:{0,3,2,5}){
        plot.Beds[row]=Crop::Ripe;
        assert(plot.Use(row)==Tending::Picked);
    }
    for(int pick:{-1,1,4})assert(!stir.Start(plot,memory,pick));
    assert(!stir.Active() && !stir.Mask() && !stir.Prior());
    assert(plot.Bunches==4 && plot.Shared==0 && memory.SeedType()==-1);

    assert(stir.Start(plot,memory,2));
    assert(stir.Active() && stir.Remaining()==2.4 && stir.Elapsed()==0);
    assert(stir.Mask()==4 && stir.Prior()==0 && plot.Recipe==4);
    assert(plot.Produce[2]==1 && plot.LastHarvest==5 && plot.Bunches==3);
    assert(memory.Pending() && memory.SeedType()==2);

    stir.Advance(1.5);
    assert(stir.BrothTurn()==0); // Turn samples the age before each step.
    stir.Advance(.05);
    const double turn=stir.BrothTurn(), left=stir.Remaining();
    assert(std::abs(turn-.14)<1e-12);
    stir.Advance(0);
    for(int pick:{2,0,3})assert(!stir.Start(plot,memory,pick));
    assert(stir.Remaining()==left && stir.BrothTurn()==turn);
    assert(stir.Mask()==4 && stir.Prior()==0 && plot.Shared==1);

    stir.Cancel();
    stir.Advance(.08);
    assert(!stir.Active() && stir.Remaining()==0 && stir.BrothTurn()==turn);
    assert(plot.Shared==1 && plot.Recipe==4 && memory.Pending());
    assert(stir.Start(plot,memory,3));
    assert(stir.Elapsed()==0 && stir.BrothTurn()==turn);
    assert(stir.Mask()==5 && stir.Prior()==4 && plot.Recipe==5);
    assert(!plot.Bunches && plot.Shared==4 && plot.LastHarvest==-1);
    assert(!plot.Produce[0] && !plot.Produce[2] && plot.FirstIngredient==2);

    stir.Cancel();
    memory.Dawn();
    assert(!stir.Active() && stir.BrothTurn()==turn && plot.Shared==4);
    assert(memory.Ready() && memory.SeedType()==2);
    stir={};
    assert(!stir.Active() && !stir.Mask() && !stir.Prior() && stir.BrothTurn()==0);
}

static void Completion()
{
    CookingAction stir;
    Garden plot;
    FamilyMemory memory;
    plot.Produce[1]=plot.Bunches=2;
    assert(stir.Start(plot,memory,1));
    stir.Advance(stir.Remaining());
    assert(!stir.Active() && stir.Remaining()==0 && plot.Shared==1);
    assert(stir.Start(plot,memory,3));
    assert(stir.Mask()==2 && stir.Prior()==2);
    stir.Advance(1.5);
    stir.Advance(1.); // The final step contributes its full delta, even past zero.
    stir.Advance(1.);
    assert(!stir.Active() && stir.Remaining()==0 && stir.Elapsed()==2.4);
    assert(stir.BrothTurn()==2.8 && plot.Shared==2 && memory.SeedType()==1);
}

// Post-interaction observations from the original float Tick inputs.
// The mixed sequence includes skipped frames capped by Tick at 80 ms.
static void Trace(int hz,int frames,int firstStroke,int lastStroke,int lastLean,double turn)
{
    CookingAction stir;
    Garden plot;
    FamilyMemory memory;
    plot.Produce[0]=plot.Bunches=1;
    assert(stir.Start(plot,memory,0));
    constexpr float mixed[]={1.f/120,1.f/30,.08f,1.f/60};
    for(int frame=1;frame<=frames;++frame){
        stir.Advance(hz?1.f/hz:mixed[(frame-1)%4]);
        const double age=CookingAction::StrokeTime(stir.Elapsed());
        assert((age>.71 && age<2.39)==(frame>=firstStroke && frame<=lastStroke));
        assert((stir.Remaining()>.46)==(frame<=lastLean));
        assert(stir.Active()==(frame<frames));
    }
    assert(std::abs(stir.BrothTurn()-turn)<1e-10);
    assert(plot.Shared==1 && plot.Bunches==0 && memory.Pending());
}

int main()
{
    CommitAndInterrupt();
    Completion();
    Trace(30,72,22,71,58,2.239998558602008);
    Trace(60,144,43,143,116,2.239999999900642);
    Trace(120,288,86,286,232,2.239999999975163);
    Trace(0,71,22,69,56,2.241003577232628);
}
