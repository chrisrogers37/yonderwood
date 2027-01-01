#include "../Game/Yonderwood/Source/Yonderwood/BreezeResponse.h"
#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Farm::BreezeResponse;
using Farm::ValleyAir::Sample;

static bool Near(double A,double B){return std::abs(A-B)<1.e-9;}
static bool Same(Linen A,Linen B){return A.LeftCm==B.LeftCm&&A.RightCm==B.RightCm;}
static bool Same(Ripple A,Ripple B)
{
    return A.Xcm==B.Xcm&&A.Ycm==B.Ycm&&A.WidthScale==B.WidthScale;
}

static void Landmarks()
{
    // Existing garden bend, loft (yaw 0), west windows (-90), and trough.
    for(double Seconds:{28.,39.8,46.7,58.56}){
        const auto Air=Read(Sample(Seconds));
        const auto A=Curtain(Air,1.,0.), B=Curtain(Air,1.,-90.);
        const auto Water=Trough(Air);
        std::printf("%5.2f s  gust %.6f  loft L/R %.3f %.3f  west L/R %.3f %.3f  "
                    "trough XY %+.3f %+.3f  width %.4f\n",Seconds,Air.Gust,
                    A.LeftCm,A.RightCm,B.LeftCm,B.RightCm,Water.Xcm,Water.Ycm,Water.WidthScale);
    }
    const auto East=Read(Sample(39.8)), West=Read(Sample(46.7));
    assert(East.Gust<West.Gust&&East.X>0.&&West.X<0.);
    assert(Near(Trough(East).Xcm,5.79643335325)&&Near(Trough(West).Ycm,-.893820487366));
    assert(Near(Curtain(East,1.,0.).RightCm,10.72652610586));
    assert(Near(Curtain(West,1.,-90.).LeftCm,11.53028319676));
    assert(Trough(West).WidthScale>3.*Trough(Read(Sample(28.))).WidthScale);

    for(const auto& Air:{East,West}){
        const auto A=Curtain(Air,1.,0.), B=Curtain(Air,1.,-90.);
        const auto Reverse=Curtain(Air,1.,180.);
        const auto Water=Trough(Air);
        // At yaw zero +X is right. At -90 the right axis is -Y.
        assert((A.RightCm-A.LeftCm)*Water.Xcm>0.);
        assert((B.RightCm-B.LeftCm)*Water.Ycm<0.);
        assert((Reverse.RightCm-Reverse.LeftCm)*Water.Xcm<0.);
        assert((A.LeftCm+A.RightCm-Reverse.LeftCm-Reverse.RightCm)*Water.Ycm>0.);
    }
}

static void Closure()
{
    const auto Air=Read(Sample(46.7));
    const auto Open=Curtain(Air,1.,0.);
    assert(Exposure(.5)==.5&&Exposure(0.)==0.&&Exposure(1.)==1.);
    assert(Exposure(.0001)<3.e-8&&1.-Exposure(.9999)<3.e-8);
    double Last=Open.RightCm;
    for(int I=900;I>=0;--I){
        const auto A=Curtain(Air,I/900.,0.);
        assert(A.RightCm>=0.&&A.RightCm<=Last);
        assert(A.Drift(-1.,0.)==0.&&A.Drift(1.,0.)==0.);
        assert(A.Drift(-1.,.5)==.25*A.LeftCm&&A.Drift(1.,1.)==A.RightCm);
        Last=A.RightCm;
    }
    assert(Last==0.);
    // Direction can reverse or the shutter can reopen mid-travel.
    for(double U:{.15,.6,.4,0.,.1,.9,.3,1.}){
        const auto A=Curtain(Air,U,0.);
        assert(Near(A.RightCm,Open.RightCm*Exposure(U)));
    }
    assert(Same(Open,Curtain(Air,1.,0.)));
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    assert(Same({},Curtain(Air,NaN,0.))&&Same({},Curtain(Air,1.,NaN)));
    assert(Same({},Curtain(Air,-.01,0.))&&Same(Open,Curtain(Air,1.01,0.)));
}

// Test-only measured travel for the existing 30 Hz latch and hinge.
// No consumer owns or advances time. The real controller supplies both angles.
static double Travel(int Age)
{
    return std::clamp((Age-3)*152./30.,0.,90.)/90.;
}

static void TwoWindows()
{
    constexpr int Count=121;
    std::array<Linen,Count> Loft{},West{};
    auto A=[](int I){return 1.-Travel(I)+Travel(I-45);};
    auto B=[](int I){return 1.-Travel(I-30)+Travel(I-81);};
    auto AirAt=[](int I){return Read(Sample(45.+I/30.));};
    for(int I=0;I<Count;++I)Loft[I]=Curtain(AirAt(I),A(I),0.);
    for(int I=0;I<Count;++I)West[I]=Curtain(AirAt(I),B(I),-90.);
    assert(A(3)==1.&&A(4)<1.&&A(21)==0.);
    assert(A(25)==0.&&B(25)==1.&&A(70)==1.&&B(70)==0.);
    assert(A(120)==1.&&B(120)==1.);
    // Independently pin the unaffected open window while its neighbor is shut.
    // W0 and W5 also share yaw. A yaw-keyed cache must never share their travel.
    for(int I:{25,70}){
        const auto Air=AirAt(I);
        const auto Front=Curtain(Air,A(I),0.);
        const auto Bedroom=Curtain(Air,B(I),0.);
        const auto Open=I==25?Bedroom:Front;
        assert(Same({},I==25?Front:Bedroom));
        assert(Open.LeftCm>0.&&Open.RightCm>0.);
        assert((Open.RightCm-Open.LeftCm)*Air.X>0.);
    }
    for(int I=0;I<Count;++I){
        const auto Air=AirAt(I);
        const auto Before=Trough(Air);
        const int Reads=(I==12||I==50||I==93)?181:1;
        for(int Repeat=0;Repeat<Reads;++Repeat){
            // Insert unrelated visits, swap call order, repeat held frames.
            if(Repeat%2)assert(Same(West[I],Curtain(Air,B(I),-90.)));
            assert(Same(Loft[I],Curtain(Air,A(I),0.)));
            assert(Same({},Curtain(Read(Sample(3600.+Repeat)),0.,180.)));
            assert(Same(West[I],Curtain(Air,B(I),-90.)));
            assert(Same(Loft[I],Curtain(Air,A(I),0.)));
            assert(Same(Before,Trough(Air)));
        }
        if(A(I)==0.)assert(Same(Loft[I],{}));
        if(B(I)==0.)assert(Same(West[I],{}));
    }
    for(int I=Count-1;I>=0;--I){
        assert(Same(West[I],Curtain(AirAt(I),B(I),-90.)));
        assert(Same(Loft[I],Curtain(AirAt(I),A(I),0.)));
    }
    std::puts("PASS 121 paired frames, 540 paused repeats, reverse traversal and isolated reopens");
}

static void Bounds()
{
    for(int I=0;I<=3600;++I){
        auto Frame=Sample(I/30.);
        const auto Air=Read(Frame);
        // Daylight and integrated travel cannot force the curtain or local wavelets.
        Frame.Cover=1.-Frame.Cover;
        Frame.Travel+=1.e8;
        const auto Other=Read(Frame);
        assert(Same(Trough(Air),Trough(Other)));
        const auto Water=Trough(Air);
        assert(std::abs(Water.Xcm)+52.*Water.WidthScale<=60.2);
        assert(std::abs(Water.Ycm)+15.<=18.);
        for(double Yaw:{0.,-90.,180.,37.}){
            const auto A=Curtain(Air,1.,Yaw);
            assert(A.LeftCm>=0.&&A.LeftCm<=15.&&A.RightCm>=0.&&A.RightCm<=15.);
            assert(Same(A,Curtain(Other,1.,Yaw)));
            assert(Same({},Curtain(Air,0.,Yaw)));
        }
    }
    std::puts("PASS 3601 samples across four orientations, rod, shelter, direction and water bounds");
}

static void Edges()
{
    const double Max=std::numeric_limits<double>::max();
    const double Inf=std::numeric_limits<double>::infinity();
    const double NaN=std::numeric_limits<double>::quiet_NaN();
    for(double Bad:{NaN,Inf,-Inf}){
        for(auto Field:{&Farm::ValleyAir::Frame::Gust,&Farm::ValleyAir::Frame::Sway,
                        &Farm::ValleyAir::Frame::Cross}){
            auto Frame=Sample(39.8);
            Frame.*Field=Bad;
            const auto Calm=Read(Frame);
            assert(Calm.Gust==0.&&Calm.Bend==0.&&Calm.X==0.&&Calm.Y==0.);
            assert(Near(Curtain(Calm,1.,0.).RightCm,1.44));
            assert(Same(Trough(Calm),{0.,0.,.32}));
        }
        const auto Air=Read(Sample(39.8));
        assert(Same({},Curtain(Air,Bad,0.))&&Same({},Curtain(Air,1.,Bad)));
        assert(Curtain(Air,1.,0.).Drift(-1.,Bad)==0.);
    }
    for(double G:{-Max,Max})for(double S:{-Max,Max})for(double C:{-Max,Max}){
        const auto Air=Read({G,0.,0.,S,C});
        const auto Water=Trough(Air);
        assert(Water.WidthScale==(G>0.?1.:.32));
        assert(std::abs(Water.Xcm)<8.19001&&std::abs(Water.Ycm)<2.95921);
        for(double Yaw:{-90.,0.,37.,180.}){
            const auto A=Curtain(Air,1.,Yaw);
            assert(A.LeftCm>0.&&A.RightCm>0.&&A.LeftCm<15.&&A.RightCm<15.);
            assert(A.Drift(-1.,-Max)==0.&&A.Drift(1.,Max)==A.RightCm);
            const auto Turn=Curtain({Air.Gust,Air.Bend,-Air.Y,Air.X},1.,Yaw+90.);
            assert(Near(A.LeftCm,Turn.LeftCm)&&Near(A.RightCm,Turn.RightCm));
        }
    }
    std::puts("PASS calm fallback, finite extremes and rotation of air with window");
}

static void TwoTroughs()
{
    // Model CanMotion's parent transform with the real pour curve. Barn.cpp
    // centers a 2 cm water slab on each parent. Neither parent scales the child.
    for(int Yard:{0,1}){
        Farm::BucketMotion Motion;
        const double Start=Yard==0?39.:45.9;
        Motion.Pour(Start,Yard,1-Yard);
        double Last=25.22;
        for(int I=0;I<=100;++I){
            const double Now=Start+I/100.;
            const auto Water=Trough(Read(Sample(Now)));
            const double Parent=24.+20.*Motion.Fill(Now);
            const double Child=Parent+Water.LocalZcm;
            assert(Child>=Last&&Child<48.95);
            assert(Near(Child-(Parent+1.),.22));
            if(I<=45)assert(Near(Child,25.22));
            if(I==68)assert(Near(Child,35.22));
            if(I>=91)assert(Near(Child,45.22));
            if(I==80){
                if(Yard==0)assert(Near(Water.Xcm,5.79643335325));
                else assert(Water.Xcm<0.&&Near(Water.Ycm,-.893820487366));
            }
            Last=Child;
        }
    }
    std::puts("PASS modeled parent height through two cross-yard pours");
}

int main()
{
    Landmarks();
    Closure();
    TwoWindows();
    Bounds();
    Edges();
    TwoTroughs();
}
