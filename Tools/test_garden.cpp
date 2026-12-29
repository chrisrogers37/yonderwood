// Exercise the same rules as the game without a renderer.
#include "../Game/Yonderwood/Source/Yonderwood/Garden.h"
#include <cassert>

static void interruptedWatering()
{
    using namespace Farm;
    Garden g;
    assert(!g.WetNext(0) && g.WaterLeft()==0 && g.Level()==0);
    assert(g.Fill());
    for(int step=1;step<=14;++step){
        int row=(step-1)%3;
        assert(g.WetNext(row));
        assert(g.WetCount(row)==(step+2)/3 && g.Beds[row]==Crop::Dry);
        assert(g.WaterLeft()==14-step && g.Level()==(14-step)/14.);
        assert(g.Pours==(20-step)/7 && !g.Watered);
    }
    assert(!g.WetNext(0) && g.WetCount(0)==5);
    g.Advance(6,31);
    assert(g.Beds[0]==Crop::Dry && g.WetCount(0)==5);
    assert(g.Fill() && g.WetNext(0) && g.WaterLeft()==13);
    assert(g.Fill() && g.WaterLeft()==14 && !g.Fill());
    assert(g.WetNext(0) && !g.WetNext(0));
    assert(g.WetCount(0)==7 && g.Watered==1 && g.WaterLeft()==13);
    assert(g.Use(1)==Tending::Watered && g.WaterLeft()==11);
    assert(g.Use(3)==Tending::Watered && g.WaterLeft()==4);
    assert(g.Use(4)==Tending::NeedsWater && g.WaterLeft()==4 && !g.WetCount(4));
    g.Advance(31,55);
    assert(g.Beds[2]==Crop::Dry && g.WetCount(2)==4);
    assert(!g.WetNext(0) && g.Use(0)==Tending::Picked);
    assert(!g.WetCount(0) && !g.WetNext(0) && g.WaterLeft()==4);
    assert(g.Use(0)==Tending::Sown && !g.WetCount(0));
    assert(g.Bunches==1 && g.Produce[0]==1);
}

static void soupChoices()
{
    using namespace Farm;
    Garden g;
    auto pick=[&](int row){
        g.Beds[row]=Crop::Ripe;
        assert(g.Use(row)==Tending::Picked);
    };
    pick(0);
    pick(3);
    pick(5);
    // Cancelling, empty choices and invalid indices all leave the harvest intact.
    assert(!g.AddOne(-2) && !g.AddOne(-1) && !g.AddOne(3) && !g.AddOne(1));
    assert(g.Bunches==3 && g.LastHarvest==5 && g.Shared==0);
    assert(g.Produce[0]==2 && !g.Produce[1] && g.Produce[2]==1);
    assert(!g.Recipe && g.FirstIngredient==-1);
    assert(g.AddOne(0) && g.Bunches==2 && g.Produce[0]==1 && g.LastHarvest==5);
    assert(g.Recipe==1 && g.FirstIngredient==0 && g.Shared==1);
    assert(g.AddOne(0) && !g.AddOne(0) && g.Recipe==1 && g.Shared==2);
    assert(g.AddOne(2) && g.Recipe==5 && g.FirstIngredient==0);
    assert(!g.Bunches && g.LastHarvest==-1 && !g.AddToSoup());
    pick(1);
    assert(g.AddToSoup() && g.Recipe==7 && g.FirstIngredient==0 && g.Shared==4);

    g=Garden{};
    pick(3);
    pick(2);
    assert(g.AddOne(2) && g.Recipe==4 && g.FirstIngredient==2);
    assert(g.LastHarvest>=0 && g.LastHarvest%3==0 && g.Bunches==1);
    pick(4);
    assert(g.AddToSoup() && g.FirstIngredient==2 && g.Recipe==7 && g.Shared==3);
    assert(!g.AddOne(2) && !g.AddToSoup() && g.LastHarvest==-1);

    for(int mask=1;mask<=7;++mask){
        g=Garden{};
        for(int type=2;type>=0;--type)if(mask&(1<<type))pick(type);
        int count=g.Bunches;
        assert(g.AddToSoup() && g.Shared==count && !g.Bunches);
        assert(g.Recipe==mask && g.FirstIngredient==((mask&1)?0:(mask&2)?1:2));
        assert(!g.AddToSoup() && g.LastHarvest==-1);
    }
}

int main()
{
    using namespace Farm;
    interruptedWatering();
    soupChoices();
    Garden g;
    assert(g.Use(0)==Tending::NeedsWater);
    assert(!g.AddToSoup());
    assert(g.Fill());
    assert(!g.Fill());
    assert(g.Use(0)==Tending::Watered);
    assert(g.Use(0)==Tending::AlreadyWet && g.Pours==1);
    g.Advance(16,24);
    assert(g.Beds[0]==Crop::Wet);
    g.Advance(24,30.9999);
    assert(g.Beds[0]==Crop::Wet);
    g.Advance(30.9999,31);
    assert(g.Beds[0]==Crop::Ripe && g.Beds[1]==Crop::Dry);
    assert(g.Use(0)==Tending::Picked);
    assert(g.Use(0)==Tending::Sown && g.Bunches==1 && g.LastHarvest==0);
    g.Advance(31,55);
    assert(g.Beds[0]==Crop::Dry && g.Bunches==1);
    assert(g.Use(0)==Tending::Watered);
    g.Advance(55,55);
    assert(g.Beds[0]==Crop::Wet && g.Pours==0);
    assert(g.Use(1)==Tending::NeedsWater);
    g.Advance(55,102);
    assert(g.Beds[0]==Crop::Ripe);
    assert(g.Use(0)==Tending::Picked && g.Bunches==2);
    assert(g.AddToSoup() && g.Bunches==0 && g.Shared==2);
    assert(!g.AddToSoup() && g.Shared==2 && g.LastHarvest==-1);
    assert(g.Fill() && g.Use(1)==Tending::Watered);
    assert(g.Fill() && g.Pours==Garden::Capacity);
    g.Advance(102,103);
    assert(g.Beds[0]==Crop::Bare && g.Beds[1]==Crop::Ripe);
    Garden trial;
    for(int i=0;i<100;i++){
        for(int row=0;row<Garden::Rows;++row){
            if(!trial.Pours)assert(trial.Fill());
            for(int section=0;section<Garden::Columns;++section)
                assert(trial.WetNext(row));
            assert(!trial.WetNext(row) && trial.WetCount(row)==7);
        }
        trial.Advance(7+24*i,31+24*i);
        for(int row=0;row<Garden::Rows;++row)assert(trial.Use(row)==Tending::Picked);
        assert(trial.Bunches==Garden::Rows && trial.Pours==0);
        assert(trial.Produce[0]==3 && trial.Produce[1]==3 && trial.Produce[2]==2);
        assert(trial.LastHarvest==7);
        assert(trial.AddToSoup() && trial.Shared==(i+1)*Garden::Rows);
        for(int quantity:trial.Produce)assert(!quantity);
        assert(!trial.AddToSoup() && trial.LastHarvest==-1);
        for(int row=0;row<Garden::Rows;++row)assert(trial.Use(row)==Tending::Sown);
        assert(trial.Sown==trial.Watered && trial.Sown==trial.Shared);
    }
}
