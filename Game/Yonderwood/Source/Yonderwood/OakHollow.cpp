#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
// Local origin is the middle of the sill. The shallow case sits in front
// of the existing root ridges, with its sides running back into the trunk.
const V OakUp(0,0,1),OakOut(0,1,0),OakHinge(-22,0,0);
constexpr double Spring=34;

void BarkFrame(Clay& M)
{
    const Color Bark=Dye(0x60432d),Cut=Dye(0xba7941),Shade=Dye(0x40261d);
    M.Box({0,-29,17},{46,10,34},Shade);
    EasedBoard(M,{0,-10,-1.6},{27,0,0},{0,16,0},3.2,Cut);
    for(double S:{-1.,1.}){
        M.Box({25*S,-17,16},{6,30,36},Cut);
        M.Rod({22.9*S,-3,-1},{22.9*S,-3,Spring},1.5,1.5,Cut,10);
    }
    for(double H:{8.,31.})
        M.Box({-24,-1,H},{5,2.6,2.8},Dye(0x382d28));
    // Continuous inner arch, lined with narrow strips of bent hazel.
    auto Arch=[](int I,double R){
        double A=I*UE_PI/24;
        return V(R*FMath::Cos(A),-3,Spring+R*FMath::Sin(A));
    };
    V Back=OakOut*21;
    for(int I=0;I<24;++I){
        V A=Arch(I,22),B=Arch(I+1,22);
        M.Tri({0,-24,Spring},B-Back,A-Back,Shade);
        M.Quad(A,A-Back,B-Back,B,Cut*.69f);
        M.Quad(A,B,Arch(I+1,30),Arch(I,30),Lumber(Cut*.8f,B-A));
        M.Rod(Arch(I,23),Arch(I+1,23),1.6,1.6,Cut,10);
        M.Rod(Arch(I,35)-OakOut*10,Arch(I+1,35)-OakOut*10,12,12,Bark,10);
    }
    M.Egg({-3,-54,45},{38,28,44},Bark,14,9);
    M.Egg({0,-23,-21},{42,27,20},Bark,14,7);
    M.Egg({0,-26,-41},{51,29,29},Bark,14,7);
    // Follow two buttresses down past the sill, then splay into the soil.
    FRandomStream G(5237);
    for(double S:{-1.,1.}){
        V Ridge[]={{3*S-10,-52,111},{17*S-3,-29,70},{31*S,-15,47},
                   {35*S,-12,19},{38*S,-10,-6},{51*S,7,-33},{83*S,34,-70}};
        for(int I=1;I<int(UE_ARRAY_COUNT(Ridge));++I){
            V A=Ridge[I-1],B=Ridge[I];
            M.Rod(A,B,15,14,Bark,11);
            for(int J=-1;J<=1;++J){
                V Furrow(6*J,13-FMath::Abs(J)*2,0);
                M.Rod(A+Furrow,B+Furrow,3.6,3.,Bark*G.FRandRange(.68f,1.3f),7);
            }
        }
        for(V Patch:{V(35*S,2,-16),V(33*S,-4,41)}){
            M.Egg(Patch,{15,8,8},Surface(Dye(0x586524),.5f),11,6);
            for(int I=0;I<18;++I){
                V P=Patch+V(G.FRandRange(-10,10),G.FRandRange(3,7),G.FRandRange(-4,6));
                M.Egg(P,{5,4,3},Surface(Dye(0x819136,G.FRandRange(.52,1.25)),.5f),7,4);
            }
        }
    }
    // Small honey-coloured mushrooms growing along the damp lower lip.
    for(int I=0;I<7;++I){
        double S=I<4?1.:-1.;
        V Base((24+5*(I%4))*S,4+2*(I%3),-14);
        double R=I%2?3.1:4.7;
        V Cap=Base+V(S*3,9,R*2.2);
        M.Rod(Base,Cap,1.4,.88,Dye(0xedd6a6));
        M.Egg(Cap,{R,R,.95},Dye(0xffdf9e),12,5);
        M.Egg(Cap+OakUp*.8,{R,R,.6*R},I%2?Dye(0xc55a23):Dye(0xe08d2a),12,6);
    }
}

void AcornCup(Clay& M,V P,double Side)
{
    V Rim=P+OakUp*5;
    M.Rod(P,P+OakUp,1.8,1.6,Dye(0x84401c),14);
    M.Rod(P+OakUp,Rim,1.6,3.8,Dye(0xaa5d24),16);
    for(int I=0;I<12;++I){
        V Ray=FRotator(0,I*30,0).Vector();
        M.Egg(Rim+Ray*3.-OakUp*1.2,{.79,.79,1.16},Dye(I%2?0xce7a34:0xe6a348),7,4);
    }
    M.Rod(Rim,Rim+OakUp*.45,4,3.95,Dye(0xffd48c),18);
    M.Rod(Rim+OakUp*.45,Rim+OakUp*.5,3.22,3.22,Dye(0x52231a),18);
    V Last=Rim+V(3.5*Side,0,0);
    for(int I=1;I<=8;++I){
        double A=UE_PI*I/8;
        V Next=Rim+V(Side*(2.65+.85*FMath::Cos(A)+2.6*FMath::Sin(A)),0,2.04*(FMath::Cos(A)-1));
        M.Rod(Last,Next,.48,.48,Dye(0xfac569),7);
        Last=Next;
    }
}

void TableForTwo(Clay& M)
{
    const V Top(0,-13,16);
    const Color Birch=Dye(0xe7ad66),Blue=Dye(0x298383),Cream=Dye(0xffefbe);
    for(double S:{-1.,1.}){
        V Seat=Top+V(16*S,1,-8);
        M.Rod(Seat-OakUp*8,Seat,3.8,3.2,Dye(0x865634),11);
        M.Rod(Seat,Seat+OakUp*1.5,4.6,4.4,Birch,14);
        for(double Y:{-5.,5.}){
            V Foot=Top+V(8*S,Y,-16);
            M.Rod(Foot,Foot+OakUp*15,1.3,1.6,Birch);
        }
    }
    EasedBoard(M,Top-OakUp,{11,0,0},{0,8,0},2,Birch);
    // A striped runner hangs over the near edge between the cups.
    M.Box(Top+OakUp*.14,{8,16.6,.28},Blue);
    M.Box(Top+V(0,8.15,-3.3),{8,.3,6.8},Blue);
    for(double S:{-1.,1.}){
        M.Box(Top+V(2.85*S,0,.3),{.64,16.6,.12},Cream);
        M.Box(Top+V(2.85*S,8.34,-3.3),{.64,.12,6.8},Cream);
        AcornCup(M,Top+V(S*6.7,2,0),S);
    }
    V Bud=Top+V(0,-3,.28);
    M.Egg(Bud+OakUp*3,{2.8,2.8,3.4},Blue,12,8);
    M.Rod(Bud+OakUp*5,Bud+OakUp*8,1.3,1.6,Blue,12);
    V Flower=Bud+V(1,2,17);
    M.Rod(Bud+OakUp*8,Flower,.3,.2,Dye(0x8ab039));
    for(int I=0;I<8;++I){
        FRotator R(I*45,0,0);
        M.Egg(Flower+R.Vector()*2.4,{1.8,.55,.92},Cream,8,4,R);
    }
    M.Egg(Flower+OakOut*.5,{1.55,.85,1.55},Dye(0xffac1f));
}

void OakLeafDoor(Clay& M)
{
    // Cut seven vertical boards to one arch. Coordinates here are relative
    // to the hinge pin, with the painted surface facing positive Y.
    const Color Paint=Dye(0x237574),Iron=Dye(0x382d28),Gold=Dye(0xf4bd55);
    auto Edge=[](int I){
        double X=-21.+1.5*I;
        return V(X,-1,Spring+FMath::Sqrt(441.-X*X))-OakHinge;
    };
    V Depth=OakOut*2.4;
    for(int I=0;I<28;++I){
        V A=Edge(I),B=Edge(I+1),L(A.X,-1,.42),R(B.X,-1,.42);
        Color Hue=Lumber(Paint*float(.86+.11*((I/4)%3)),OakUp);
        M.Quad(L,A,B,R,Hue);
        M.Quad(L-Depth,R-Depth,B-Depth,A-Depth,Hue*.83f);
        M.Quad(A,A-Depth,B-Depth,B,Lumber(Hue*.68f,B-A));
        M.Quad(L,R,R-Depth,L-Depth,Hue);
        if(!I)M.Quad(L,L-Depth,A-Depth,A,Hue);
        if(I==27)M.Quad(R,B,B-Depth,R-Depth,Hue);
        if(I&&I%4==0)M.Rod(L,A,.22,.22,Dye(0x183e37),5);
    }
    for(double H:{8.,31.}){
        M.Rod({0,0,H-2.4},{0,0,H+2.4},1.25,1.25,Iron,10);
        M.Box({9,-.46,H},{18,1,2.8},Iron);
        M.Box({18,-.46,H},{3.2,1,3.2},Iron,FRotator(45,0,0));
        M.Box({22,-3.98,H},{38,1.2,3.4},Dye(0xb37a44));
        for(double X:{4.,12.,18.})M.Egg({X,.1,H},{.66,.43,.66},Gold);
    }
    // Brass drop ring and a painted sprig of oak leaves above the latch.
    V Pull(35,1,22);
    M.Egg(Pull-OakOut*1.5,{2.7,1.2,3.1},Iron,12,6);
    M.Egg(Pull,{1.62,1.32,1.62},Gold,12,6);
    V Last=Pull;
    for(int I=1;I<=18;++I){
        double A=2*UE_PI*I/18;
        V Next=Pull+V(3.3*FMath::Sin(A),.4,3.3*(FMath::Cos(A)-1));
        M.Rod(Last,Next,.63,.63,Gold);
        Last=Next;
    }
    M.Rod({22,-.88,36},{22,-.88,49},.42,.28,Gold);
    for(double S:{-1.,1.})for(int I=0;I<3;++I){
        V Leaf(22+S*(4.6-I),-.91,39+3.8*I);
        M.Egg(Leaf,{5.5-I,.21,1.32},Dye(0xc9d574),10,4,FRotator(27*S,0,0));
    }
}
}

void AWalker::OakHollow()
{
    V Sill=HollowSpot()+V(0,26,-27);
    Clay Hollow,Door;
    Hollow.Joinery=true;
    Door.Joinery=true;
    BarkFrame(Hollow);
    TableForTwo(Hollow);
    Hollow.Mount(Land->GetOwner(),Grain,Land)->SetRelativeLocation(Sill);
    OakLeafDoor(Door);
    auto* Leaf=Door.Mount(Land->GetOwner(),Grain,Land);
    Leaf->SetRelativeLocation(Sill+OakHinge);
    Parts.Add(TEXT("OakDoor"),Leaf);
}

void AWalker::ShowHollow()
{
    Parts.FindChecked(TEXT("OakDoor"))->SetRelativeRotation(FRotator(0,121*Ease(0,1,Day.Yard.Door),0));
}
