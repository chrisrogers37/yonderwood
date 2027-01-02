#include "../Game/Yonderwood/Source/Yonderwood/WindowWind.h"
#include "../Game/Yonderwood/Source/Yonderwood/ValleyAir.h"
#include "../Game/Yonderwood/Source/Yonderwood/HomesteadSound.h"
#include <cassert>
#include <limits>

using namespace Farm;
using WindowWind::Levels;
using WindowWind::Draft;

int main()
{
    constexpr double Bad=std::numeric_limits<double>::quiet_NaN();
    constexpr double Shut=.19/Draft;
    const auto IsSheltered=[&](WindowWind::Mix M){
        assert(M.Wind==Shut&&M.DayBirds==.19);
    };
    assert(Levels(Bad,1.,0.,true,true).Wind==.52);
    assert(Levels(2.,2.,0.,true,true).Wind==1.);
    assert(Levels(-1.,1.,0.,true,true).Wind==.52);
    IsSheltered(Levels(1.,-1.,0.,true,true));
    IsSheltered(Levels(1.,Bad,0.,true,true));
    IsSheltered(Levels(1.,1.,Bad,true,true));
    IsSheltered(Levels(1.,1.,-1.,true,true));
    assert(Levels(1.,1.,195.,true,true).Wind==1.);
    IsSheltered(Levels(1.,1.,280.,true,true));
    assert(std::abs(Levels(1.,1.,216.25,true,true).Wind-(Shut+(1.-Shut)*.84375))<1e-12);
    assert(std::abs(Levels(1.,.5,237.5,true,true).DayBirds-.3925)<1e-12);

    // Register either the loft or the bedroom as the local opening. Each
    // listener hears only the nearby one, even with both shutters wide.
    struct Point { double X,Y,Z; };
    const Point Windows[]={{-82,-2544,485},{83,-3890,160}};
    const Point Eyes[]={{-82,-2650,515},{114,-3744,186}};
    const auto Range=[](Point A,Point B){
        return std::hypot(A.X-B.X,A.Y-B.Y,A.Z-B.Z);
    };
    for(int I=0;I<=18000;++I){
        const double G=ValleyAir::Sample(I/30.).Gust;
        const auto Out=Levels(G,Bad,Bad,false,false);
        const double Wind=.52+.48*G;
        assert(std::abs(Out.Wind*Draft-Wind)<1e-12&&Out.DayBirds==1.);
        assert(Out.Wind==Levels(G,1.,0.,false,true).Wind);
        IsSheltered(Levels(G,1.,325.,true,true));
        IsSheltered(Levels(G,1.,150.,true,false));
        for(int Site=0;Site<2;++Site){
            const double NearCm=Range(Eyes[Site],Windows[Site]);
            IsSheltered(Levels(G,1.,Range(Eyes[Site],Windows[1-Site]),true,true));
            const auto Open=Levels(G,1.,NearCm,true,true);
            assert(std::abs(Open.Wind-Wind)<1e-12&&Open.DayBirds==1.);
            assert(Open.Wind<=1.&&Open.Wind>7.*Shut);
            IsSheltered(Levels(G,0.,NearCm,true,true));
            const auto A=Levels(G,.25,NearCm,true,true),B=Levels(G,.5,NearCm,true,true);
            assert(A.Wind<B.Wind&&A.DayBirds<B.DayBirds);
        }
    }

    // Hold a real contact across repeated paused presentations. A muted
    // contact is consumed, never started on unmute. Reset allows a new outing.
    HomesteadSound Sound;
    LoftMotion Loft;
    BucketMotion Bucket;
    HomesteadSound::Frame F={46.7,Loft,Bucket,46.7,false,false,0.,0.};
    const double LoftCm=Range(Eyes[0],Windows[0]);
    const auto Wind=[&](){return Levels(ValleyAir::Sample(F.Now).Gust,1.,LoftCm,true,true).Wind;};
    const double Open=Wind();
    assert(std::abs(Open-.99565)<.00001);
    for(int Run=0;Run<2;++Run){
        Sound={};
        F.Now=F.ShutterStart=46.7;
        F.Closed=false;
        assert(Sound.Advance(F,true));
        const double Left=Sound.Left;
        for(int I=0;I<1000;++I){
            assert(!Sound.Advance(F,true)&&Sound.Left==Left);
            assert(Wind()==Open);
        }
        F.Now=F.ShutterStart+=.75;
        F.Closed=true;
        assert(!Sound.Advance(F,false)&&Sound.Left==0.);
        assert(!Sound.Advance(F,true)&&Sound.Left==0.);
        F.Now=F.ShutterStart+=.75;
        F.Closed=false;
        assert(Sound.Advance(F,true)&&Sound.Playing==HomesteadSound::Cue::Open);
    }
}
