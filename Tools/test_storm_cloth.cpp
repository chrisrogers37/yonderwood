#include "../Game/Yonderwood/Source/Yonderwood/StormCloth.h"
#define YONDERWOOD_LINEN_ONLY
#include "../Game/Yonderwood/Source/Yonderwood/LoftWindow.h"
#include <cassert>
#include <vector>
#include <cstdio>
#include <initializer_list>
#include <limits>

using namespace Farm;
using namespace Farm::Storm;

static bool Near(double A,double B){return std::abs(A-B)<1.e-10;}

// Match every rest vertex to the original folded curtain at unit gain.
struct Vertex {
    double X,Y,Z;
    Vertex(double x,double y,double z):X(x),Y(y),Z(z){}
};

static void CheckFolds(double Time,double Open,double Yaw)
{
    const auto Pair=BreezeResponse::Curtain(BreezeResponse::Read(ValleyAir::Sample(Time)),Open,Yaw);
    std::vector<Vertex> points;
    LoftWindow::LinenQuads<Vertex>(0.,0.,Yaw,[&](Vertex a,Vertex b,Vertex c,Vertex d,bool){
        for(auto p:{a,b,c,d}){
            const auto offset=LinenOffset(Pair,p.X,p.Z);
            points.emplace_back(p.X+offset.X,p.Y+offset.Y,p.Z+offset.Z);
        }
    });
    std::size_t index=0;
    LoftWindow::LinenQuads<Vertex>(Time,Open,Yaw,[&](Vertex a,Vertex b,Vertex c,Vertex d,bool){
        for(auto expected:{a,b,c,d}){
            const auto& p=points.at(index++);
            assert(Near(p.X,expected.X)&&Near(p.Y,expected.Y)&&Near(p.Z,expected.Z));
        }
    });
    assert(index==points.size() && index==3456);
}

static void Market(double Seconds)
{
    const auto Now=ValleyAir::Sample(Seconds);
    const auto Canvas=ValleyAir::Sample(Seconds-AwningDelay);
    assert(AwningDelay==.48);
    const double Hem=.045+.26*Canvas.Gust+.115*Canvas.Sway+.08*Canvas.Cross;
    const double Lift=.06+.13*Now.Gust+.05*Now.Sway;
    for(int I=0;I<15;++I){
        const double T=FlagTime(Seconds,I,15);
        assert(Near(T,Seconds-(14-I)*.115));
        const auto Delayed=ValleyAir::Sample(T);
        const double Swing=.13+.46*Delayed.Gust+.21*Delayed.Sway+
                           (.022+.075*Delayed.Gust)*std::sin(6.1*T+I*1.7);
        for(double E:{0.,.5,1.}){
            assert(Near(FlagAngle(Delayed,T,I,E),E*Swing));
            assert(Near(AwningAngle(Canvas,E),E*Hem));
            assert(Near(PaperAngle(Now,E),E*Lift));
        }
    }
}

int main()
{
    assert(FlagTime(0.,0,15)<0.);
    assert(FlagTime(0.,14,15)==0.);
    assert(ClothExposure(std::numeric_limits<double>::quiet_NaN())==0.);
    assert(ClothExposure(-1.)==0. && ClothExposure(2.)==1.);
    for(int Hz:{30,120})
        for(int Tick=0;Tick<=60*Hz;++Tick)Market(double(Tick)/Hz);

    for(double T:{39.8,46.7}){
        for(double yaw:{0.,90.,180.})for(double open:{0.,.5,1.})CheckFolds(T,open,yaw);
        const auto Now=ValleyAir::Sample(T);
        const auto Wind=BreezeResponse::Read(Now);
        const auto Tip=TipOffset(Wind,1.), Half=TipOffset(Wind,.5), Root=TipOffset(Wind,0.);
        const double Bend=3.8*Now.Gust+7.6*Now.Sway;
        assert(Near(Tip.X,Bend-1.2*Now.Cross) && Near(Tip.Y,.32*Bend+3.75*Now.Cross));
        assert(Near(Tip.Z,-.055*Bend));
        assert(Half.X==Tip.X*.5 && Half.Y==Tip.Y*.5 && Half.Z==Tip.Z*.5);
        assert(Root.X==0. && Root.Y==0. && Root.Z==0.);
        const auto Open=BreezeResponse::Curtain(Wind,1.,180.);
        const auto Mid=BreezeResponse::Curtain(Wind,.5,180.);
        const auto Shut=BreezeResponse::Curtain(Wind,0.,180.);
        const auto Opposite=BreezeResponse::Curtain(Wind,.5,0.);
        const auto Side=BreezeResponse::Curtain(Wind,.5,-90.);
        assert((Mid.RightCm-Mid.LeftCm)*Tip.X<0.);
        assert((Opposite.RightCm-Opposite.LeftCm)*Tip.X>0.);
        assert((Side.RightCm-Side.LeftCm)*Tip.Y<0.);
        const double Lift=.12+.88*Wind.Gust;
        assert(Near(Open.LeftCm,Lift*(12.-.15*Tip.Y+.05*Tip.X)));
        assert(Near(Open.RightCm,Lift*(12.-.15*Tip.Y-.05*Tip.X)));
        for(double S:{-1.,1.}){
            assert(Open.Drift(S,0.)==0. && Mid.Drift(S,0.)==0.);
            assert(Shut.Drift(S,1.)==0.);
            assert(Mid.Drift(S,1.)==.5*Open.Drift(S,1.));
        }
        const double Hem=AwningAngle(ValleyAir::Sample(T-AwningDelay),1.);
        assert(!Near(Hem,AwningAngle(Now,1.)));
        std::printf("%.1fs tip X %.4f cm, right hem shut/half/open 0/%.4f/%.4f cm, awning %.5f rad\n",
                    T,Tip.X,Mid.RightCm,Open.RightCm,Hem);
    }
}
