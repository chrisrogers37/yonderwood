#pragma once
#include "Clay.h"
#include "StockLane.h"
#include "Glenoran.h"
#include "LandscapeGrid.h"

namespace Farm::VergeLife
{
using LandscapeGrid::Soil;

inline bool Grass(Point P,const Valley& Map)
{
    // Limit roots to these two corridors. Leave a full frond's clearance
    // at the fence ends, stone walls, kingfisher posts and road margins.
    if(P.X< -12000){
        if(P.Y<970||P.Y>3040||P.Y>Glenoran::Bank(P.X)-440)return false;
        if((P-Point(-14304,2335)).SizeSquared()<Sq(105))return false;
        Point D=Point(-.354,.935).GetSafeNormal(),Q=P-Point(-13605,973);
        if((Q|D)>-125&&(Q|D)<530&&FMath::Abs(FMath::Abs(Q|Point(D.Y,-D.X))-245)<85)return false;
    }else{
        if(P.Y> -360||StockLane::YardEdge(P)<160||StockLane::Distance(P)<158)return false;
        if(P.Y> -1190&&P.Y< -750&&(FMath::Abs(P.X+9930)<85||FMath::Abs(P.X+9380)<85))return false;
    }
    return Map.Path(P)>158&&Valley::CreekSide(P)>275&&Valley::Lake(P)>200;
}

// Uneven, low moss cushions with a dark buried rim. The fallen leaves
// share the local slope but fold slightly upwards along their midrib.
inline void Duff(Clay& Still,const Soil& S,FRandomStream& G)
{
    V N=S.Normal,D=S.Along(G.FRand()*2*UE_PI),Side=N^D;
    double R=G.FRandRange(13,29);
    int Cap=Still.Add(S.Foot+N*(R*.35),N,Dye(0x849044,G.FRandRange(.7,1.14)));
    for(int K=0;K<7;++K){
        double A=2*UE_PI*K/7.;
        V Ray=D*FMath::Cos(A)+Side*(.72*FMath::Sin(A));
        Still.Add(S.Foot+Ray*(R*G.FRandRange(.78,1.21))-N*2,
                  (N+Ray*.72).GetSafeNormal(),Dye(0x374a21));
    }
    for(int K=0;K<7;++K)Still.Face(Cap,Cap+1+K,Cap+1+(K+1)%7);
    for(int K=0;K<3;++K){
        V Axis=S.Along(G.FRand()*2*UE_PI);
        Soil Leaf(XY(S.Foot+Axis*(R+G.FRandRange(4,19))));
        V A=Leaf.Foot+Leaf.Normal*.55;
        double Length=G.FRandRange(4,8);
        V L=Leaf.Along(G.FRand()*2*UE_PI)*Length,W=(Leaf.Normal^L)*.42;
        V B=A+Leaf.Normal*1.3;
        Color Tint=Dye(K==0?0xbb833f:0x88532c,G.FRandRange(.75,1.15));
        Still.Tri(A-L,A-W,B,Tint);
        Still.Tri(B,A-W,A+L,Tint);
        Still.Tri(A-L,B,A+W,Surface(Tint*.77f,1));
        Still.Tri(B,A+L,A+W,Surface(Tint*.77f,1));
    }
}

// All flexible blades begin at weight zero. Give the pinnate fronds a
// shared curved spine so their paired leaflets move together in the breeze.
inline void Tuft(Clay& Moving,const Soil& S,FRandomStream& G,bool Fern,bool Flower,uint32 Petal)
{
    V N=S.Normal,Up=(N+V(0,0,.6)).GetSafeNormal(),Root=S.Foot-N*1.3;
    double Angle=G.FRand()*2*UE_PI;
    double Height=G.FRandRange(19,42);
    for(int K=0;K<(Fern?5:8);++K){
        V D=S.Along(Angle+K*2.4),Side=N^D;
        double H=Height*G.FRandRange(.6,1.1);
        Color Tint=Dye(Fern?(K%2?0x679643:0x487835):(K%3?0x92a744:0xb6ad51),G.FRandRange(.73,1.12));
        V Base=Root+D*G.FRandRange(0,4);
        V Tip=Base+(Up*(Fern?.62:1.)+D*(Fern?1.04:.51))*H;
        V Bend=Base+(Up*(Fern?.69:.63)+D*(Fern?.44:.16))*H;
        V W=Side*(Fern?1.1:.87);
        V Light=(N+D*.5).GetSafeNormal();
        int I=Moving.Add(Base-W,Light,Surface(Tint*.28f,0));
        Moving.Add(Base+W,Light,Surface(Tint*.28f,0));
        Moving.Add(Bend-W*.64,Light,Surface(Tint*.84f,.17f));
        Moving.Add(Bend+W*.64,Light,Surface(Tint*.84f,.17f));
        Moving.Add(Tip,Light,Surface(Tint,.48f));
        Moving.Face(I,I+2,I+1);
        Moving.Face(I+1,I+2,I+3);
        Moving.Face(I+2,I+4,I+3);
        if(!Fern)continue;
        for(int J=1;J<=5;++J){
            double T=J/6.;
            auto Spine=[&](double F){return F<.5?Base+(Bend-Base)*(2*F):Bend+(Tip-Bend)*(2*F-1);};
            auto Weight=[](double F){return float(F<.5?.34*F:.17+.62*(F-.5));};
            V A=Spine(T),B=Spine(T+.14);
            V Spread=Side*(H*.21*FMath::Sin(T*UE_PI));
            int Leaf=Moving.Add(A,N,Surface(Tint*.65f,Weight(T)));
            Moving.Add(B,N,Surface(Tint,Weight(T+.14)));
            for(int Sign:{-1,1})
                Moving.Add(B+Spread*Sign+D*(H*.065),N,Surface(Tint*1.18f,Weight(T+.14)));
            Moving.Face(Leaf,Leaf+2,Leaf+1);
            Moving.Face(Leaf,Leaf+1,Leaf+3);
        }
    }
    if(!Flower)return;
    V Head=Root+Up*(Height+9);
    V Side=S.Along(Angle)*.52;
    Color Stem=Dye(0x678333);
    int I=Moving.Add(Root-Side,N,Surface(Stem,0));
    Moving.Add(Root+Side,N,Surface(Stem,0));
    Moving.Add(Head+Side*.55,N,Surface(Stem,.58f));
    Moving.Add(Head-Side*.55,N,Surface(Stem,.58f));
    Moving.Face(I,I+1,I+2);
    Moving.Face(I,I+2,I+3);
    int Heart=Moving.Add(Head,N,Surface(Dye(0xe4a332),.58f));
    for(int K=0;K<5;++K){
        V Ray=S.Along(Angle+K*2*UE_PI/5.);
        V Tip=Head+Ray*3.7+N*1.2;
        V Edge=(N^Ray)*1.55;
        int L=Moving.Add(Tip-Edge,N,Surface(Dye(Petal),.58f));
        Moving.Add(Tip+Edge,N,Surface(Dye(Petal),.58f));
        Moving.Face(Heart,L,L+1);
    }
}

inline void Scatter(Clay& Still,Clay& Moving,const Valley& Map)
{
    // Overlapping drifts behind the painted returns, around the woodland
    // bend, then out into the light at the gate and on the river walk.
    struct Drift {Point Center; double Width,Length; bool Wood;};
    const Drift Patches[]={
        {{-9960,-582},240,160,true},{{-10100,-910},161,312,true},
        {{-10200,-1340},215,283,true},{{-9890,-1540},140,229,true},
        {{-9270,-805},197,245,true},{{-9120,-1160},203,320,true},
        {{-9270,-1660},155,230,true},{{-9650,-2180},241,292,true},
        {{-8890,-2440},149,272,false},{{-9420,-2770},169,309,true},
        {{-9660,-3220},217,170,false},{{-8890,-3230},214,166,false},
        {{-14130,1150},226,203,true},{{-13255,1330},221,325,false},
        {{-13440,1640},242,288,false},{{-14415,1660},248,261,true},
        {{-14530,2000},232,314,false},{{-13680,2110},256,306,false},
        {{-14560,2520},215,230,true},{{-13498,2650},238,272,false},
        {{-14190,2830},188,210,false}
    };
    FRandomStream G(Map.Seed+7139),Detail(Map.Seed+7140);
    for(const Drift& Patch:Patches){
        uint32 Petal=G.FRand()<.52?0xffefd0:0xb39be5;
        for(int J=0;J<9;++J){
            double Angle=G.FRand()*2*UE_PI,Radius=FMath::Sqrt(G.FRand());
            Point Center=Patch.Center+Point(Patch.Width*FMath::Cos(Angle),Patch.Length*FMath::Sin(Angle))*Radius;
            bool Fern=Patch.Wood&&G.FRand()<.48;
            bool Bloom=!Patch.Wood&&G.FRand()<.38;
            for(int K=0;K<6;++K){
                double A=G.FRand()*2*UE_PI;
                Point P=Center+Point(FMath::Cos(A),FMath::Sin(A))*G.FRandRange(0,93);
                if(!Grass(P,Map))continue;
                Soil S(P);
                if(S.Normal.Z<.43)continue;
                if(Patch.Wood&&K%2==0)Duff(Still,S,Detail);
                Tuft(Moving,S,Detail,Fern&&K<3,Bloom&&K<4,Petal);
            }
        }
    }
}
}
