#include "../Game/Yonderwood/Source/Yonderwood/StormWater.h"
#include "../Game/Yonderwood/Source/Yonderwood/RainShelter.h"
#include "../Game/Yonderwood/Source/Yonderwood/RiverSite.h"
#include <array>
#include <cassert>
#include <cstdio>

using namespace Farm;
namespace W=Farm::StormWater;
using BreezeResponse::Wind;

struct Observation
{
    std::array<W::Ring,W::Capacity> Rings{};
    int Count=0;
    void Add(W::Ring Ring){assert(Count<W::Capacity);Rings[Count++]=Ring;}
};

static Observation Ford(double Time,double Rain,const Wind& Air,double EyeX=River::CenterX)
{
    Observation Frame;
    const int Count=W::Visit(Time,Rain,Air,EyeX,River::FordY-330.,-606.,0.,.8,-.6,
        [](double X,double Y){
            if(std::abs(X-River::CenterX)>River::HalfWidth-65.)return W::Surface{};
            const double Z=-612.+(Y+1016.)*.082;
            const double Bed=Z+.44*(std::abs(X-River::CenterX)-River::HalfWidth);
            assert(River::Bed(X,Y,Z,Bed)<Z);
            return W::Surface{Z,.082,RainShelter::Exposure(X,Y,Z)};
        },[&](W::Ring Ring){Frame.Add(Ring);});
    assert(Frame.Count==Count);
    return Frame;
}

static void Same(const Observation& A,const Observation& B)
{
    assert(A.Count==B.Count);
    for(int I=0;I<A.Count;++I){
        const auto& P=A.Rings[I];
        const auto& Q=B.Rings[I];
        assert(P.X==Q.X && P.Y==Q.Y && P.Z==Q.Z && P.Radius==Q.Radius && P.Width==Q.Width);
    }
}

static Observation AtRate(int Hz)
{
    Observation Frame;
    for(int I=0;I<=4*Hz;++I){
        const double T=double(I)/Hz;
        Frame=Ford(T,T/4.,BreezeResponse::Read(ValleyAir::Sample(T)));
    }
    return Frame;
}

int main()
{
    assert(W::WetTrough(0.,0.)==1. && W::WetTrough(1.,1.)==1.);
    assert(std::abs(W::WetTrough(1.,0.)-.45)<1.e-9);
    assert(std::abs(W::WetTrough(.85,0.)-.5325)<1.e-9);
    const Wind Air=BreezeResponse::Read(ValleyAir::Sample(4.));
    const auto Rain=Ford(4.,1.,Air);
    assert(Rain.Count>0 && !Ford(4.,0.,Air).Count);
    assert(!Ford(4.,1.,Air,River::CenterX+1000.).Count);
    Same(Rain,Ford(4.,1.,Air)); // immediate re-entry at a paused endpoint
    Same(Rain,AtRate(30));
    Same(Rain,AtRate(120));
    const auto Calm=Ford(4.,1.,{});
    assert(Rain.Count==Calm.Count);
    for(int I=0;I<Rain.Count;++I){
        const auto& P=Rain.Rings[I];
        const auto& Q=Calm.Rings[I];
        assert(P.Radius==Q.Radius && P.Width==Q.Width);
        assert((P.X-Q.X)*Air.X+(P.Y-Q.Y)*Air.Y>0.);
        const double Edge=P.Y+P.Radius;
        assert(std::abs(P.Height(Edge)-(-612.+(Edge+1016.)*.082))<1.e-8);
    }
    // A roofed patch of still water and an exposed one use the same forecast.
    auto Pond=[&](double X,double Y,double Wet){
        return W::Visit(4.,Wet,Air,X,Y-335.,240.,0.,.8,-.6,
            [=](double A,double B){
                if(std::abs(X-A)>240.||std::abs(Y-B)>240.)return W::Surface{};
                return W::Surface{70.,0.,RainShelter::Covered(A,B,70.,W::Clearance)?0.:1.};
            },[](W::Ring P){assert(P.Height(P.Y+P.Radius)==70.);});
    };
    const int Lake=Pond(3020.,7690.,1.),Roof=Pond(947.,-1210.,1.);
    assert(Lake>Pond(3020.,7690.,.35) && Roof==0);
    // With the camera looking straight up even a completely wet plane retires.
    assert(!W::Visit(4.,1.,Air,0.,0.,180.,0.,0.,1.,
        [](double,double){return W::Surface{0.,0.,1.};},[](W::Ring){assert(false);}));
    std::printf("t=4s 30/120Hz ford=%d pond=%d roof=%d cap=%d vertices=%d\n",
                Rain.Count,Lake,Roof,W::Capacity,W::Capacity*W::Vertices);
}
