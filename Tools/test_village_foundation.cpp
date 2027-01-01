#include "../Game/Yonderwood/Source/Yonderwood/VillageFoundation.h"
#include <cassert>
#include <cmath>

using namespace Farm::Village;

static void Level(Wall wall, Farm::Places::Frame frame)
{
    const Wall seated=SeatedWall(wall,frame,[&](double,double){return frame.Origin.Z;});
    assert(seated.Center.Z==wall.Center.Z && seated.Size.Z==wall.Size.Z);
}

int main()
{
    Level(PotteryWall,PotteryFrame);
    Level(MillBase,MillFrame);
    Level(AnnexWall,MillFrame);

    // Non-cell multiples put the downhill corner beyond both last full steps.
    constexpr Wall test{{3,8,15},{50,66,50}};
    constexpr Farm::Places::Frame turn{{100,200,70},90};
    auto slope=[](double x,double y){return 70+(x-100)*.5-(y-200);};
    const Wall seated=SeatedWall(test,turn,slope);
    assert(seated.Center.X==3 && seated.Center.Y==8 && seated.Size.X==50 && seated.Size.Y==66);
    assert(seated.Center.Z+seated.Size.Z*.5==40);
    // Local (28,41) rotates to (59,228) and lies 48.5 cm below the origin.
    assert(std::abs(seated.Center.Z-seated.Size.Z*.5+52.5)<1.e-9);

    // A dip midway along an edge can be lower than all four corners.
    const Wall dip=SeatedWall(MillBase,MillFrame,[](double x,double y){
        return MillFrame.Origin.Z-std::fmax(0.,70.-std::hypot(x+4430,y-1300));
    });
    assert(dip.Center.Z-dip.Size.Z*.5==-74);
    assert(dip.Center.Z+dip.Size.Z*.5==300);
}
