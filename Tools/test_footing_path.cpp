#include "../Game/Yonderwood/Source/Yonderwood/FootingPath.h"
#include <cassert>
#include <cmath>

using Farm::Footing::XY;
using Farm::FootingPath::ClearsBox;
using Farm::FootingPath::ClearsGate;
using Farm::FootingPath::ClearsSegment;

static void Corner(XY Low)
{
    const XY High{Low.X+28,Low.Y+362};
    auto Clear=[&](XY From,XY To){return ClearsBox(From,To,Low,High,26);};
    // A single sprint substep, tangent to the circle 0.02 cm inside the wall radius.
    auto Chord=[&](double S){
        return XY{Low.X+(-25.98+S)/std::sqrt(2.),Low.Y+(-25.98-S)/std::sqrt(2.)};
    };
    const XY A=Chord(-3.5),B=Chord(3.5);
    assert(Clear(A,A) && Clear(B,B));
    assert(!Clear(A,B) && !Clear(B,A));
    assert(!Clear(A,{B.X,A.Y}) && Clear(A,{A.X,B.Y}));
    // Exact 10-24-26 tangent at the corner, then a near miss and a graze.
    auto Tangent=[&](double Offset){
        return Clear({Low.X-13+Offset,Low.Y-22.75},{Low.X-7+Offset,Low.Y-25.25});
    };
    assert(Tangent(0) && Tangent(-1e-7) && !Tangent(1e-7));
}

static void Bridge()
{
    // Local bridge coordinates. North rail is 990 x 17, centered at Y=134.
    auto Clear=[](XY A,XY B){return ClearsBox(A,B,{-495,125.5},{495,142.5},26);};
    assert(Clear({-550,99.5},{550,99.5}));
    assert(!Clear({-550,99.50001},{550,99.50001}));
    assert(!Clear({0,0},{0,270}));
    assert(!Clear({0,134},{0,0})); // Static walls never grant an escape exception.
    assert(!Clear({12,99},{17,101}) && Clear({12,99},{17,99}));
    assert(Clear({521,0},{521,270}));
}

static void Gate()
{
    auto Clear=[](XY A,XY B){return ClearsGate(A,B,{-465,-3065},{-375,-2903});};
    for(double Sign:{-1.,1.}){
        auto At=[&](double Offset){return XY{-420+Sign*Offset,-2984};};
        assert(Clear(At(44),At(49)) && !Clear(At(49),At(44)));
        assert(Clear(At(0),At(3)) && Clear(At(3),At(6)));
        assert(!Clear(At(3),At(1)) && !Clear(At(3),At(-49)));
        assert(!Clear(At(45),At(44)) && !Clear(At(49),At(-49)));
        assert(!Clear(At(44),At(44)) && !Clear(At(44),{At(44).X,-2980}));
    }
    assert(!Clear({-467,-3063},{-462,-3067})); // clips corner
    assert(Clear({-467,-3063},{-463,-3067}));  // touches corner
    assert(!Clear({-462,-3064},{-466,-3066})); // exits laterally first
    assert(Clear({-462,-3064},{-466,-3065}));
    assert(!Clear({-378,-2904},{-374,-2902}));
    assert(Clear({-378,-2904},{-374,-2903}));
    assert(ClearsGate({24,8},{25,8},{10,5},{26,10}));
}

static void Door()
{
    auto Clear=[](XY A,XY B){return ClearsSegment(A,B,{0,0},{0,138},31);};
    assert(!Clear({-40,69},{40,69}));
    assert(Clear({31,-50},{31,180}));
    assert(!Clear({30.999,-50},{30.999,180}));
    assert(Clear({20,40},{25,40}) && !Clear({20,40},{-40,40}));
    assert(!Clear({20,40},{20,45}) && !Clear({20,40},{20,40}));
    assert(Clear({0,40},{5,40}) && Clear({0,138},{0,142}));
    assert(!Clear({-40,168},{40,168}) && Clear({-40,169},{40,169}));
    // A rotated leaf and reversed endpoints share the same normal clearance.
    for(bool Reverse:{false,true}){
        XY A{300,200},B{360,280};
        if(Reverse)std::swap(A,B);
        assert(ClearsSegment({310,255},{340,295},A,B,25)); // offset (-20,15)
        assert(!ClearsSegment({310.015625,255},{325.015625,275},A,B,25));
    }
}

int main()
{
    Corner({-444,-2906});
    Corner({9832,11234});
    Bridge();
    Gate();
    Door();
    auto Clear=[](XY A,XY B){return ClearsSegment(A,B,{0,0},{0,0},42);};
    assert(!Clear({-3,41.98},{3,41.98}) && Clear({-3,42},{3,42}));
    assert(Clear({2,0},{2,4}) && Clear({0,0},{1,0}));
    assert(!Clear({2,0},{-4,0}) && !Clear({2,0},{1,5}));
    assert(Clear({42,0},{42,0}) && !Clear({42,0},{41,0}));
    assert(!ClearsBox({-2,0},{2,0},{0,0},{0,0},1));
    assert(!ClearsBox({-5,0},{5,0},{-1,-1},{1,1},0));
    assert(ClearsBox({-5,1},{5,1},{-1,-1},{1,1},0));
}
