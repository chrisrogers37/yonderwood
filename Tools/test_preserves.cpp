#include "../Game/Yonderwood/Source/Yonderwood/Preserves.h"
#include "../Game/Yonderwood/Source/Yonderwood/Lunch.h"
#include <cassert>

static void CheckFresh(const Farm::Preserves& jam)
{
    assert(jam.Ripe() && jam.CanPick() && !jam.Holding());
    assert(!jam.Waiting() && !jam.Ready() && !jam.Packed() && !jam.OnBread());
}

int main()
{
    Farm::Preserves jam;
    Farm::Lunch lunch;
    CheckFresh(jam);
    assert(!jam.LeaveFruit() && !jam.TakeJar() && !jam.EatJam());
    jam.FinishMeal();
    CheckFresh(jam);

    assert(jam.Pick() && !jam.Pick() && !jam.Ripe() && !jam.CanPick());
    auto sameDay=jam;
    assert(sameDay.LeaveFruit() && !sameDay.CanPick() && !sameDay.Pick());
    assert(!sameDay.Ripe() && !sameDay.Holding() && sameDay.Waiting());
    sameDay.Dawn();
    auto packed=sameDay;
    assert(sameDay.Pick() && !sameDay.LeaveFruit() && sameDay.Ready());
    assert(packed.TakeJar() && packed.Pick() && !packed.LeaveFruit() && packed.Packed());

    // Carry the first basket long enough for the patch to ripen again.
    for(int day=0;day<30;++day)jam.Dawn();
    assert(jam.Ripe() && jam.Holding() && !jam.CanPick() && !jam.Pick());
    assert(jam.LeaveFruit() && !jam.LeaveFruit() && jam.CanPick());
    assert(jam.Waiting() && !jam.Ready() && !jam.TakeJar() && !jam.EatJam());
    assert(jam.Pick() && !jam.LeaveFruit() && jam.Holding() && jam.Waiting());
    jam.Dawn();
    assert(!jam.Waiting() && jam.Ready() && !jam.LeaveFruit() && jam.Holding());

    // Ordinary lunches leave the ready jar and the second basket alone.
    for(int day=0;day<30;++day)
    {
        assert(lunch.Take() && lunch.Unwrap() && lunch.Eat());
        assert(!jam.EatJam() && !jam.OnBread());
        lunch.Advance(Farm::Lunch::Duration);
        jam.FinishMeal();
        lunch.Dawn();
        jam.Dawn();
        assert(jam.Ready() && jam.Holding() && !jam.CanPick());
    }

    // Jar first. Rewrap and miss a morning before committing to lunch.
    assert(jam.TakeJar() && !jam.TakeJar() && !jam.Ready() && !jam.LeaveFruit());
    assert(lunch.Take() && lunch.Unwrap() && jam.OnBread());
    lunch.Stow();
    jam.FinishMeal();
    lunch.Dawn();
    jam.Dawn();
    assert(jam.Packed() && jam.Holding() && !jam.LeaveFruit());
    assert(lunch.Unwrap() && lunch.Eat() && jam.EatJam());
    assert(!jam.EatJam() && !jam.Packed() && jam.OnBread() && !jam.LeaveFruit());
    lunch.Advance(Farm::Lunch::Duration);
    jam.FinishMeal();
    jam.FinishMeal();
    assert(!jam.OnBread() && !jam.EatJam() && jam.Holding());

    // Second batch, lunch first. Dawn ends the committed meal.
    assert(jam.LeaveFruit() && jam.Waiting() && !jam.Holding());
    lunch.Dawn();
    jam.Dawn();
    assert(lunch.Take() && jam.TakeJar() && lunch.Unwrap());
    assert(lunch.Eat() && jam.EatJam() && jam.OnBread());
    lunch.Dawn();
    jam.Dawn();
    CheckFresh(jam);
    assert(lunch.Take() && lunch.Unwrap() && lunch.Eat() && !jam.EatJam());

    assert(jam.Pick() && jam.LeaveFruit());
    jam={};
    CheckFresh(jam);
}
