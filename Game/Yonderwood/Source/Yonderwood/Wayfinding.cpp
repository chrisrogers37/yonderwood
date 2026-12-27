#include "Evening.h"
#include "Woodwork.h"

using namespace Farm;

namespace
{
// The same carving is cut at two sizes. Keep the bill broadside to the
// walk and pick out the cheek and folded flight feathers on both faces.
void Kingfisher(Clay& M,V Foot,double Scale,double Facing)
{
    const Color Blue=Lumber(Dye(0x166285),{1,0,0});
    const Color Teal=Lumber(Dye(0x219eaa),{1,0,0});
    const Color Ink=Surface(Dye(0x162435),.8f);
    const Color Ivory=Surface(Dye(0xffedbd),.8f);
    const Color Copper=Surface(Dye(0xda8735),.8f);
    auto At=[&](double X,double Y,double Z){return Foot+V(X*Facing,Y,Z)*Scale;};
    auto Carve=[&](V P,V Size,double Tilt,Color Paint){
        M.Egg(P,Size*Scale,Paint,12,7,FRotator(Tilt*Facing,0,0));
    };
    for(double Side:{-1.,1.}){
        V Heel=At(-3,Side*4,1);
        M.Rod(Heel,At(-1,Side*4,9),1.6*Scale,2*Scale,Copper);
        M.Rod(Heel,At(6,Side*4,0),1.6*Scale,.8*Scale,Copper);
        Carve(At(-18,Side*3,8),{12,3.6,2.4},26,Blue);
    }
    Carve(At(-2,0,18),{18,12,12},52,Blue);
    Carve(At(4,0,17),{14,11,9},57,Lumber(Dye(0xe17a2c),{0,0,1}));
    Carve(At(10,0,26),{8,10,6},50,Ivory);
    Carve(At(7,0,33),{12,11,10},8,Teal);
    Carve(At(9,0,32),{12,11.3,5},-7,Ink);
    M.Rod(At(17,0,32),At(42,0,28),3.8*Scale,.3*Scale,Ink,6);
    M.Rod(At(18,0,30),At(40,0,28),2.4*Scale,.3*Scale,Copper,6);
    for(double S:{-1.,1.}){
        Carve(At(3,9.8*S,30),{5,1.5,3},25,Copper);
        Carve(At(12,10.6*S,33),{2.5,1,2.5},0,Copper);
        Carve(At(12,11.2*S,33),{1.9,1,1.9},0,Ink);
        Carve(At(12.7,12.1*S,33.6),V(.5),0,Ivory);
        Carve(At(-7,9*S,19),{15,4.6,7.6},40,Blue);
        for(int I=-1;I<=1;++I)
            Carve(At(-10-I*2,12*S,17+I*2),{9,1.5,1.5},39+I*6,Teal);
        Carve(At(-2,11.5*S,23),{6,2.6,5},39,Teal);
        for(int I=-1;I<=1;++I)
            Carve(At(-3-I*2,13.7*S,22+I*2),{1.2,.45,.64},42,Ivory);
    }
}
}

void AWalker::Wayfinding()
{
    Clay Carving;
    Carving.Joinery=true;
    const V Up(0,0,1);
    const Color Brass=Surface(Dye(0xe4aa50),.8f);
    const Color Iron=Surface(Dye(0x403128),.8f);
    const Color Paint=Dye(0x266673);

    // The plinth seats into the hewn ridge above the winding drum.
    const V Ridge=Valley::At({-13880,-74},342);
    Carving.Box(Ridge,{70,22,10},Iron);
    Carving.Rod(Ridge+Up*4,Ridge+Up*15,25,16,Paint,12);
    Carving.Rod(Ridge+Up*14,Ridge+Up*19,19,20,Brass,12);
    Kingfisher(Carving,Ridge+Up*19,2.25,1);

    FRandomStream Cuts(Map.Seed+756);
    auto Post=[&](Point Site,double Height,double Facing){
        const V Base=Valley::At(Site),Cap=Base+Up*Height;
        Hew(Carving,Cuts,Base-Up*15,Cap,22,22,Dye(0x8b5b38));
        Carving.Rod(Base-Up*10,Base+Up*21,22,18,Surface(Dye(0x958876),.5f),8);
        Carving.Rod(Base+Up*19,Base+Up*26,16,16,Iron,8);
        Carving.Rod(Cap-Up*29,Cap-Up*9,17,17,Paint,10);
        for(double H:{-29.,-11.})
            Carving.Rod(Cap+Up*H,Cap+Up*(H+3),17.7,17.7,Brass,10);
        Carving.Rod(Cap-Up*8,Cap,16,21,Iron,10);
        Carving.Rod(Cap,Cap+Up*4,21,20,Brass,10);
        Kingfisher(Carving,Cap+Up*4,1.1,Facing);
        Map.Block(Site,44,44);
    };
    // Opposite shoulders, clear of the turn back towards the well.
    Post({-13312,772},139,-1);
    Post({-14304,2335},123,1);
    Carving.Mount(Land->GetOwner(),Grain,Land);
}
