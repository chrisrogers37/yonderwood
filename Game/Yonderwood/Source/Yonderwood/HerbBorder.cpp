#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const V Upward(0,0,1);
V RadialHerb(double A){return {FMath::Cos(A),FMath::Sin(A),0};}

// Fold along the midrib. Older leaves bend under their own weight.
void HerbLeaf(Clay& Plants,V P,V Dir,double L,double Rise,Color C)
{
    V Side=Upward^Dir,Previous=P,OldEdge=P,OldLeft=P;
    for(int I=1;I<=5;++I){
        double T=I*.2;
        V Mid=P+L*(Dir*T+Upward*(T*Rise+.21*FMath::Sin(T*UE_PI)));
        double W=L*.174*FMath::Sin(UE_PI*T)*(I%2?1.:.85);
        V Edge=Mid+(Side+Upward*.31)*W,Left=Mid+(-Side+Upward*.23)*W;
        if(I==1){
            Plants.Tri(P,Mid,Edge,C);
            Plants.Tri(P,Left,Mid,C*.83f);
        }else if(I==5){
            Plants.Tri(Previous,Mid,OldEdge,C);
            Plants.Tri(OldLeft,Mid,Previous,C*.83f);
        }else{
            Plants.Quad(Previous,Mid,Edge,OldEdge,C);
            Plants.Quad(OldLeft,Left,Mid,Previous,C*.83f);
        }
        Previous=Mid; OldEdge=Edge; OldLeft=Left;
    }
}

void Marigold(Clay& Plants,V P,FRandomStream& G)
{
    const V Lean=RadialHerb(G.FRand()*UE_PI*2.);
    V Mid=P+Lean*2.+Upward*15.;
    V Bloom=Mid+Lean*G.FRandRange(1.,9.)+Upward*G.FRandRange(9.,26.);
    Color Green=Dye(0x548047,G.FRandRange(.65,1.14));
    Plants.Rod(P-Upward,Mid,.37,.27,Green,5);
    Plants.Rod(Mid,Bloom,.27,.16,Green,5);
    for(int I=0;I<7;++I)
        HerbLeaf(Plants,P+(Mid-P)*(.11*I),RadialHerb(I*2.4+Lean.X),16.-I*1.15,.25+I*.06,Green);
    V N=(Upward+Lean*.43).GetSafeNormal(),U=N^Lean,Across=N^U;
    const Color Gold=Dye(G.FRand()>.34?0xf7a02a:0xffca46);
    for(int I=0;I<22;++I){
        double A=2.4*I,Size=G.FRandRange(3.75,4.75)*(I<13?1.:.71);
        V R=U*FMath::Cos(A)+Across*FMath::Sin(A),Side=N^R;
        V M=Bloom+R*(.65*Size)+N*.36;
        V End=Bloom+R*Size+N*(I<13?.55:1.57);
        Color C=Gold*float(.77+I*.018);
        Plants.Tri(Bloom,M-Side*.74,M+Side*.74,C);
        Plants.Quad(M-Side*.74,End-Side*.52,End+Side*.52,M+Side*.74,C);
    }
    Plants.Egg(Bloom,{1.44,1.44,.96},Dye(0x954109),9,4);
    for(int I=0;I<9;++I)Plants.Egg(Bloom+Upward*.54+RadialHerb(.698*I)*1.12,V(.35),Dye(0xe47a10),4,2);
}

void Hyssop(Clay& Plants,V P,FRandomStream& G)
{
    Color Leaf=Dye(0x447053,G.FRandRange(.74,1.13));
    for(int I=0;I<7;++I){
        V Axis=RadialHerb(2.4*I+P.Y),Side=Upward^Axis;
        V Top=P+Axis*G.FRandRange(3.,19.)+Upward*G.FRandRange(36.,69.);
        Plants.Rod(P-Upward,Top,.44,.18,Leaf,5);
        for(int J=0;J<6;++J){
            V M=FMath::Lerp(P,Top,.08+.104*J);
            for(int S:{-1,1}){
                // Young pairs point up. The older leaves arch outward
                // and show the paler underside of their folded tips.
                const V D=Side*double(S),Across=Axis*(1.6*S);
                const V Ridge=M+D*6.2+Upward*(5.9+.45*J);
                const V Tip=M+D*11.+Upward*(6.3+1.1*J);
                const V Edge=Ridge-Upward*.74;
                Plants.Tri(M,Edge+Across,Ridge,Leaf*.84f);
                Plants.Tri(M,Ridge,Edge-Across,Leaf);
                Plants.Tri(Ridge,Edge+Across,Tip,Leaf*1.08f);
                Plants.Tri(Ridge,Tip,Edge-Across,Leaf*1.23f);
            }
        }
        for(int J=0;J<16;++J){
            double T=J/16.;
            V Flower=Top-Upward*(T*15.)+RadialHerb(2.4*J)*(.5+T);
            Plants.Egg(Flower,{.86+T*.57,.95,1.7},Dye(J%3?0x68498d:0x9986bf,G.FRandRange(.88,1.23)),5,3,FRotator(12,J*137.,0));
        }
    }
}

// A banded shell on the cap, with its much smaller companion following.
void Snail(Clay& M,V Foot,double S)
{
    const Color Body=Dye(0x98815a),Eye=Dye(0x382a24);
    M.Egg(Foot+V(0,0,.63)*S,V(1.55,4.65,.91)*S,Body);
    V Head=Foot+V(0,-4.,2.15)*S;
    M.Rod(Foot+V(0,-2.,.7)*S,Head,1.4*S,1.02*S,Body);
    M.Egg(Head,V(1.06*S),Body);
    for(double I:{-1.,1.}){
        V Tip=Head+V(I*1.06,-1.24,1.68)*S;
        M.Rod(Head,Tip,.22*S,.13*S,Body,6);
        M.Egg(Tip,V(.225*S),Eye,7,4);
    }
    V C=Foot+V(0,0,3.02)*S;
    M.Egg(C,V(1.97,2.7,2.46)*S,Dye(0xb36931),19,11);
    auto Coil=[C,S](double T){
        double R=T*.96,A=T*13.8;
        return C+S*V(-1.99*FMath::Sqrt(1-R*R),2.7*R*FMath::Cos(A),2.46*R*FMath::Sin(A));
    };
    for(int I=0;I<42;++I)
        M.Rod(Coil(I/42.),Coil((I+1)/42.),.13*S,.14*S,I%5?Eye:Dye(0xf5c57b),5);
}
}

void AWalker::HerbBorder()
{
    // Follow the west fence on its road side, clear of every vegetable row.
    Clay Plants,Edge;
    FRandomStream G(Map.Seed+5471);
    const V Cap=Valley::At({-1400,-2720},66.);
    EasedBoard(Edge,Cap,{9.,0,0},{0,10.,0},4.,Dye(0x906045));
    Snail(Edge,Cap+V(-3.3,-2.,2.),1.);
    Snail(Edge,Cap+V(1.,5.,2.),.63);
    for(int I=0;I<21;++I){
        const double Y=-2702.+I*49.;
        auto Ground=[&](double X,double Offset){return Valley::At({X,Y+Offset});};
        V P=Ground(-1437+G.FRandRange(-4.,4.),0);
        Edge.Egg(P-V(0,0,2),{18.,G.FRandRange(18.,28.),G.FRandRange(6.,11.)},
                 Surface(Dye(I%2?0x79644f:0x695f54,G.FRandRange(.85,1.34)),.5f),9,4);
        if(I%4==3)continue;
        for(int J=0;J<5;++J)
            Marigold(Plants,Ground(-1427.+G.FRandRange(-4.,9.),J*8.-15.),G);
        if(I%3!=1)Hyssop(Plants,Ground(-1410.,G.FRandRange(-14.,16.)),G);
    }
    for(int I=0;I<18;++I){
        auto P=Valley::At({-1380.+I*12.,G.FRandRange(-2748.,-2733.)});
        if(I%5==0)Hyssop(Plants,P,G);
        else Marigold(Plants,P,G);
    }
    Plants.Finish(.24f);
    Plants.Mount(Land->GetOwner(),Wind,Land);
    Edge.Mount(Land->GetOwner(),Grain,Land);
}
