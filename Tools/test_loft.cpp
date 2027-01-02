#include "../Game/Yonderwood/Source/Yonderwood/LoftMotion.h"
#include <cassert>
#include <cmath>
using Farm::LoftMotion;

int main()
{
    // The shutter is on the left at yaw 120. A missed Use from the new
    // window must not select the hatch, even inside the old exit area.
    const auto FacingHatch=[](double X,double Y,double Yaw,double Pitch){
        const double dx=-265.-X,dy=-2650.-Y,dz=395.-515.;
        const double a=Yaw*std::acos(-1.)/180.,b=Pitch*std::acos(-1.)/180.;
        const double dot=(dx*std::cos(a)+dy*std::sin(a))*std::cos(b)+dz*std::sin(b);
        return LoftMotion::AtHatch(Y,dot/std::hypot(dx,dy,dz));
    };
    assert(!FacingHatch(-82,-2650,120,-16));
    assert(!FacingHatch(-82,-2650,90,-16));
    assert(!FacingHatch(-104,-2748,-88,-19));
    assert(FacingHatch(-126,-2720,153,-38));
    assert(FacingHatch(-199,-2795,114,-37));
    assert(!LoftMotion::AtHatch(-2860.,1.));
    assert(LoftMotion::AtHatch(-2859.,1.));
    LoftMotion M;
    assert(!M.Active());
    for(bool Up : {true,false}){
        M.Begin(12.,Up);
        assert(M.Active());
        double Previous=Up?0.:1.;
        int Contact=0;
        for(int I=0;I<=280;++I){
            const double Now=12.+.01*I;
            const double U=M.Path(Now);
            assert(U>=0.&&U<=1.&& (Up?U>=Previous:U<=Previous));
            Previous=U;
            const auto F=M.Sample(Now);
            assert(F.Height>=0.&&F.Height<=1.);
            // At the crossing the head has to pass through the open hatch,
            // below the eaves and clear of the floorboards.
            const double Z=193.+322.*F.Height;
            if(Z>330&&Z<354)assert(F.Approach==1.&&F.Across==0.);
            assert(Z<412.+148.*F.Across);
            for(double Landing : {-207.,-104.,-26.}){
                const double X=-355.+F.Across*(Landing+355.);
                const double Eye=LoftMotion::ClearEye(X,Z);
                const double Gap=617.-std::abs(X+82.)*269./374.-Eye;
                assert(Gap/std::hypot(1.,269./374.)>24.);
            }
            for(int Hand=0;Hand<2;++Hand){
                auto G=M.Hand(Now,Hand);
                assert(G.Grip>=0.&&G.Grip<=G.Reach&&G.Reach<=1.);
                if(G.Grip>.98)Contact|=1<<G.Rung;
            }
        }
        assert(Contact==((1<<6)|(1<<8)|(1<<10)|(1<<11)));
        assert(M.Finished(14.81));
        assert(!M.Finished(14.79));
        const auto Paused=M.Sample(13.);
        const auto Later=M.Sample(13.1);
        assert(Paused.Height!=Later.Height);
        assert(Paused.Height==M.Sample(13.).Height);
        assert(M.Hand(14.81,0).Reach==0.);
    }
    // At the far edge of the exit area the crossing is longest. Check
    // every frame on the way down, including the approach to the ladder.
    M.Begin(0.,false);
    for(double X : {-208.,-104.,-30.,-25.}){
        for(double Y : {-2859.99,-2850.,-2600.}){
            double LastX=X,LastY=Y,LastZ=LoftMotion::ClearEye(X,515.);
            for(int I=1;I<=84;++I){
                const auto F=M.Sample(I/30.);
                const double Px=-338.-17.*F.Approach+(X+355.)*F.Across;
                const double Py=-2765.+103.*F.Approach+(Y+2662.)*F.Across;
                const double Pz=LoftMotion::ClearEye(Px,193.+322.*F.Height);
                assert(std::hypot(Px-LastX,Py-LastY,Pz-LastZ)<16.);
                LastX=Px; LastY=Py; LastZ=Pz;
            }
        }
    }
    M={};
    assert(!M.Active()&&!M.Finished(45.));
}
