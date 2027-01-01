#include "Wayfinding.h"
#include "Components/SceneComponent.h"
#include "GameFramework/Actor.h"
#include "Math/RandomStream.h"
#include "Clay.h"
#include "Valley.h"
#include "Woodwork.h"

using namespace Farm;

namespace
{
// A cooper's pail in relief above the winding drum. Leave sky inside the
// bail so the silhouette reads from either end of the street.
void PailFinial(Clay& M,V Ridge)
{
    const V X(1,0,0),Y(0,1,0),Z(0,0,1);
    const Color Iron=Surface(Dye(0x46352c),.8f),Copper=Surface(Dye(0xd68843),.8f);
    EasedBoard(M,Ridge,X*36,Y*12,11,Dye(0x654026));
    V Base=Ridge+Z*5;
    M.Box(Base+Z*3,{58,18,7},Iron);
    for(int I=-3;I<=3;++I){
        V Low=Base+X*(I*7.)+Z*6,High=Base+X*(I*10.)+Z*(53+(I%2)*.8);
        const Color Stave=Lumber(Dye(I%2?0xb56630:0xce8341),Z);
        for(double S:{-1.,1.}){
            V A=Low+Y*(S*7),B=High+Y*(S*7);
            M.Quad(A-X*(S*3.4),B-X*(S*4.9),B+X*(S*4.9),A+X*(S*3.4),Stave);
            M.Quad(A+X*(S*3.4),B+X*(S*4.9),B+X*(S*4.9)-Y*(S*14),
                   A+X*(S*3.4)-Y*(S*14),Lumber(Stave*.72f,Z));
        }
        M.Box(High,{10,15,3},Copper);
    }
    for(double H:{14.,44.}){
        double Width=50+.45*(H-6);
        M.Box(Base+Z*H,{Width,17,6},Iron);
        for(double S:{-1.,1.})for(double T:{-1.,1.}){
            V Pin=Base+Z*H+X*(S*(Width*.5-7))+Y*(T*8);
            M.Rod(Pin,Pin+Y*(T*2),2.3,1.8,Copper,7);
        }
    }
    V Last=Base+X*32+Z*45;
    for(int I=0;I<=12;++I){
        double T=I*UE_PI/12;
        V Next=Base+X*(32*FMath::Cos(T))+Z*(63+32*FMath::Sin(T));
        M.Rod(Last,Next,3.3,3.3,Iron);
        Last=Next;
    }
    M.Rod(Last,Base-X*32+Z*45,3.3,3.3,Iron);
    M.Rod(Base-X*12+Z*94,Base+X*12+Z*94,5,5,Copper,10);
}

// The cut end turns into the lane. Pick out a skiff, oar and water in
// pale lime on the weathered board, legible from both approaches.
void LandingBoard(Clay& M,V Cap)
{
    const V Z(0,0,1),Along=V(-1,.56,0).GetSafeNormal(),Out=Along^Z;
    const V Mid=Cap+Z*20;
    const Color Oak=Lumber(Dye(0x794426),Along),Lime=Surface(Dye(0xffdfa0),.4f);
    EasedBoard(M,Mid-Along*9,Along*33,Z*19,9,Oak);
    V PointEnd=Mid+Along*44;
    for(double S:{-1.,1.}){
        V N=Out*S,End=Mid+Along*24;
        M.Tri(End+N*4.5-Z*(S*19),PointEnd+N*4.5,End+N*4.5+Z*(S*19),Oak);
        V Edge=End+Z*(19*S);
        M.Quad(Edge+Out*(4.5*S),PointEnd+Out*(4.5*S),PointEnd-Out*(4.5*S),Edge-Out*(4.5*S),Lumber(Oak*.76f,Along));
        auto At=[&](double U,double H){return Mid+Along*U+Z*H+N*4.8;};
        const V Stern=At(-33,3),Keel=At(-23,-6),Stem=At(9,-6),Bow=At(21,4);
        if(S>0)M.Quad(Stern,Keel,Stem,Bow,Lime);
        else M.Quad(Bow,Stem,Keel,Stern,Lime);
        M.Rod(At(-17,11),At(10,-10),1.3,1.3,Lime,6);
        M.Rod(At(6,-7),At(15,-13),2.2,2.9,Lime,6);
        M.Rod(At(-29,-11),At(-3,-11),1.15,.61,Lime,5);
        for(double H:{-12.,12.}){
            V Bolt=At(-36,H);
            M.Rod(Bolt-N,Bolt+N,1.7,1.3,Surface(Dye(0x423226),.8f),6);
        }
    }
}

// The last marker is a bollard. A spare coil hangs from its inland horn.
void MooringLine(Clay& M,V Cap)
{
    const V Z(0,0,1),Across=V(1,.34,0).GetSafeNormal(),Front=Across^Z;
    V Horn=Cap+Z*9;
    EasedBoard(M,Horn,Across*39,Z*8,19,Dye(0x77462b));
    for(double S:{-1.,1.}){
        V End=Horn+Across*(37*S);
        M.Rod(End-Z*6,End+Z*15,6.3,5,Dye(0x8c5632),8);
        M.Rod(End+Z*14,End+Z*18,6,5.6,Surface(Dye(0xe3c286),.4f),8);
    }
    for(int I=0;I<4;++I){
        V Center=Horn+Across*(15+I*4.2)-Z*(19+I%2);
        V Last=Center+Z*30;
        for(int K=1;K<=20;++K){
            double T=K*UE_PI/10;
            V Next=Center+Z*(30*FMath::Cos(T))+Front*(21*FMath::Sin(T));
            M.Rod(Last,Next,2.45,2.45,Surface(Dye(I%2?0xb98447:0xd6aa6e),.8f),6);
            Last=Next;
        }
    }
}
}

void Farm::BuildWayfinding(Valley& Map, USceneComponent* Land, UMaterialInterface* Grain)
{
    Clay Carving;
    Carving.Joinery=true;
    const V Up(0,0,1);
    const Color Iron=Surface(Dye(0x403128),.8f);
    PailFinial(Carving,Valley::At({-13880,-74},342));

    FRandomStream Cuts(Map.Seed+756);
    auto Post=[&](Point Site,double Height){
        const V Base=Valley::At(Site),Cap=Base+Up*Height;
        Hew(Carving,Cuts,Base-Up*15,Cap,22,22,Dye(0x8b5b38));
        Carving.Rod(Base-Up*10,Base+Up*21,22,18,Surface(Dye(0x958876),.5f),8);
        Carving.Rod(Base+Up*19,Base+Up*26,16,16,Iron,8);
        Carving.Rod(Cap-Up*9,Cap+Up*2,16,16,Iron,10);
        Map.Block(Site,44,44);
        return Cap;
    };
    LandingBoard(Carving,Post({-13312,772},139));
    MooringLine(Carving,Post({-14304,2335},123));
    Carving.Mount(Land->GetOwner(),Grain,Land);
}
