#include "../Game/Yonderwood/Source/Yonderwood/Supper.h"
#include <cassert>
#include <initializer_list>

int main()
{
    Farm::Supper meal;
    assert(!meal.Join(false) && !meal.Served());
    assert(meal.Join(true) && !meal.Join(true));
    meal.Advance(.3,true);
    assert(meal.Seated && !meal.Served());
    meal.Stand();
    assert(!meal.Join(true));
    meal.Advance(1.,true);
    assert(!meal.Seated && meal.Blend==0 && !meal.Served());

    for(bool vegetables : {false,true}){
        meal={};
        assert(meal.Join(true));
        for(int i=0;i<60;i++)meal.Advance(1./60.,vegetables);
        assert(meal.Seated && meal.Blend==1 && meal.Served() && meal.FromGarden()==vegetables);
        auto elapsed=meal.Elapsed;
        meal.Advance(0,!vegetables);
        assert(elapsed==meal.Elapsed);
        meal.Stand();
        assert(meal.Finished());
        for(int i=0;i<100;i++){
            meal.Advance(.8,!vegetables);
            assert(meal.Join(true));
            meal.Advance(60.,!vegetables);
            assert(meal.Finished() && meal.FromGarden()==vegetables);
            meal.Stand();
        }
    }
    meal={};
    assert(meal.Join(true));
    meal.Advance(9.,true);
    assert(meal.Finished() && meal.FromGarden() && meal.Seated);
    meal={};
    assert(!meal.Seated && !meal.Served() && !meal.Finished() && meal.Blend==0);
}
