#include "../Game/Yonderwood/Source/Yonderwood/CanopySpecies.h"
#include <cassert>
#include <initializer_list>

using namespace Farm::Canopy;

static void Check(Profile P,double Fork,double Base,double End)
{
    assert(P.ForkHeight==Fork && P.BaseRadius==Base && P.ForkRadius==End);
    assert(P.Height>Fork && Fork>Base && Base>End && End>0);
    assert(P.Clump>0 && P.Clump<P.Radius && P.Radius<P.Height);
    assert(P.Branches>=3 && P.Turn>0 && P.Turn<3.15);
    assert(P.Age>0 && P.Age<=1 && P.Density>0 && P.Density<=1);
    assert(P.Flex>0 && P.Flex<=1 && P.Leaf!=P.Tip);
}

int main()
{
    constexpr auto Oak=Form(Species::Oak,1.03);
    constexpr double Landmark=1.03*1.66;
    Check(Oak,250*Landmark,41*Landmark,23*Landmark);
    assert(Oak.Age==1 && Oak.Branches==13 && Oak.Leaf==0x758138);
    for(double S:{.8,.86,1.,1.04,1.3}){
        const auto Tree=Form(Species::Broadleaf,S);
        Check(Tree,250*S,41*S,23*S);
        assert(Tree.Branches==6 && Tree.Leaf==0x587737);
        assert(Tree.Radius/Tree.Height<Oak.Radius/Oak.Height);
    }
    for(double H:{330.,380.,560.,760.,990.,1280.}){
        const auto Pine=Form(Species::Pine,H);
        Check(Pine,H*.98,H*.028,3.);
        assert(Pine.Radius==H*.21 && Pine.Leaf==0x32604a);
    }
    // Both banks, plus the two palette boundaries.
    for(double H:{730.,860.,550.,620.,690.,420.,535.,805.,566.,718.,647.,490.,500.,650.}){
        const auto Willow=Form(Species::Willow,H);
        Check(Willow,H*.23,H*(.043+.018+.024),H*.043);
        assert(Willow.Tip==(H>650 ? 0x798d45u : H>500 ? 0x6d8438u : 0x809752u));
        assert(Willow.Flex>Oak.Flex && Willow.Branches==7);
    }
    for(auto Kind:{Species::Pine,Species::Willow,Species::Broadleaf,Species::Oak}){
        const double Size=Kind==Species::Pine || Kind==Species::Willow ? 500. : .8;
        const auto Young=Form(Kind,Size),Older=Form(Kind,Size*1.5);
        assert(Young.Kind==Kind && Older.Kind==Kind);
        assert(Young.Age<Older.Age && Young.Density<Older.Density);
        assert(Young.Radius<Older.Radius && Young.Clump<Older.Clump);
    }
}
