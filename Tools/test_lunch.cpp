#include "../Game/Yonderwood/Source/Yonderwood/Lunch.h"
#include <cassert>

int main()
{
    using namespace Farm;
    Lunch meal;
    assert(meal.Ready()&&!meal.Unwrap()&&!meal.Eat());
    assert(meal.Take()&&!meal.Take()&&!meal.Eat());
    meal.Dawn();
    assert(meal.Packed()&&!meal.Ready()&&!meal.Take());
    assert(meal.Unwrap()&&!meal.Unwrap()&&!meal.Take());
    meal.Stow();
    assert(meal.Packed()&&meal.Meals==0);
    assert(meal.Unwrap()&&meal.Eat()&&!meal.Eat());
    meal.Stow();
    assert(!meal.Packed()&&!meal.Ready()&&!meal.Unwrap()&&meal.Meals==1);
    for(int day=0;day<100;day++)
    {
        meal.Dawn();
        assert(meal.Take());
        meal.Stow();
        assert(meal.Unwrap());
        meal.Dawn();
        assert(meal.Open()&&meal.Eat());
        meal.Advance(1.);
        assert(meal.Eating()&&!meal.Eat()&&!meal.Unwrap());
        meal.Advance(4.);
        assert(!meal.Eating()&&!meal.Take()&&!meal.Packed()&&meal.Meals==day+2);
    }
    meal.Dawn();
    assert(meal.Take()&&meal.Unwrap()&&meal.Eat());
    meal.Dawn();
    assert(meal.Ready()&&!meal.Eating()&&meal.Meals==102);
    meal=Lunch{};
    assert(meal.Meals==0&&meal.Ready());
}
