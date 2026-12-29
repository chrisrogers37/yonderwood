#include "../Game/Yonderwood/Source/Yonderwood/FamilyMemory.h"
#include "../Game/Yonderwood/Source/Yonderwood/Garden.h"
#include "../Game/Yonderwood/Source/Yonderwood/Lunch.h"
#include "../Game/Yonderwood/Source/Yonderwood/Supper.h"
#include <cassert>
#include <initializer_list>

// Compare every order of sharing, waiting, taking and restarting with the
// date of the first contribution, including actions that should do nothing.
static void Check(Farm::FamilyMemory memory,int steps,int day,int firstDay,int firstType,bool kept)
{
    const bool ready=firstDay>=0 && day>firstDay && !kept;
    assert(memory.Pending()==(firstDay==day));
    assert(memory.Ready()==ready);
    assert(memory.Kept()==kept);
    assert(memory.SeedType()==firstType);
    if(!steps)return;

    for(int type=0;type<3;++type){
        auto shared=memory;
        shared.RememberHarvest(type);
        Check(shared,steps-1,day,firstDay<0?day:firstDay,firstType<0?type:firstType,kept);
    }
    auto tomorrow=memory;
    tomorrow.Dawn();
    Check(tomorrow,steps-1,day+1,firstDay,firstType,kept);
    auto taken=memory;
    assert(taken.Take()==ready);
    Check(taken,steps-1,day,firstDay,firstType,kept||ready);
    memory={};
    Check(memory,steps-1,0,-1,-1,false);
}

int main()
{
    using namespace Farm;
    FamilyMemory empty;
    empty.RememberHarvest(-1);
    empty.RememberHarvest(3);
    Check(empty,8,0,-1,-1,false);

    for(bool contribute:{false,true}){
        FamilyMemory memory;
        Lunch lunch;
        Supper supper;
        Garden garden;
        assert(garden.Fill() && garden.Use(0)==Tending::Watered);
        garden.Advance(16.,31.);
        memory.Dawn();
        assert(garden.Use(0)==Tending::Picked);
        assert(garden.Use(0)==Tending::Sown);
        if(contribute && garden.AddToSoup())memory.RememberHarvest(garden.FirstIngredient);
        assert(memory.Pending()==contribute && !memory.Take());
        assert(supper.Join(true));
        supper.Advance(10.,garden.Shared>0);
        assert(supper.Finished() && supper.FromGarden()==contribute);

        // Lunch can leave the board before the packet appears and renew
        // every morning while the packet waits or stays in the pack.
        for(int day=0;day<100;day++){
            assert(lunch.Take() && lunch.Unwrap() && lunch.Eat());
            lunch.Dawn();
            memory.Dawn();
            assert(memory.SeedType()==(contribute?0:-1));
            assert(lunch.Ready() && lunch.Meals==day+1);
            assert(memory.Ready()==(contribute && day<=50));
            if(day==50)assert(memory.Take()==contribute);
            assert(memory.Kept()==(contribute && day>=50));
        }
        assert(!memory.Take() && lunch.Take());
    }
}
