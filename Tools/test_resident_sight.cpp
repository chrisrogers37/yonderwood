#include "../Game/Yonderwood/Source/Yonderwood/ResidentSight.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

using Site=Farm::ResidentSight;
using P=Site::Point;
using Box=Site::Box;
using Result=Site::Result;

int main()
{
    const Site Wheel{{-14350,-2380,-560},0,1,{-13,0,120}};
    const Site Bakery{{-13128,300,-408},-1,0,{0,0,0}};
    const Box Clay{{-10,-35,0},{58,35,90}};
    const Box Bread[]={
        {{-63,-186,-152},{123,186,-60}},
        {{102,-188,-152},{120,-170,86}},
        {{102,170,-152},{120,188,86}}
    };
    for(double Z:{-389.,-454.}){
        assert(Wheel.Observe({-14350,-2180,Z},&Clay,1).State==Result::Clear);
        assert(Bakery.Observe({-13286,275,Z},Bread,3).State==Result::Clear);
        for(double Y:{545.,55.}){
            auto View=Bakery.Observe({-13280,Y,Z},Bread,3);
            assert(View.State==Result::Blocked && View.Distance<320 && View.Blocker==(Y>300?1:2));
        }
        for(double Y:{455.,145.})
            assert(Bakery.Observe({-13328,Y,Z},Bread,3).State==Result::Clear);
    }
    // Two more yaw angles, translated separately. Clip in the stall's axes.
    for(double Degrees:{37.,-123.}){
        const double A=Degrees*std::acos(-1.)/180.,C=std::cos(A),S=std::sin(A);
        const Site Stall{{Degrees*900,721,80},C,S,{0,0,150}};
        auto Eye=[&](double X,double Y,double Z=171.)->P{
            return {Stall.Origin.X+C*X-S*Y,Stall.Origin.Y+S*X+C*Y,80+Z};
        };
        const Box Thin{{100,-8,0},{100.01,8,190}};
        auto At=[&](double X,double Y,double Z=171.){return Stall.Observe(Eye(X,Y,Z),&Thin,1);};
        assert(At(200,0).State==Result::Blocked);
        assert(At(200,16).State==Result::Blocked); // Grazing edge.
        assert(At(200,16.1).State==Result::Clear);
        assert(At(200,0,250).State==Result::Clear);
        assert(At(90,0).State==Result::Clear); // Box beyond the endpoint.
        assert(At(-200,0).State==Result::OutsideCone);
        const Box Rear{{-101,-8,0},{-100,8,190}};
        assert(Stall.Observe(Eye(-200,0),&Rear,1).State==Result::Blocked);
        const double Edge=100*std::tan(65.*std::acos(-1.)/180.);
        for(double Side:{-1.,1.}){
            assert(At(100,Side*Edge).State==Result::Clear);
            assert(At(100,Side*(Edge+.001)).State==Result::OutsideCone);
        }
        assert(At(0,0).State==Result::OutsideCone);
        assert(At(100,230).State==Result::OutsideCone);
        assert(At(100,200).State==Result::Clear);
        assert(std::abs(At(200,0).Distance-200.)<1.e-8);
        assert(At(200,0).Target.X==Eye(200,0).X-Stall.Origin.X);
    }
    const Box Slab{{0,0,0},{1,1,1}};
    assert(Slab.Intersects({.5,.5,-1},{.5,.5,2}));
    assert(Slab.Intersects({.5,.5,2},{.5,.5,-1}));
    assert(Slab.Intersects({0,0,.5},{0,0,.5}));
    assert(!Slab.Intersects({2,0,0},{2,0,2}));
    assert(!Slab.Intersects({.5,.5,-2},{.5,.5,-1}));
    // A nearly parallel segment still enters the slab before its endpoint.
    assert(Slab.Intersects({-2.e-8,.5,.5},{2.e-8,.5,.5}));
    assert(!Slab.Intersects({-2.e-8,.5,.5},{-1.5e-8,.5,.5}));
    const double Bad=std::numeric_limits<double>::quiet_NaN();
    assert(Wheel.Observe({0,0,Bad}).State==Result::Unknown);
    assert(Wheel.Observe({-14350,-2180,-389},nullptr,1).State==Result::Unknown);
    const Box Invalid{{1,0,0},{0,0,0}};
    assert(Bakery.Observe({-13286,275,-389},&Invalid,1).State==Result::Unknown);
    assert(Site{}.Observe({200,0,171}).State==Result::Unknown);
    std::puts("sight passed: wheel, bakery, 37/-123 degree stalls, height, finite segments, invalid inputs");
}
