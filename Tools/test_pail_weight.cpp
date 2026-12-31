#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include "../Game/Yonderwood/Source/Yonderwood/PailWeight.h"
#include <cassert>
#include <cmath>

using Farm::BucketMotion;
using Farm::PailWeight;

static void Same(PailWeight A,PailWeight B)
{
    assert(std::abs(A.Swing-B.Swing)<1e-10&&std::abs(A.Side-B.Side)<1e-10);
    assert(std::abs(A.Bob-B.Bob)<1e-10&&std::abs(A.Load-B.Load)<1e-10);
    assert(std::abs(A.Rise-B.Rise)<1e-10);
}

int main()
{
    for(int i=0;i<1000;++i){
        const double Travel=3.5*i,Step=.0325*Travel;
        Same(PailWeight::At(0.,Travel,true,0.,0.,0.,0.),
             {std::sin(Step),std::cos(Step),std::sin(2.*Step-.6),0.,0.});
    }
    const auto Heavy=PailWeight::At(0.,0.,true,0.,1.,0.,0.);
    assert(Heavy.Swing<0.&&Heavy.Side>0.&&Heavy.Load==2.1);
    Same(PailWeight::At(1.,75.,false,0.,1.,0.,0.),{0.,0.,0.,2.1,0.});

    Same(PailWeight::At(1.,75.,true,-.1,1.1,1.1,1.1),{});
    Same(PailWeight::At(1.,75.,true,1.1,-.1,-.1,-.1),{});
    Same(PailWeight::At(1.,75.,true,1.,.5,0.,1.),{0.,0.,0.,1.05,9.});

    for(bool Full:{false,true}){
        BucketMotion Motion;
        Motion.Pickup(0.);
        auto Sample=[&](double T){
            const auto F=Motion.At(T,Full);
            return PailWeight::At(T,T*328.,true,F.Lift,F.Water,F.Ground,F.Settle);
        };
        assert(Sample(.44).Rise==(Full?7.:11.));
        auto Check=[&](){
            PailWeight Reference[61];
            for(int Hz:{30,60,120})for(int i=0;i<=2*Hz;++i){
                const double T=double(i)/Hz;
                const auto F=Motion.At(T,Full);
                const auto W=Sample(T);
                Same(W,Sample(T)); // repeated paused frame
                if(Hz==30)Reference[i]=W;
                else if(i%(Hz/30)==0)Same(W,Reference[i/(Hz/30)]);
                const double Limit=(1.-F.Lift)*(1.-F.Ground)*(1.-.42*F.Water);
                assert(std::hypot(W.Swing,W.Side)<=Limit+1e-12&&std::abs(W.Bob)<=Limit);
                assert(W.Load>=0.&&W.Load<=2.1&&W.Rise>=0.&&W.Rise<=11.);
                if(F.Ground==1.)Same(W,{});
                if(Motion.Kind!=BucketMotion::Action::Tip&&Motion.Kind!=BucketMotion::Action::Draw)
                    assert(F.Water==double(Full));
            }
        };
        Check();
        Motion.Return(0.,Full,0);
        Check();
        if(Full)Motion.Pour(0.,1,0);
        else Motion.Draw(0.);
        Check();
    }
}
