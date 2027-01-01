#pragma once

#include "PlaceDefinition.h"

namespace Farm::Settlement
{
inline Places::Place Neighbor(Places::Frame pose)
{
    return {"fixture.neighbor", pose,
            {{"road", {{0,0,0}, {0,520,0}}}},
            {{"yard.bell", Places::Kind::Bell, {-90,320,118}, 0},
             {"yard.well", Places::Kind::DecorativeWell, {150,210,0}, 180}}};
}

// The road runs along +Y. The caller rotates the entire frontage and supplies the bell.
// The window planter and three market trays can arrive separately.
// The sill, boxes, posts, counter and their footprints remain in place.
template<class Painter>
void PaintMarketDetail(Painter& p,int part)
{
    if(part==0)
    {
        for(int i=0;i<5;++i)
        {
            double y=188.+15*i;
            p.Egg({-215,y,102},{13,12,11},0x668349);
            p.Egg({-210,y,111.+(i%2)*4},{5,5,6},i%2 ? 0xf4da84 : 0xd64c44);
        }
        return;
    }
    const int i=part-1;
    const double y=351.+54*i;
    for(int j=0;j<5;++j)
        p.Egg({-271.+10*j,y+(j%2 ? 10 : -10),107},{11,10,11},i==1 ? 0x94ad4a : 0xd17330);
}

template<class Painter>
void PaintNeighbor(Painter& p,bool complete=true)
{
    constexpr unsigned oak=0x503529, wash=0xe4c995, stone=0x817b70, slate=0x40536b;
    constexpr unsigned teal=0x326061, amber=0xffbc58;

    // The cottage. A low stone plinth and a lit window face the approaching walker.
    p.Block({-430,165,120},{390,250,240});
    p.Box({-430,165,119},{370,240,242},wash);
    p.Box({-430,165,21},{380,250,46},stone);
    for(double x : {-607.,-430.,-253.})
        p.Box({x,165,140},{15,249,198},oak);
    for(double z : {48.,232.})
        p.Box({-430,165,z},{382,250,14},oak);
    p.Box({-340,40,145},{94,11,101},oak);
    p.Box({-340,34,145},{76,5,83},amber);
    p.Box({-340,30,145},{6,4,84},oak);
    p.Box({-340,30,145},{78,4,6},oak);
    for(double x : {-404.,-276.})
        p.Box({x,38,145},{30,11,96},teal);

    // Fill the gable between the two 45-degree slopes with tapering courses.
    for(int i=0;i<12;++i)
        p.Box({-430,165,245.+10*i},{370,230.-20*i,10},wash);
    for(double side : {-1.,1.})
    {
        p.Box({-430,165+66*side,294},{412,190,14},slate,0,0,45*side);
        p.Rod({-222,165,363},{-222,165+132*side,231},9,8,oak);
        p.Rod({-238,165,238},{-238,165+56*side,298},6,6,oak);
        p.Box({-240,165+112*side,139},{14,14,196},oak);
    }
    p.Rod({-638,165,364},{-219,165,364},10,10,oak);
    p.Box({-239,165,295},{14,13,120},oak);
    p.Box({-526,217,344},{43,48,154},stone);
    p.Box({-526,217,420},{55,59,14},0x58493f);

    // Teal door, iron straps and a cross-mullioned shop light beside it.
    p.Box({-240,116,111},{13,100,204},oak);
    p.Box({-232,116,107},{6,80,186},teal);
    for(double z : {43.,164.})
        p.Box({-227,98,z},{5,46,6},0x302d30);
    p.Egg({-226,144,99},{5,5,5},0xcd963e);
    p.Box({-240,218,143},{14,79,96},oak);
    p.Box({-232,218,143},{6,64,79},amber);
    p.Box({-227,218,143},{5,6,80},oak);
    p.Box({-227,218,143},{5,65,6},oak);
    p.Box({-223,218,91},{32,86,13},0x935539);


    // Open produce stall. The alternating canvas pitches down towards the lane.
    p.Block({-351,405,111},{304,198,222});
    for(double y : {315.,495.})
    {
        p.Rod({-495,y,-2},{-495,y,279},8,6,oak);
        p.Rod({-207,y,-2},{-207,y,224},8,6,oak);
        p.Rod({-207,y,171},{-258,y,230},5,5,oak);
    }
    p.Box({-495,405,116},{12,180,234},0x855439);
    p.Box({-207,405,220},{13,198,12},oak);
    for(int i=0;i<9;++i)
    {
        double y=309.+24*i;
        unsigned cloth=i%2 ? 0xf1dfb2 : 0xb35032;
        p.Box({-350,y,250},{332,24,6},cloth,0,-11);
        p.Box({-188,y,207},{6,24,24},cloth);
    }
    p.Box({-260,405,43},{96,166,90},0x93603c);
    for(double z : {11.,84.})
        p.Box({-260,405,z},{102,171,9},oak);
    for(int i=0;i<3;++i)
    {
        const double y=351.+54*i;
        p.Box({-251,y,94},{70,51,12},0xbb8450);
    }
    if(complete)
        for(int part=0;part<4;++part) PaintMarketDetail(p,part);
}
}
