#include "../Game/Yonderwood/Source/Yonderwood/CanopyDistance.h"
#include "../Game/Yonderwood/Source/Yonderwood/BreezeResponse.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

using namespace Farm::Canopy;

static void CheckTravel()
{
    assert(Growth(-1)==0. && Growth(Levels+1)==1.);
    assert(DetailLevel(650.,0)==Levels && DetailLevel(1450.,Levels)==0);
    assert(DetailLevel(1050.,0)==Levels/2);
    assert(DetailLevel(std::numeric_limits<double>::quiet_NaN(),Levels)==0);
    int Level=0, Changes=0;
    for(int Trip=0;Trip<20;++Trip)
    {
        // About one sprint frame at 30 Hz. Even at the steepest point
        // of the fade, a spray should grow or shrink by at most one step.
        for(int Direction : {-1,1})
        {
            for(int I=0;I<=50;++I)
            {
                const int Distance=1050+Trip+Direction*(I-25)*21;
                const int Next=DetailLevel(Distance,Level);
                assert(Next>=0 && Next<=Levels);
                assert(Next==Level || Next==Level-Direction);
                assert(DetailLevel(Distance,Next)==Next);
                if(Next!=Level)
                {
                    ++Changes;
                    assert((Growth(Next)-Growth(Level))*Direction<0.);
                }
                Level=Next;
            }
            assert(Level==(Direction<0 ? Levels : 0));
        }
    }
    assert(Changes==40*Levels);

    // Find each inward transition, then reverse 4 cm. The same view
    // should preserve either level within the hysteresis band.
    int D=1450;
    for(int Lower=0;Lower<Levels;++Lower)
    {
        while(D>650 && DetailLevel(D,Lower)==Lower) --D;
        assert(DetailLevel(D,Lower)==Lower+1);
        assert(DetailLevel(D+4,Lower+1)==Lower+1);
        assert(DetailLevel(D+4,Lower)==Lower);
    }
    // Teleport in and out. Do not replay missed intermediate geometry.
    assert(DetailLevel(0.,0)==Levels);
    for(int Far=1500;Far<=100000;Far+=100)
        assert(DetailLevel(Far,Levels)==0 && DetailLevel(Far,0)==0);
    std::printf("20 round trips, %d level changes, %d stable boundaries\n",Changes,Levels);
}

// ShowValleyBreeze sets this world vector. M_Leaves multiplies by vertex alpha.
static std::array<double,3> Offset(const Farm::BreezeResponse::Wind& Air,double Weight)
{
    return {Air.X*Weight,Air.Y*Weight,-.055*Air.Bend*Weight};
}

int main()
{
    CheckTravel();
    assert(TipWeight(0.,1.)==0. && TipWeight(.8,1.)==.8);
    assert(TipWeight(2.,2.)==1. && TipWeight(-1.,1.)==0. && TipWeight(1.,-1.)==0.);
    assert(TipWeight(.8,.5)>0. && TipWeight(.8,.5)<.4);
    const std::array<double,3> Still{};
    double Peak=0.;
    for(int I=0;I<1800;++I)
    {
        const double Time=I/30.;
        const auto Air=Farm::BreezeResponse::Read(Farm::ValleyAir::Sample(Time));
        assert(Offset(Air,TipWeight(.8,0.))==Still);
        const auto Tip=Offset(Air,TipWeight(.8,1.));
        const auto Paused=Farm::BreezeResponse::Read(Farm::ValleyAir::Sample(Time));
        assert(Tip==Offset(Paused,TipWeight(.8,1.)));
        Peak=std::max(Peak,std::hypot(Tip[0],Tip[1],Tip[2]));
    }
    assert(Peak>0. && Peak<12.);
    std::printf("1800 wind samples, fixed mount, peak tip %.3f cm at flexibility 0.8\n",Peak);
}
