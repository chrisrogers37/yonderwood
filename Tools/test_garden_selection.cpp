#include "../Game/Yonderwood/Source/Yonderwood/GardenSelection.h"
#include <cassert>
#include <cstdio>

using namespace Farm;

// A second hide (even of the same section) fails. So does a restore that
// misses the previous selection or arrives after a new hide.
struct Meshes
{
    int row=-1,section=-1,writes=0;
    void operator()(int r,int s,bool visible)
    {
        assert(r>=0 && r<Garden::Rows && s>=0 && s<2*Garden::Columns);
        if(visible){
            assert(row==r && section==s);
            row=section=-1;
        }else{
            assert(row==-1 && section==-1);
            row=r;
            section=s;
        }
        ++writes;
    }
};

static void everyRoot()
{
    Garden plot;
    for(auto& bed:plot.Beds)bed=Crop::Ripe;
    GardenSelection selection;
    Meshes meshes;
    selection.Update(plot,{},meshes);
    assert(meshes.writes==0);
    for(int r=0;r<Garden::Rows;++r){
        for(int s=0;s<2*Garden::Columns;++s){
            HandAction action;
            assert(action.Start(Handling::Harvest,r,s));
            selection.Update(plot,action,meshes);
            const int expected=2*(r*2*Garden::Columns+s)+1;
            assert(meshes.row==r && meshes.section==s && meshes.writes==expected);
            assert(!action.Advance(.1,false));
            selection.Update(plot,action,meshes);
            selection.Update(plot,action,meshes);
            assert(meshes.writes==expected);
        }
    }
    selection.Update(plot,{},meshes);
    assert(meshes.row==-1 && meshes.writes==4*Garden::Rows*Garden::Columns);
}

static void lifecycle()
{
    Garden plot;
    GardenSelection selection;
    Meshes meshes;
    HandAction action;
    auto update=[&](int writes,bool hidden){
        selection.Update(plot,action,meshes);
        assert(meshes.writes==writes);
        assert(meshes.row==(hidden?2:-1) && meshes.section==(hidden?11:-1));
    };
    plot.Beds[2]=Crop::Ripe;
    assert(action.Start(Handling::Harvest,2,11));
    update(1,true);
    assert(!action.Advance(.1,true)); // Interrupted before contact.
    update(2,false);
    assert(action.Start(Handling::Harvest,2,11));
    update(3,true);
    plot.Advance(6,31);
    action={}; // Clock jump clears the gesture.
    update(4,false);
    assert(action.Start(Handling::Harvest,2,11));
    update(5,true);
    assert(action.Advance(action.Contact(),false));
    assert(plot.Use(2)==Tending::Picked);
    update(6,false); // The gesture is still active but the row is bare.
    assert(!action.Advance(.1,true));
    update(6,false);
    assert(plot.Use(2)==Tending::Sown);
    assert(plot.Fill() && plot.WetNext(2));
    plot.Advance(31,55);
    update(6,false);
    assert(plot.WetCount(2)==1 && plot.Beds[2]==Crop::Dry);
    assert(plot.Use(2)==Tending::Watered);
    update(6,false);
    plot.Advance(55,79);
    assert(plot.Beds[2]==Crop::Ripe);
    update(6,false);
    assert(action.Start(Handling::Harvest,2,11));
    update(7,true);
    selection.Restore(meshes);
    selection.Restore(meshes);
    assert(meshes.row==-1 && meshes.writes==8);
    meshes={}; // Replace the meshes during the same gesture.
    update(1,true);
    plot={};
    action={};
    update(2,false); // Restart keeps the meshes and selection tracker.
    plot.Beds[2]=Crop::Ripe;
    update(2,false);
    assert(action.Start(Handling::Harvest,2,11));
    update(3,true);
    action.Destination=-2;
    update(4,false);
    action.Destination=-1;
    update(4,false);
    action.Destination=2*Garden::Columns;
    update(4,false);
    action={Handling::Harvest,-1,0};
    update(4,false);
    action.Index=Garden::Rows;
    update(4,false);
    action={Handling::Set,2,11};
    update(4,false);
}

int main()
{
    everyRoot();
    lifecycle();
    std::printf("%d roots checked, %zu bytes per GardenSelection\n",
        Garden::Rows*2*Garden::Columns,sizeof(GardenSelection));
}
