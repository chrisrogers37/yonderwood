#include "../Game/Yonderwood/Source/Yonderwood/CanopyPlacement.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

namespace
{
using namespace Farm::Canopy;
using U32=std::uint32_t;

// Standalone model of FRandomStream's fraction and rejection sampling.
// Only the layout state is observed, so normalization can be omitted.
struct Stream
{
    U32 State,Calls=0,Vectors=0;

    double FRand()
    {
        ++Calls;
        State=196314165u*State+907633515u;
        return (State>>9)*0x1p-23;
    }

    void VRand()
    {
        ++Vectors;
        double Squared;
        do{
            double X=2*FRand()-1,Y=2*FRand()-1,Z=2*FRand()-1;
            Squared=X*X+Y*Y+Z*Z;
        }while(Squared>1 || Squared<1.e-4f);
    }
};

void Check(const Stream& Actual,const Stream& Expected)
{
    assert(Actual.State==Expected.State);
    assert(Actual.Calls==Expected.Calls);
    assert(Actual.Vectors==Expected.Vectors);
}

void LegacyFootprints()
{
    // Golden states from running the original Grove and Riverside crown
    // bodies with mesh writes disabled. Each starts on a fresh stream.
    struct Trace { U32 Seed; Stream Pine,Broadleaf,Oak,Willow; };
    constexpr Trace Cases[]={
        {61229,{2295123824u,357,0},{3442689538u,231,30},{2646002741u,77896,12896},{3521039600u,1253,0}},
        {61902,{1659851573u,357,0},{2046753829u,213,30},{3404402932u,77878,12896},{2230334133u,1253,0}},
        {60591,{2967558202u,357,0},{2970147396u,207,30},{658748990u,78265,12896},{136944058u,1253,0}},
        {0,{849214831u,357,0},{846995015u,189,30},{2018658774u,78358,12896},{1423212783u,1253,0}},
        {1,{1218416660u,357,0},{201263949u,204,30},{181918215u,78430,12896},{553366932u,1253,0}},
        {0xffffffffu,{480013002u,357,0},{1757384706u,189,30},{1896647698u,78733,12896},{2293058634u,1253,0}}
    };
    for(const auto& T:Cases){
        Stream Pine{T.Seed},Broadleaf{T.Seed},Oak{T.Seed},Willow{T.Seed};
        AdvancePine(Pine);
        AdvanceBroadleaf(Broadleaf,false);
        AdvanceBroadleaf(Oak,true);
        AdvanceWillow(Willow);
        Check(Pine,T.Pine);
        Check(Broadleaf,T.Broadleaf);
        Check(Oak,T.Oak);
        Check(Willow,T.Willow);
    }
}

void FollowingTrees()
{
    Stream Grove{61226+3};
    AdvanceBroadleaf(Grove,true);
    // First scatter proposal in the Mac sequence, before any filters.
    double X=-9300+18550*Grove.FRand(),Y=-13200+26400*Grove.FRand();
    assert(std::abs(X+5945.287245512009)<1.e-8);
    assert(std::abs(Y+9185.933017730713)<1.e-8);

    // Controlled threshold fixture. Exclude (-1980,-6630) within 165 cm
    // of the cut trail. Assume no additional walls veto the other sites.
    Stream Fringe{61226+676};
    constexpr double Expected[]={903.762859106064,764.288361072540,856.226253509521,
        760.591765642166,.938692922592,1.026526212692,.837370109558,.970589265823,
        .810861816406,806.272794008255,848.598006963730};
    int Index=0;
    for(double Previous:Expected){
        bool Pine=Index<4 || Index>=9;
        double Size=Pine?760+230*Fringe.FRand():.8+.24*Fringe.FRand();
        assert(std::abs(Size-Previous)<1.e-9);
        // Conservative horizontal reach of the tapered trunk at both
        // eye heights, including broadleaf lean. A 54 cm square wall
        // with the player's 26 cm radius keeps its centre 53 cm away.
        for(double Eye:{106.,171.}){
            // Tilted end rings can meet the eye plane above their centre.
            // The maximum radius bounds this offset in either direction.
            double T=Pine?(Eye+40)/(.98*Size+40):(Eye+35+41*Size)/(250*Size+35);
            double Reach=Pine?.028*Size*(1-T)+3*T:
                Size*(41*(1-T)+(23+std::hypot(21.,13.))*T);
            assert(Reach<53);
        }
        if(Pine)AdvancePine(Fringe);
        else AdvanceBroadleaf(Fringe,false);
        ++Index;
    }
}
}

int main()
{
    static_assert(DetailSeed("farm/oak")==310610091u);
    static_assert(DetailSeed("oran/oak")==3746102209u);
    static_assert(DetailSeed("farm/pine")==745753172u);
    LegacyFootprints();
    FollowingTrees();
    std::puts("Canopy placement passed: 24 stream traces, first scatter, 11 sizes, 22 trunk probes");
}
