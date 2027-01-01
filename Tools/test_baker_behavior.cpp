#include "../Game/Yonderwood/Source/Yonderwood/BakerBehavior.h"
#include "../Game/Yonderwood/Source/Yonderwood/BakerSight.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using Point=Farm::ResidentSight::Point;
using Result=Farm::ResidentSight::Result;
using Arrival=Farm::ResidentVisit::Arrival;
using Farm::BakerView;

int main()
{
    constexpr Point Spot{-13128,300,-408};
    for(double Height:{-389.,-454.}){
        for(double Side:{-1.,1.}){
            const auto Post=BakerView(Spot,{-13280,300+Side*245,Height});
            assert(Post.State==Result::Blocked && Post.Blocker==(Side>0?1:2));
            assert(BakerView(Spot,{-13328,300+Side*155,Height}).State==Result::Clear);

            // A translated counter facing (0.6,0.8), with the same local rays.
            const Point Other{430,-200,87};
            auto Rotated=[&](double Forward,double Right){
                const Point Eye{Other.X+.6*Forward-.8*Right,Other.Y+.8*Forward+.6*Right,
                                Other.Z+Height-Spot.Z};
                return BakerView(Other,Eye,.6,.8);
            };
            assert(Rotated(152,-Side*245).Blocker==Post.Blocker);
            assert(Rotated(200,-Side*155).State==Result::Clear);
        }
    }
    assert(BakerView(Spot,{-13286,275,-520}).Blocker==0);
    const auto Here=BakerView(Spot,{-13286,275,-389});
    const auto Rear=BakerView(Spot,{-13127,46,-389});
    const auto Far=BakerView(Spot,{-7300,-610,-389});
    const auto Hidden=BakerView(Spot,{-13280,545,-389});
    assert(Here.State==Result::Clear && Rear.State==Result::OutsideCone);

    for(int Hz:{30,60,120}){
        Farm::BakerBehavior Baker;
        int Ticks=0,Starts=0;
        auto Step=[&](int N,const auto& Sight){
            for(int I=0;I<N;++I){
                Starts+=Baker.Advance(1./Hz,Sight)!=Arrival::None;
                ++Ticks;
            }
            assert(std::abs(Baker.Work-double(Ticks)/Hz)<1.e-10);
        };
        Step(Hz,Far);
        Step(Hz,Hidden);
        assert(Starts==0 && Baker.Pose().Look==0);
        Step(Hz,Here);
        assert(Starts==1 && Baker.Pose().Look==1 && Baker.Pose().Dip==0);
        const double Peak=Baker.Work;
        assert(Baker.Advance(0,Far)==Arrival::None);
        assert(Baker.Work==Peak && Baker.Pose().Look==1);
        Step(1,Hidden);
        assert(!Baker.Pose().Tracking && Baker.Pose().Target.Y==Here.Target.Y);
        Step(Hz,Hidden);
        assert(Baker.Pose().Look==0);
        Step(2*Hz,Here);
        Step(1,Rear);
        Step(Hz,Here);
        Step(1,Far);
        Step(Hz,Here);
        assert(Starts==1);
        Step(Hz,Far);
        Step(Hz*13/15,Here);
        assert(Starts==2 && Baker.Pose().Dip>.99);
        Step(Hz,Far);
        assert(Baker.Pose().Look==0);
        Baker={};
        Ticks=0;
        assert(Baker.Work==0 && Baker.Pose().Look==0);
        Step(Hz*13/15,Here);
        assert(Starts==3 && Baker.Pose().Dip==0);
    }
}
