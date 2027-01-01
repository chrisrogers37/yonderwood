#include "../Game/Yonderwood/Source/Yonderwood/VillageContacts.h"
#include "../Game/Yonderwood/Source/Yonderwood/VillageFoundation.h"
#include <cassert>
#include <cmath>

using namespace Farm::Village;
using Farm::Places::Frame;
using Farm::Places::Vec;

static void Near(double actual, double expected)
{
    assert(std::abs(actual - expected) < 1.e-7);
}

static void Same(Vec actual, Vec expected)
{
    Near(actual.X, expected.X);
    Near(actual.Y, expected.Y);
    Near(actual.Z, expected.Z);
}

// Trace each verge back from the eave. Both slopes must meet the same
// ridge endpoints, even when the world axes change places.
static void Seams(Frame frame, RoofPlan roof, Vec first, Vec last)
{
    for (int side : {-1, 1})
    {
        const Vec eave = roof.Eave(side), step = roof.Fall(side);
        for (int end : {-1, 1})
        {
            const double span = end * roof.HalfSpan();
            const Vec ridge{eave.X + span * roof.Along.X - roof.Rows * step.X,
                            eave.Y + span * roof.Along.Y - roof.Rows * step.Y,
                            eave.Z + span * roof.Along.Z - roof.Rows * step.Z};
            Same(frame.World(ridge), end < 0 ? first : last);
        }
    }
}

template<class Blocks>
static void Front(Frame frame, Opening door, int out, const Blocks& blocks)
{
    // Sample across the leaf. The wall closes the workshop or loading bay
    // while a strip out in front stays clear of props. Point probes only.
    for (int edge : {-1, 0, 1})
    {
        auto blocked = [&](double distance) {
            const Vec p = frame.World({door.Sill.X + edge * door.Width / 2,
                                       door.Sill.Y + out * distance, door.Sill.Z});
            for (const auto& local : blocks)
            {
                const auto b = WorldBlock(frame, local);
                if (std::abs(p.X - b.Center.X) <= b.Width / 2 &&
                    std::abs(p.Y - b.Center.Y) <= b.Depth / 2) return true;
            }
            return false;
        };
        assert(blocked(-10));
        assert(!blocked(90));
    }
}

static void MillExample(Frame frame, RoofPlan roof)
{
    Near(roof.HeightAt(MillUpper.Size.X / 2), MillUpper.Center.Z + MillUpper.Size.Z / 2);
    Near(MillBase.Center.Z + MillBase.Size.Z / 2, MillUpper.Center.Z - MillUpper.Size.Z / 2);
    Near(LoftDoor.Sill.Z - (MillDoor.Sill.Z + MillDoor.Height), 74);
    Near(551 - (LoftDoor.Sill.Z + LoftDoor.Height), 22); // central gable post
    for (int side : {-1, 1})
    {
        const double jamb = LoftDoor.Sill.X + side * (LoftDoor.Width / 2 + 7);
        assert(roof.HeightAt(std::abs(jamb - roof.Peak.X)) > LoftDoor.Sill.Z + LoftDoor.Height);
    }
    Front(frame, MillDoor, -1, MillBlocks());
    Front(frame, AnnexDoor, -1, MillBlocks());
}

int main()
{
    Seams(PotteryFrame, PotteryRoof, {-14964,-3011,-6}, {-13716,-3011,-6});
    Seams(PotteryFrame, DryingRoof, {-13957,-2958,-59}, {-13957,-2574,-59});
    Near(PotteryRoof.Eave(1).Z - (PotteryDoor.Sill.Z + PotteryDoor.Height), 59);
    Front(PotteryFrame, PotteryDoor, 1, PotteryBlocks());

    Seams(MillFrame, MillRoof, {-4430,1234,425}, {-4430,2146,425});
    Seams(MillFrame, AnnexRoof, {-5694,1660,85}, {-4926,1660,85});
    Near(AnnexRoof.Eave(-1).Z - (AnnexDoor.Sill.Z + AnnexDoor.Height), 24);
    MillExample(MillFrame, MillRoof);

    // Widening a leaf moves the surrounding trim without changing the solid.
    static_assert(AnnexDoor.EdgeX(-1,7)==-395 && AnnexDoor.EdgeX(1,7)==-285);
    constexpr Opening wider{AnnexDoor.Sill,116,AnnexDoor.Height};
    static_assert(wider.EdgeX(-1,7)==-405 && wider.EdgeX(1,7)==-275);
    static_assert(PotteryDoor.EdgeX(-1,10)==-252 && PotteryDoor.EdgeX(1,10)==-112);
    Front(MillFrame, wider, -1, MillBlocks());

    constexpr Frame turned{{400,800,50},90};
    constexpr auto trial = MillRoof.WithPitch(.65);
    MillExample(turned, trial);
    Seams(turned, trial, {466,1300,865}, {-446,1300,865});
    Same(turned.World(trial.Eave(-1)), {10,750,507.5});
    Same(turned.World(trial.Eave(1)), {10,1850,507.5});
    Same(turned.World(MillDoor.Sill), {422,1300,55});
    Same(turned.World(FergusContact), {710,1100,174});
    Same(turned.World(MillWall), {140,1800,221});
    Same(turned.World(Axle), {140,1990,221});
    Near(turned.Heading(90), 180);

    // Downhill edge at world X = -380. Only the buried core extends.
    const Wall seated = SeatedWall(MillBase, turned,
        [](double x, double) { return 50 + .10 * (x - 400); });
    const double center = turned.World(seated.Center).Z;
    Near(center - seated.Size.Z / 2, -32);
    Near(center + seated.Size.Z / 2, 350);
}
