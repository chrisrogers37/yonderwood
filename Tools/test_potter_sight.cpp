#include "../Game/Yonderwood/Source/Yonderwood/PotterSight.h"
#include <cassert>

using Farm::PotterView;
using Point=Farm::ResidentSight::Point;
using Result=Farm::ResidentSight::Result;

int main()
{
    const Point Yard{-14350,-2380,-560};
    // The approach crosses the wheel. Neither crouch nor the edge of
    // recognition should make the low clay register as a tall wall.
    for(double Height:{106.,171.}){
        for(int Distance=100;Distance<=590;++Distance){
            const auto View=PotterView(Yard,{Yard.X,Yard.Y+Distance,Yard.Z+Height});
            assert(View.State==Result::Clear && View.Distance==Distance);
            assert(View.Target.Y==Distance && View.Target.Z==Height);
        }
    }

    // The workshop starts 305 cm behind the wheel. Distinguish facing
    // away from a real wall hit. The second endpoint is inside the house.
    assert(PotterView(Yard,{-14350,-2684,-389}).State==Result::OutsideCone);
    assert(PotterView(Yard,{-14350,-2696,-389}).State==Result::Blocked);
    // Forward geometry control at clay height, not a playable eye height.
    assert(PotterView(Yard,{-14350,-2340,-480}).State==Result::Blocked);
    assert(PotterView(Yard,{-14350,-2340,-460}).State==Result::Clear);
    assert(PotterView(Yard,{-14350,-2340,-510}).State==Result::Blocked);

    // Another town, with the same workshop rotated to face (3,4).
    const Point Other{300,400,80};
    auto Rotated=[&](Point Eye){return PotterView(Other,Eye,3,4);};
    const auto Approach=Rotated({420,560,251});
    assert(Approach.State==Result::Clear && Approach.Distance==200);
    assert(Approach.Target.X==120 && Approach.Target.Y==160);
    assert(Rotated({108,144,251}).State==Result::Blocked);
    assert(Rotated({324,432,160}).State==Result::Blocked);
    assert(Rotated({324,432,180}).State==Result::Clear);
}
