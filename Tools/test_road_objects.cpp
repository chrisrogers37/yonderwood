#include "../Game/Yonderwood/Source/Yonderwood/RoadObjects.h"
#include <cassert>

int main()
{
    using namespace Farm;
    RoadObjects Road;
    assert(!Road.Use(Aim::Stone) && !Road.Use(Aim::Fergus) && !Road.Use(Aim::Potter));
    assert(Road.Last==Aim::None && Road.Gesture==10);
    struct Test { Aim Item; double Duration; double RoadObjects::* Age; };
    for(const Test& T : { Test{Aim::Rustle,3.4,&RoadObjects::MouseAge},
                           Test{Aim::Chimes,3.8,&RoadObjects::ChimeAge},
                           Test{Aim::Scales,3.2,&RoadObjects::ScaleAge},
                           Test{Aim::Well,4.3,&RoadObjects::WellAge},
                           Test{Aim::Boat,5.6,&RoadObjects::BoatAge} }){
        assert(IsRoadObject(T.Item) && !IsFarmObject(T.Item));
        assert(Road.Use(T.Item) && Road.*T.Age==0 && Road.Last==T.Item);
        Road.Advance(.4);
        Road.Advance(-1);
        Road.Advance(0);
        assert(Road.*T.Age==.4 && !Road.Use(T.Item) && !Road.Use(Aim::Well));
        Road.Advance(T.Duration-.401);
        assert(!Road.CanUse(T.Item));
        Road.Advance(.002);
        assert(Road.CanUse(T.Item));
    }
    Road.Advance(15);
    assert(Road.BoatAge==10 && Road.WellAge==10 && Road.Use(Aim::Well));
    Road.Advance(.95);
    assert(Road.Use(Aim::Boat) && Road.WellAge==.95 && !Road.Use(Aim::Well));
    Road=RoadObjects{};
    assert(Road.Last==Aim::None && Road.Gesture==10 && Road.CanUse(Aim::Boat));
}
