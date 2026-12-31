#include "../Game/Yonderwood/Source/Yonderwood/Satchel.h"
#include "../Game/Yonderwood/Source/Yonderwood/Garden.h"
#include <cassert>

using namespace Farm;
int main()
{
    HerbBundle Plant;
    assert(Plant.Growing()&&!Plant.Carrying()&&!Plant.Placed());
    assert(!Plant.Notice()&&!Plant.PlaceAtBench());
    assert(Plant.Gather()&&!Plant.Gather()&&!Plant.Growing());
    assert(Plant.Carrying()&&!Plant.Placed()&&!Plant.Notice());
    PackList Bag;
    Bag.Add(Pocket::Jar,0);
    Bag.Add(Pocket::Chamomile,Plant.Carrying());
    Bag.Add(Pocket::Harvest,4);
    assert(Bag.Count==2&&Bag.Items[0]==Pocket::Chamomile);
    assert(Bag.Find(Pocket::Harvest)==1&&Bag.Quantities[1]==4);
    assert(Bag.Find(Pocket::Jar)==-1&&Bag.Find(Pocket::None)==-1);
    assert(Plant.PlaceAtBench()&&!Plant.PlaceAtBench()&&!Plant.Gather());
    assert(Plant.Placed()&&!Plant.Carrying()&&!Plant.Growing());
    assert(Plant.Notice()&&!Plant.Notice()&&Plant.Noticed);
    Plant=HerbBundle{};
    assert(Plant.Growing()&&!Plant.Noticed);
    static_assert(int(Pocket::Harvest)==3&&int(Pocket::Turnips)==9&&int(Pocket::GoldenBeets)==10);
    static_assert(PackList::Capacity==13);
    for(int I=0;I<=int(Pocket::Yarrow);++I){
        const int Type=I==3?0:I==9?1:I==10?2:-1;
        assert(HarvestType(Pocket(I))==Type&&IsHarvest(Pocket(I))==(Type>=0));
    }
    Garden Plot;
    Plot.Fill();
    assert(Plot.WaterLeft()==14);
    Plot.WetNext(0);
    PackList Mixed;
    Mixed.AddHarvest(Plot.Produce);
    assert(Mixed.Count==0);
    for(int Row:{0,1,2,4,5,7}){
        Plot.Beds[Row]=Crop::Ripe;
        assert(Plot.Use(Row)==Tending::Picked);
    }
    Mixed.AddHarvest(Plot.Produce);
    Mixed.Add(Pocket::Water,Plot.WaterLeft());
    assert(Mixed.Count==4);
    assert(Mixed.Items[0]==Pocket::Harvest&&Mixed.Quantities[0]==1);
    assert(Mixed.Items[1]==Pocket::Turnips&&Mixed.Quantities[1]==3);
    assert(Mixed.Items[2]==Pocket::GoldenBeets&&Mixed.Quantities[2]==2);
    assert(Mixed.Items[3]==Pocket::Water&&Mixed.Quantities[3]==13);
    assert(Plot.AddToSoup());
    PackList After;
    After.AddHarvest(Plot.Produce);
    assert(After.Count==0);
    After.AddHarvest({0,0,2});
    assert(After.Count==1&&After.Items[0]==Pocket::GoldenBeets&&After.Quantities[0]==2);
    constexpr Pocket All[]={Pocket::Chamomile,Pocket::Jar,Pocket::Flowers,Pocket::Harvest,
        Pocket::Berries,Pocket::Jam,Pocket::Seeds,Pocket::Lunch,Pocket::Water,Pocket::Turnips,
        Pocket::GoldenBeets,Pocket::Marigold,Pocket::Yarrow};
    static_assert(sizeof(All)/sizeof(All[0])==PackList::Capacity);
    PackList Full;
    Full.Add(Pocket::None,1);
    assert(Full.Count==0);
    for(Pocket Item:All){
        assert(Item!=Pocket::None&&Full.Find(Item)==-1);
        Full.Add(Item,1);
    }
    assert(Full.Count==PackList::Capacity);
    Full.Add(Pocket::Water,2);
    assert(Full.Count==PackList::Capacity&&Full.Find(Pocket::None)==-1);
    for(int I=0;I<Full.Count;++I)assert(Full.Find(All[I])==I&&Full.Quantities[I]==1);
}
