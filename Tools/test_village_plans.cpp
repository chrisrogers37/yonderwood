#include "../Game/Yonderwood/Source/Yonderwood/VillagePlans.h"
#include <cassert>
#include <cmath>

using namespace Farm::Village;
using Farm::Places::Frame;
using Farm::Places::Vec;

static void Same(Vec a, Vec b)
{
    assert(std::abs(a.X-b.X) < 1e-8);
    assert(std::abs(a.Y-b.Y) < 1e-8);
    assert(std::abs(a.Z-b.Z) < 1e-8);
}

static void CheckRoof(RoofPlan roof, double seat, double halfSpan, Vec positiveEave)
{
    assert(roof.HalfSpan() == halfSpan);
    Same(roof.Eave(1), positiveEave);
    assert(std::abs(roof.HeightAt(roof.SeatRun)-seat) < 1e-8);
    const auto changed = roof.WithPitch(.8);
    assert(std::abs(changed.Pitch()-.8) < 1e-8);
    assert(std::abs(changed.HeightAt(roof.SeatRun)-seat) < 1e-8);
    assert(changed.Peak.Z != roof.Peak.Z);
    Same(changed.WithPitch(roof.Pitch()).Peak, roof.Peak);
    for (int side = -1; side <= 1; side += 2)
    {
        const Vec before = roof.Eave(side);
        const double overhang = roof.Rows * roof.CourseRun() - roof.SeatRun;
        Same(changed.Eave(side), {before.X,before.Y,seat - .8 * overhang});
        const Vec step = changed.Fall(side);
        Same(step, {side * roof.Step.X,side * roof.Step.Y,-.8 * roof.CourseRun()});
    }
}

int main()
{
    Same(PotteryFrame.World(PotterYard), {-14350,-2380,-560});
    Same(PotteryFrame.World(Kiln), {-14795,-2488,-560});
    Same(PotteryFrame.World(PotteryDoor.Sill), {-14522,-2671,-557});
    Same(MillFrame.World(MillDoor.Sill), {-4430,1278,-360});
    Same(MillFrame.World(LoftDoor.Sill), {-4430,1279,-51});
    Same(MillFrame.World(AnnexDoor.Sill), {-5270,1339,-360});
    Same(MillFrame.World(FergusContact), {-4630,990,-241});
    Same(MillFrame.World(MillWall), {-3930,1560,-194});
    Same(MillFrame.World(Axle), {-3740,1560,-194});

    const Frame pottery{PotteryFrame.Origin,90}, mill{MillFrame.Origin,90};
    Same(pottery.World(PotterYard), {-14630,-2680,-560});
    Same(mill.World(Axle), {-5190,2490,-194});
    Same(pottery.Local(pottery.World(PotteryDoor.Sill)), PotteryDoor.Sill);
    Same(mill.Local(mill.World(FergusContact)), FergusContact);

    CheckRoof(PotteryRoof,325.8,624,{0,59,274});
    CheckRoof(DryingRoof,292,192,{593,-96,291});
    CheckRoof(MillRoof,490,456,{1050,390,460});
    CheckRoof(AnnexRoof,270,384,{-380,720,234});
    static_assert(PotteryRoof.WithPitch(.5).Step.Z == -10);
    static_assert(MillRoof.WithPitch(.5).Peak.Z == 740);
}
