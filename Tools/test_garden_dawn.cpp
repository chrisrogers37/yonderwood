#include "../Game/Yonderwood/Source/Yonderwood/GardenDawn.h"
#include <cassert>

using namespace Farm;

static void SameGarden(const Garden& a, const Garden& b)
{
    for (int row = 0; row < Garden::Rows; ++row) {
        assert(a.Beds[row] == b.Beds[row]);
        assert(a.WetCount(row) == b.WetCount(row));
    }
    for (int i = 0; i < 3; ++i) assert(a.Produce[i] == b.Produce[i]);
    assert(a.LastHarvest == b.LastHarvest && a.Bunches == b.Bunches);
    assert(a.Shared == b.Shared && a.Recipe == b.Recipe && a.FirstIngredient == b.FirstIngredient);
    assert(a.Pours == b.Pours && a.WaterLeft() == b.WaterLeft() && a.Level() == b.Level());
    assert(a.Watered == b.Watered && a.Sown == b.Sown);
}

static Garden Evening()
{
    Garden plot;
    assert(plot.Fill() && !plot.Fill());
    assert(plot.Use(0) == Tending::Watered && plot.Use(1) == Tending::Watered);
    assert(plot.Use(2) == Tending::NeedsWater && plot.WaterLeft() == 0);
    assert(plot.Fill() && plot.Use(2) == Tending::Watered);
    plot.Advance(6., 7.);
    assert(plot.Use(0) == Tending::Picked && plot.AddOne(0));
    assert(plot.Use(1) == Tending::Picked);
    // Leave 1 bare and 2 ripe. Start the next crop in 0 and part of 3.
    assert(plot.Use(0) == Tending::Sown && plot.Use(0) == Tending::Watered);
    assert(plot.Fill() && plot.WetNext(3));
    return plot;
}

static void Compare(int mornings)
{
    Garden home = Evening(), nearby = home, neighbor;
    assert(neighbor.Fill() && neighbor.Use(4) == Tending::Watered);
    for (int day = 1; day <= mornings; ++day) {
        const int due = 111600 + (day - 1) * 86400;
        const int start = day == 1 ? 60120 : due - 86400;
        for (int s = start; s < due - 1; ++s) nearby.Advance(s / 3600., (s + 1) / 3600.);
        SameGarden(nearby, home);
        nearby.Advance((due - 1) / 3600., due / 3600.);
        Distant::ApplyGardenDawn(home, due);
        SameGarden(nearby, home);
        assert(neighbor.Beds[4] == (day == 1 ? Crop::Wet : Crop::Ripe));
        Distant::ApplyGardenDawn(neighbor, due);
        assert(neighbor.Beds[4] == Crop::Ripe && neighbor.Bunches == 0);
    }
    assert(home.Beds[0] == Crop::Ripe && home.Beds[1] == Crop::Bare && home.Beds[2] == Crop::Ripe);
    assert(home.Beds[3] == Crop::Dry && home.WetCount(3) == 1 && home.Beds[4] == Crop::Dry);
    assert(home.WaterLeft() == Garden::FullCan - 1 && home.Pours == Garden::Capacity);
    assert(home.Shared == 1 && home.Recipe == 1 && home.FirstIngredient == 0);
    assert(home.Bunches == 1 && home.Produce[1] == 1 && home.LastHarvest == 1);
    assert(home.Use(0) == Tending::Picked && home.Use(0) == Tending::Sown);
    assert(home.Bunches == 2 && home.Produce[0] == 1);
    assert(home.Use(3) == Tending::Watered && home.Use(0) == Tending::Watered);
    assert(home.WaterLeft() == 0 && home.Pours == 0);
}

int main()
{
    Compare(1);
    Compare(3);
}
