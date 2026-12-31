#include "../Game/Yonderwood/Source/Yonderwood/BlanketFold.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <initializer_list>

using Farm::BlanketFold;

static void CheckSupports(const BlanketFold& Fold)
{
    for(double Side:{-1.,1.}){
        const auto At=Fold.Drape(Side*BlanketFold::SupportX,BlanketFold::SupportY);
        assert(At.Drop==0.&&At.Dx==0.&&At.Dy==0.);
    }
}

// Compare the slopes used to light the curved mesh with its actual shape.
static void CheckNormals(const BlanketFold& Fold)
{
    constexpr double H=.0001;
    for(double X:{-28.,-17.,0.,12.,25.})for(double Y:{-19.,-8.,6.,19.}){
        const auto At=Fold.Drape(X,Y);
        const double Dx=(Fold.Drape(X+H,Y).Drop-Fold.Drape(X-H,Y).Drop)/(2.*H);
        const double Dy=(Fold.Drape(X,Y+H).Drop-Fold.Drape(X,Y-H).Drop)/(2.*H);
        assert(std::abs(Dx-At.Dx)<1.e-7&&std::abs(Dy-At.Dy)<1.e-7);
    }
}

int main()
{
    BlanketFold Fold;
    assert(Fold.Reach(.85)==0.&&Fold.Reach(.47)==1.);
    for(int I=1;I<=85;++I){
        const double T=.85-I*.01;
        const double Step=Fold.Reach(T)-Fold.Reach(T+.01);
        assert(Step>=0.&&Step<.042);
    }
    constexpr double Dt=.01;
    assert(Fold.Drape(0.,18.).Drop==0.);
    double Peak=0.,Previous=0.;
    for(int I=0;I<=47;++I){
        Fold.Advance(Dt,.47-I*Dt,0.,false);
        CheckSupports(Fold);
        CheckNormals(Fold);
        const double Sag=Fold.Drape(0.,18.).Drop*Fold.Scale;
        assert(std::abs(Sag-Previous)<.2);
        Peak=std::max(Peak,Sag);
        Previous=Sag;
    }
    // The unsupported centre lags behind the lift, then recovers a little.
    assert(Previous>1.6&&Previous<2.65&&Peak>Previous+.25);
    assert(!Fold.Advance(Dt,0.,0.,false));
    assert(std::abs(Fold.Drape(0.,Fold.SupportY).Drop*Fold.Scale-1.909)<1.e-6);
    const double Rest=Previous;
    double Low=Rest,High=Rest;
    for(int I=1;I<=200;++I){
        Fold.Advance(Dt,0.,I*1.89,true);
        CheckSupports(Fold);
        CheckNormals(Fold);
        const double Sag=Fold.Drape(0.,18.).Drop*Fold.Scale;
        assert(std::abs(Sag-Previous)<.1&&std::abs(Sag-Rest)<.65);
        Low=std::min(Sag,Low);
        High=std::max(Sag,High);
        Previous=Sag;
        // Pausing freezes the walk and the draped surface together.
        const auto Before=Fold;
        assert(!Fold.Advance(0.,.4,0.,false));
        assert(Fold.Bob==Before.Bob&&Fold.Sway==Before.Sway&&Fold.Draw==Before.Draw);
        assert(Fold.Drape(0.,18.).Drop==Before.Drape(0.,18.).Drop);
    }
    assert(High-Low>.45);
    for(int I=0;I<100;++I)Fold.Advance(Dt,0.,378.,false);
    assert(Fold.Bob==0.&&Fold.Sway==0.&&Fold.Drape(0.,18.).Drop*Fold.Scale==Rest);
    assert(!Fold.Advance(Dt,0.,378.,false));
}
