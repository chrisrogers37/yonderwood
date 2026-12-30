#pragma once
#include <initializer_list>

namespace Farm
{
// The pocket list is a view of the outing, never a second store of items.
enum class Pocket { Chamomile, Jar, Flowers, Harvest, Berries, Jam, Seeds, Lunch, Water, Turnips=9, GoldenBeets=10, None=11, Marigold=12, Yarrow=13 };
inline constexpr int HarvestType(Pocket Item)
{
    return Item==Pocket::Harvest?0:Item==Pocket::Turnips?1:Item==Pocket::GoldenBeets?2:-1;
}
inline constexpr bool IsHarvest(Pocket Item){return HarvestType(Item)>=0;}

struct PackList
{
    static constexpr int Capacity=int(Pocket::Yarrow);
    int Count=0;
    Pocket Items[Capacity]{};
    int Quantities[Capacity]{};
    void Add(Pocket Item,int Quantity)
    {
        if(Quantity<=0||Item==Pocket::None||Count>=Capacity)return;
        Items[Count]=Item;
        Quantities[Count++]=Quantity;
    }
    void AddHarvest(const int (&Produce)[3])
    {
        for(Pocket Item:{Pocket::Harvest,Pocket::Turnips,Pocket::GoldenBeets})
            Add(Item,Produce[HarvestType(Item)]);
    }
    int Find(Pocket Item)const
    {
        for(int I=0;I<Count;++I)if(Items[I]==Item)return I;
        return -1;
    }
};

struct HerbBundle
{
    bool Growing()const{return At==Place::Clearing;}
    bool Carrying()const{return At==Place::Satchel;}
    bool Placed()const{return At==Place::Rack;}
    bool Gather()
    {
        if(!Growing())return false;
        At=Place::Satchel;
        return true;
    }
    bool PlaceAtBench()
    {
        if(!Carrying())return false;
        At=Place::Rack;
        return true;
    }
    bool Notice()
    {
        if(!Placed()||Noticed)return false;
        Noticed=true;
        return true;
    }
    // One bundle per woodland patch per outing. Preserve the legacy empty item ID.
    bool Marigold=false, Yarrow=false;
    bool Noticed=false;
private:
    enum class Place { Clearing, Satchel, Rack };
    Place At=Place::Clearing;
};
}
