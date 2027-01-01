#pragma once

namespace Farm::Canopy
{
enum class Species { Oak, Broadleaf, Pine, Willow };

struct Profile
{
    Species Kind;
    // Nominal crown envelope and trunk dimensions in cm. The pine trunk
    // reaches the leader. Willow flare and site-specific lean stay with the trunk.
    double Height,ForkHeight,Radius,BaseRadius,ForkRadius;
    double Age,Density; // size-derived maturity and tip coverage, both 0..1
    int Branches;
    double Turn,Clump,Flex; // radians per limb, spray length in cm, tip response 0..1
    unsigned Leaf,Tip; // sRGB
};

// Use the original positive Grove scale for broadleaves (including oak)
// and height in cm for pines and willows. No dependence on scatter order.
constexpr Profile Form(Species Kind,double Size)
{
    if(Kind==Species::Pine){
        const double Age=Size<1100 ? Size/1100 : 1.;
        return {Kind,Size,.98*Size,.21*Size,.028*Size,3.,
                Age,.68+.18*Age,28,2.399,.083*Size,.69,0x32604a,0x528463};
    }
    if(Kind==Species::Willow){
        const double Age=Size<800 ? Size/800 : 1.;
        const unsigned Sunlit=Size>650 ? 0x798d45 : Size>500 ? 0x6d8438 : 0x809752;
        return {Kind,Size,.23*Size,.44*Size,(.043+.018+.024)*Size,.043*Size,
                Age,.59+.22*Age,7,2.39982772,.14*Size,.98,0x496636,Sunlit};
    }
    const bool Oak=Kind==Species::Oak;
    const double K=Size*(Oak ? 1.66 : 1.);
    const double Age=K<1.5 ? K/1.5 : 1.;
    return {Kind,600*K,250*K,(Oak ? 430 : 235)*K,41*K,23*K,
            Age,.52+.26*Age,Oak ? 13 : 6,2.399,(Oak ? 97 : 72)*K,Oak ? .72 : .82,
            Oak ? 0x758138u : 0x587737u,Oak ? 0x99ad4du : 0x8ba849u};
}
}
