#pragma once

#include "Clay.h"
#include "VillageFoundation.h"
#include <initializer_list>

namespace Farm::Village
{
struct Casement
{
    uint32 Lower,Upper;
    double Dim,Bright;
    double Lead,StileHalfHeight,StileWidth;
    double RailHeight,RailOut,RailWidth,RailDepth;
};

inline constexpr Casement PotteryGlass{0xffbc63,0xf6a24f,.68,1.25,1.1,54,9,55,2,16,10};
inline constexpr Casement MillGlass{0xffbd66,0xf29c4c,.69,1.14,1.3,55,10,57,0,17,12};

// Six by four panes, with hewn stiles between pairs of lights. Finish each
// rail before cutting the next so shutters and repairs keep their seeded wear.
template<class Hewn,class Finish>
void Glaze(Clay& wall,Clay& light,FRandomStream& rand,V center,V across,V out,
           Color iron,const Casement& style,Hewn hewn,Finish finish)
{
    const V up(0,0,1);
    for(int i=-3;i<3;++i)for(int j=-2;j<2;++j){
        const V a=center+across*(18*i)+up*(27*j),b=a+across*18;
        light.Quad(a,b,b+up*27,a+up*27,
            Dye(j<0?style.Lower:style.Upper,rand.FRandRange(style.Dim,style.Bright)));
    }
    for(int i=-3;i<=3;++i){
        const V bar=center+across*(18*i)+out*2;
        if(i%3)wall.Rod(bar-up*54,bar+up*54,style.Lead,style.Lead,iron,6);
        else hewn(bar-up*style.StileHalfHeight,bar+up*style.StileHalfHeight,
                  style.StileWidth,style.StileWidth);
    }
    for(int j=-1;j<=1;++j){
        const V bar=center+up*(27*j)+out*2;
        wall.Rod(bar-across*54,bar+across*54,style.Lead,style.Lead,iron,6);
    }
    for(double side:{-1.,1.}){
        const V rail=center+up*(side*style.RailHeight)+out*style.RailOut;
        hewn(rail-across*67,rail+across*67,style.RailWidth,style.RailDepth);
        finish(side);
    }
}

struct Bay
{
    double Foot,Head,Width,Depth;
    double Knee,Run,Rise,BraceWidth,BraceDepth;
};

inline constexpr Bay PotteryBay{62,304,21,22,211,85,85,14,14};
inline constexpr Bay MillBay{293,482,18,18,407,55,72,13,14};

// Stations run along the wall. Each brace leans into the following bay.
template<class Hewn>
void BracedBays(V origin,V along,std::initializer_list<double> stations,const Bay& bay,Hewn hewn)
{
    const V up(0,0,1);
    for(auto station=stations.begin();station!=stations.end();++station){
        const V post=origin+along*(*station);
        hewn(post+up*bay.Foot,post+up*bay.Head,bay.Width,bay.Depth);
        if(station+1!=stations.end()){
            const V knee=post+up*bay.Knee;
            hewn(knee,knee+along*bay.Run+up*bay.Rise,bay.BraceWidth,bay.BraceDepth);
        }
    }
}
}
