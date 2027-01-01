#include "../Game/Yonderwood/Source/Yonderwood/VillageContacts.h"
#include <algorithm>
#include <cassert>
#include <cmath>

using namespace Farm::Village;
using Farm::Places::Frame;

// Ordered XY registrations from the two exteriors and wheel at 85920cc.
template<std::size_t N>
static void CheckWorld(Frame frame, const std::array<Footprint,N>& blocks,
                       const double (&expected)[N][4])
{
    for(std::size_t i=0; i<N; ++i){
        const auto b=WorldBlock(frame,blocks[i]);
        assert(b.Center.X==expected[i][0] && b.Center.Y==expected[i][1]);
        assert(std::abs(b.Width-expected[i][2])<1e-9 && b.Depth==expected[i][3]);
    }
}

// Valley::CanStand's solid test only. Water and terrain remain map-owned.
template<std::size_t N>
static bool Clear(const std::array<Footprint,N>& blocks, double x, double y, double radius=26)
{
    for(const auto& b:blocks){
        const double dx=std::max(0.,std::abs(x-b.Center.X)-b.Width/2);
        const double dy=std::max(0.,std::abs(y-b.Center.Y)-b.Depth/2);
        if(dx*dx+dy*dy<radius*radius)return false;
    }
    return true;
}

int main()
{
    const auto pottery=PotteryBlocks();
    const auto mill=MillBlocks();
    const auto wheel=WheelBlocks();
    CheckWorld(PotteryFrame,pottery,{
        {-14340,-3010,1200,680},{-13904,-2619,284,102},{-13923,-2530,210,86},
        {-13810,-2542,46,46},{-14984,-2477,98,110},{-14795,-2357,136,88},
        {-14795,-2593,131.92422067232386,35},{-14795,-2558,204.70466531078378,35},
        {-14795,-2523,237.91595154591883,35},{-14795,-2488,248,35},
        {-14795,-2453,237.91595154591883,35},{-14795,-2418,204.70466531078378,35},
        {-14795,-2383,131.92422067232386,35}});
    CheckWorld(MillFrame,mill,{
        {-4430,1690,1032,816},{-5290,1660,752,632},{-5503,1336,137,29},
        {-4161,1252,116,24},{-4106,1197,70,70},{-4028,1240,70,70}});
    CheckWorld(MillFrame,wheel,{
        {-3740,1560,124,466},{-3636,1560,45,205},{-3873,1560,148,120}});
    const auto turned=WorldBlock({{100,200,0},90},wheel.front());
    assert(std::abs(turned.Center.X+160)<1e-9 && turned.Center.Y==1390);
    assert(turned.Width==466 && turned.Depth==124);

    const auto diagonal=WorldBlock({{},-45},wheel.front());
    assert(std::abs(diagonal.Width-590/std::sqrt(2.))<1e-9);
    assert(std::abs(diagonal.Depth-diagonal.Width)<1e-9);

    // Resident registrations stay with PreparePotter and PrepareFergus.
    const std::array<Footprint,4> potter{{
        {{PotterYard.X,PotterYard.Y-34},46,44},{{PotterYard.X,PotterYard.Y-4},96,38},
        {{PotterYard.X,PotterYard.Y+29},68,36},{{PotterYard.X,PotterYard.Y+52},48,12}}};
    const std::array<Footprint,2> fergus{{
        {{FergusContact.X,FergusContact.Y-48},128,50},{FergusContact,60,46}}};
    assert(!Clear(potter,PotterYard.X,PotterYard.Y));
    assert(!Clear(fergus,FergusContact.X,FergusContact.Y));

    // Walk from the lane to each closed threshold, stopping at exact tangency.
    const auto approach=[](Opening door, int direction, int stop, const auto& walls, const auto& yard){
        const double x=door.Sill.X;
        assert(door.Width>52);
        for(double side:{-1.,1.}){
            const double edge=x+side*(door.Width/2-26);
            assert(Clear(walls,edge,stop) && Clear(yard,edge,stop));
            assert(!Clear(walls,edge,door.Sill.Y));
        }
        assert(!Clear(walls,x,door.Sill.Y));
        assert(!Clear(walls,x,stop-direction));
        for(int d=0; d<=450; ++d){
            const double y=stop+d*direction;
            assert(Clear(walls,x,y) && Clear(yard,x,y));
        }
    };
    approach(PotteryDoor,1,26,pottery,potter);
    approach(MillDoor,-1,-44,mill,fergus);
    approach(AnnexDoor,-1,18,mill,fergus);
    assert(LoftDoor.Sill.X==MillDoor.Sill.X && LoftDoor.Sill.Z>MillDoor.Sill.Z+MillDoor.Height);
    assert(Clear(pottery,Kiln.X+150,Kiln.Y));
    assert(!Clear(pottery,Kiln.X+149,Kiln.Y));

    // Unobstructed frontage to the resident targets within FirstWalk's aim reach.
    assert(Clear(potter,PotterYard.X,480) && 480-PotterYard.Y<253);
    assert(Clear(fergus,FergusContact.X,-500) && FergusContact.Y+500<295);
    for(int y=480; y>=PotterYard.Y; --y)assert(Clear(pottery,PotterYard.X,y));
    for(int y=-500; y<=FergusContact.Y; ++y)assert(Clear(mill,FergusContact.X,y));

    // The wheel sweep clears the wall. Its shaft blocks the gap at the axle.
    assert(wheel[0].Depth/2>=230 && wheel[0].Width/2>=54.2);
    assert(Axle.X-wheel[0].Width/2-MillWall.X==128);
    assert(Clear(mill,1072,100) && Clear(wheel,1072,100));
    assert(!Clear(wheel,1072,Axle.Y));
    assert(!Clear(wheel,Axle.X,Axle.Y+230));
    assert(Clear(wheel,Axle.X,Axle.Y+259));
}
