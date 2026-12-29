#include "../Game/Yonderwood/Source/Yonderwood/SheepFollow.h"
#include <cassert>
#include <initializer_list>

int main()
{
    using namespace Farm;
    for(auto State:{Sheep::Grazing,Sheep::Lost})
    {
        assert(SheepOnWalk(State,375,false)==State);
        assert(SheepOnWalk(State,374,false)==Sheep::Following);
    }
    assert(SheepOnWalk(Sheep::Waiting,960,false)==Sheep::Waiting);
    assert(SheepOnWalk(Sheep::Waiting,959,false)==Sheep::Following);
    assert(SheepOnWalk(Sheep::Following,980,false)==Sheep::Following);
    assert(SheepOnWalk(Sheep::Following,981,false)==Sheep::Lost);
    assert(SheepOnWalk(Sheep::Following,981,true)==Sheep::Following);

    auto State=SheepOnRequest(Sheep::Following);
    assert(State==Sheep::Staying);
    for(double Gap:{0.,180.,380.,1200.,955.,120.})
    {
        State=SheepOnWalk(State,Gap,false);
        assert(State==Sheep::Staying);
        assert(SheepOnWalk(Sheep::Settled,Gap,true)==Sheep::Settled);
    }
    assert(SheepOnRequest(State)==Sheep::Following);
    for(auto Other:{Sheep::Settled,Sheep::Waiting,Sheep::Grazing,Sheep::Lost})
        assert(SheepOnRequest(Other)==Other);
}
