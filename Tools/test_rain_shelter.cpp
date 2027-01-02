#include "../Game/Yonderwood/Source/Yonderwood/RainShelter.h"
#include <cassert>

using namespace Farm;
using RainShelter::Exposure;
using RainShelter::Covered;

static void FarmRoofs()
{
    // Look out from the barn loft, pass the west door and clear its overhang.
    assert(Exposure(942,-1210,440)==0);
    assert(Exposure(622,-1210,174)==0);
    assert(Exposure(553,-1210,174)==0);
    assert(Exposure(552,-1210,174)==1);
    assert(Exposure(340,-1210,174)==1);
    assert(Exposure(942,-792,337)==0);
    assert(Exposure(942,-792,345)==1);
    assert(Exposure(942,-791,174)==1);
    assert(Exposure(942,-1210,624)==1);
    // A slanted streak can graze a roof even with its center outside.
    assert(Covered(545,-1210,174,8));
    assert(!Covered(545,-1210,174,7));
    assert(Covered(942,-792,345,5));
    assert(!Covered(942,-792,345,3));
    assert(Exposure(640,-1880,190)==0); // barn lean-to
    assert(Exposure(550,-1880,190)==1);
    assert(Exposure(80,-3670,185)==0); // sleeping wing
    assert(Exposure(-220,-3670,185)==1);
    assert(Exposure(-350,-3218,600)==0); // dormer
    assert(Exposure(-350,-3020,600)==1);
    // The eight tiles reach x=-229, or -218 at the staggered courses.
    // Probe above the main roof, which still shelters the loft below.
    assert(Exposure(-405,-3218,600)==0);
    assert(Exposure(-406,-3218,600)==1);
    assert(Exposure(-219,-3196,600)==0);
    assert(Exposure(-217,-3196,600)==1);
    assert(Covered(-214,-3196,600,4));
    assert(!Covered(-214,-3196,600,3));
    assert(Exposure(-170,-3218,630)==1);
    assert(Exposure(-170,-3218,560)==0);
    assert(Exposure(-350,-3300,575)==0);
    assert(Exposure(-350,-3300,577)==1);
    assert(Exposure(-412,-2984,185)==0);
    assert(Exposure(-578,-2984,185)==0); // porch
    assert(Exposure(-640,-2984,185)==1);
    assert(Exposure(-578,-2750,185)==1);
    assert(Exposure(330,-2800,185)==0); // kitchen eave
    assert(Exposure(370,-2800,185)==1);
}

static void VillageRoofs()
{
    using namespace Village;
    auto exposed=[](Places::Frame frame,Places::Vec local){
        auto p=frame.World(local);
        return Exposure(p.X,p.Y,p.Z);
    };
    assert(exposed(MillFrame,{500,-22,175})==0);
    assert(exposed(MillFrame,{500,-95,175})==1);
    assert(exposed(MillFrame,{-340,39,175})==0);
    assert(exposed(MillFrame,{-340,-20,175})==1);
    assert(exposed(MillFrame,{-340,760,175})==1);
    assert(exposed(MillFrame,Axle)==1);
    assert(exposed(PotteryFrame,PotteryDoor.Sill)==0);
    assert(exposed(PotteryFrame,PotterYard)==1);
    assert(exposed(PotteryFrame,{383,85,180})==0);
    assert(Exposure(-3740,1560,1000)==1);

    // Relocate the same mill. Even with rotated eaves the test is local.
    const Places::Frame rotated{{5000,150,17},37};
    const RainShelter::Building other[]={{rotated,RainShelter::Mill}};
    auto eave=MillRoof.Eave(1);
    const auto roofs=RainShelter::Nearby(rotated.Origin.X,rotated.Origin.Y,4100,other);
    assert(roofs.Count==1);
    const auto sill=rotated.World(MillDoor.Sill);
    assert(roofs.Exposure(sill.X,sill.Y,sill.Z)==0);
    assert(roofs.Covered(sill.X,sill.Y,sill.Z,12));
    const auto old=MillFrame.World(MillDoor.Sill);
    const auto original=RainShelter::Nearby(old.X,old.Y,4100,other);
    assert(original.Count==0);
    assert(original.Exposure(old.X,old.Y,old.Z)==1);
    assert(!original.Covered(old.X,old.Y,old.Z,12));
    const auto p=rotated.World({eave.X+4,eave.Y,eave.Z-10});
    assert(!roofs.Covered(p.X,p.Y,p.Z,0));
    assert(roofs.Covered(p.X,p.Y,p.Z,5));
    const auto high=rotated.World({eave.X-1,eave.Y,eave.Z+10});
    assert(!roofs.Covered(high.X,high.Y,high.Z,0));
}

static void CandidateBounds()
{
    using RainShelter::Nearby;
    assert(Nearby(942,-1210,4100).Count==2);
    assert(Nearby(-5344,-1016,4100).Count==1);
    assert(Nearby(-14340,-2670,4100).Count==1);
    assert(Nearby(5000,8000,4100).Count==0);
    const auto all=Nearby(0,0,20000);
    assert(all.Count==4);
    // Compare the culled field to all buildings along a moving route.
    for(int x=-15500;x<=5500;x+=250){
        const auto local=Nearby(x,-1300,4100);
        for(int dx=-4000;dx<=4000;dx+=250)
            for(int dy=-3000;dy<=3000;dy+=375){
                if(dx*dx+dy*dy>4000*4000)continue;
                const double px=x+dx,py=-1300+dy;
                assert(local.Covered(px,py,-450,45)==all.Covered(px,py,-450,45));
            }
    }

    // Contact at exactly 41 m. Rebuild on the first frame of a step or jump.
    assert(Nearby(5442,-1210,4100).Count==0);
    const auto edge=Nearby(5441,-1210,4100);
    assert(edge.Count==1);
    assert(edge.Covered(1349,-1210,180,8));
    assert(!edge.Covered(1349,-1210,180,7));
    const auto before=Nearby(552,-1210,4100);
    const auto after=Nearby(553,-1210,4100);
    assert(before.Exposure(552,-1210,180)==1);
    assert(after.Exposure(553,-1210,180)==0);
    assert(after.Exposure(552,-1210,180)==1);
    assert(Nearby(553,-1210,0).Count==1);
    assert(Nearby(552,-1210,0).Count==0);
}

int main()
{
    FarmRoofs();
    VillageRoofs();
    CandidateBounds();
}
