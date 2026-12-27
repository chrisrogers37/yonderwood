// Exercise the same rules as the game without a renderer.
#include "../Game/Yonderwood/Source/Yonderwood/Garden.h"
#include <cassert>

int main()
{
    using namespace Farm;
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
            assert(trial.Use(row)==Tending::Watered);
        }
        trial.Advance(7+24*i,31+24*i);
        for(int row=0;row<Garden::Rows;++row)assert(trial.Use(row)==Tending::Picked);
        assert(trial.Bunches==Garden::Rows && trial.Pours==0);
        assert(trial.AddToSoup() && trial.Shared==(i+1)*Garden::Rows);
        for(int row=0;row<Garden::Rows;++row)assert(trial.Use(row)==Tending::Sown);
        assert(trial.Sown==trial.Watered && trial.Sown==trial.Shared);
    }
}
