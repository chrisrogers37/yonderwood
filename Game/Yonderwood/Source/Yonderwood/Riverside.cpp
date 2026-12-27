#include "Evening.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
using namespace Glenoran;
const FName Drift[]={TEXT("RiverDriftA"),TEXT("RiverDriftB"),TEXT("RiverDriftC")};

// Pool supplies the moving highlights. Leave more green in the shallows
// and bend the deep blue channel independently of the two banks.
void Reach(Clay& Water)
{
    constexpr int Rows=32;
    for(int I=0;I<=180;++I){
        double X=-16500.+30*I;
        double NearY=Bank(X),FarY=FarBank(X);
        for(int J=0;J<=Rows;++J){
            double Y=FMath::Lerp(NearY-100,FarY+100,J/double(Rows));
            double Depth=FMath::Min(Y-NearY,FarY-Y);
            double Eddy=Wave(X*3,Y*6);
            auto C=FMath::Lerp(Dye(0x679078),Dye(0x194354),float(Ease(0,360,Depth+52*Eddy)));
            int K=Water.Add({X,Y,WaterZ},{0,0,1},C*float(1.+.12*Eddy));
            if(I&&J){
                Water.Face(K-Rows-2,K-1,K);
                Water.Face(K-Rows-2,K,K-Rows-1);
            }
        }
    }
}

// Curved, broken pressure waves on the upstream faces. Flecks released
// from the shoulders trail away in the faster, deeper part of the river.
void Riffle(Clay& Spray,Clay (&Foam)[UE_ARRAY_COUNT(Drift)],FRandomStream& G,Point P,double R)
{
    V Base(P,WaterZ);
    for(int Band=0;Band<3;++Band){
        double Radius=R*(1.05+.18*Band);
        for(int J=-9;J<9;++J){
            if(G.FRand()<.16*Band)continue;
            auto Arc=[&](double A,double Width){
                return Base+V(FMath::Cos(A),.73*FMath::Sin(A),0)*(Radius+Width)+V(0,0,.55);
            };
            double T=J*.215,D=G.FRandRange(1,3.4)/(Band+1);
            Spray.Quad(Arc(T,0),Arc(T,D),Arc(T+.215,D*.6),Arc(T+.215,0),
                       Dye(Band?0x73a9a4:0xb7d5c8,G.FRandRange(.67,1.16)));
        }
    }
    for(int S:{-1,1})for(int J=0;J<24;++J){
        double D=G.FRandRange(0,1);
        V Q=Base+V(-D*R*1.7,S*(.86*R+G.FRandRange(-6,9)-D*D*.46*R),G.FRandRange(-1,.6));
        Foam[J%UE_ARRAY_COUNT(Drift)].Egg(Q,{G.FRandRange(2,11),G.FRandRange(.8,2.7),.72},
                      Dye(J%2?0x97c9bc:0xc1ded2),5,3);
    }
}

// Rounded shoulders, a dark wet seam, and broken facets on the crown.
void RiverStone(Clay& Rocks,FRandomStream& G,V Foot,double R,double Rise)
{
    constexpr int Sides=10;
    V Edge[Sides];
    for(int J=0;J<Sides;++J){
        double A=J*2*UE_PI/Sides;
        Edge[J]=V(FMath::Cos(A),.73*FMath::Sin(A),0)*(R*G.FRandRange(.86,1.09));
    }
    V Ring[Sides];
    double Levels[]={-.6,.04,.28,.71,.94};
    double Width[]={.78,1.,.96,.77,.45};
    double Tilt=G.FRandRange(-.15,.15);
    uint32 Rock=G.FRand()>.5?0x776958:0x635f5c;
    for(int I=0;I<UE_ARRAY_COUNT(Levels);++I){
        V Next[Sides];
        for(int J=0;J<Sides;++J){
            V Side=Edge[J]*Width[I];
            Next[J]=Foot+Side+V(.12*R*Levels[I],0,Rise*Levels[I]+Tilt*Side.X+G.FRandRange(-.04,.04)*Rise);
            if(!I)Next[J].Z=FMath::Min(Next[J].Z,Valley::Height(XY(Next[J]))-6);
        }
        for(int J=0;J<Sides;++J){
            int K=(J+1)%Sides;
            if(I){
                double Shade=Next[J].Z<WaterZ+7?.49:.71+.07*I;
                Rocks.Quad(Ring[J],Ring[K],Next[K],Next[J],Dye(Rock,Shade*G.FRandRange(.82,1.12)));
            }
            if(I==UE_ARRAY_COUNT(Levels)-1)
                Rocks.Tri(Next[J],Next[K],Foot+V(.14*R,0,Rise),Dye(Rock,G.FRandRange(.91,1.15)));
        }
        for(int J=0;J<Sides;++J)Ring[J]=Next[J];
    }
}

// A low fork over the water with sprays of long, drooping willow leaves.
void Willow(Clay& Bark,Clay& Crown,FRandomStream& G,Point P,double H,double Lean)
{
    V Base=Valley::At(P),Up(0,0,H),Bend(.093*H*FMath::Sin(P.X*.053),Lean*H,0);
    V Fork=Base+.23*Up+.48*Bend;
    Color Wood=Dye(0x574734);
    uint32 Sunlit=H>650?0x798d45:H>500?0x6d8438:0x809752;
    Bark.Rod(Base-.08*Up,Fork,.066*H,.043*H,Wood,10);
    for(int I=0;I<7;++I){
        V Out=FRotator(0,I*137.5,0).Vector(),Side(-Out.Y,Out.X,0);
        V Foot=Valley::At(P+XY(Out)*(.19*H),-8);
        Bark.Rod(Base+.09*Up+.14*Bend,Foot,.042*H,.008*H,Wood);
        double Spread=G.FRandRange(.17,.38);
        V Joint=Fork+Up*G.FRandRange(.19,.37)+Out*(Spread*.44*H)+Bend*.42;
        V Tip=Joint+Up*G.FRandRange(.13,.30)+Out*(Spread*.55*H);
        Bark.Rod(Fork,Joint,.033*H,.021*H,Wood);
        Bark.Rod(Joint,Tip,.022*H,.009*H,Wood);
        for(int J=0;J<8;++J){
            V Ray=FRotator(0,J*137.5+I*29,0).Vector();
            V Bud=Tip+Ray*(H*G.FRandRange(.06,.22))+Up*G.FRandRange(-.05,.15);
            Bark.Rod(Tip,Bud,.011*H,.004*H,Wood,5);
            for(int K=0;K<5;++K){
                V Fan=Ray*G.FRandRange(.03,.135)+Side*G.FRandRange(-.1,.1);
                V Start=Bud;
                double Length=G.FRandRange(.13,.42);
                Color Tint=Dye(I%3?Sunlit:0x496636,G.FRandRange(.72,1.22));
                for(int L=1;L<=6;++L){
                    double T=L/6.;
                    V End=Bud+Fan*(H*(2*T-T*T))+Up*(.16*T-(Length+.16)*T*T);
                    V Across=FRotator(0,L*63+K*49,0).Vector()*H*(.043-.022*T);
                    V Mid=(Start+End)*.5;
                    Color Leaf=Surface(Tint*float(.78+.36*T),float(T*.84));
                    Crown.Quad(Start,Mid-Across,End-Up*.034,Mid+Across*.53,Leaf);
                    Crown.Tri(Start,Mid+Across,End+Across*.92-Up*.045,Leaf);
                    Start=End;
                }
            }
        }
    }
}

void Sedge(Clay& Leaves,FRandomStream& G,Point P,double Height)
{
    V Root=Valley::At(P,-5);
    for(int I=0;I<12;++I){
        V D=FRotator(0,I*137.5+G.FRandRange(-20,20),0).Vector();
        V Edge(-D.Y,D.X,0);
        double S=I/12.;
        double Rise=Height*G.FRandRange(.76,1.1);
        V A=Root+D*(Height*.12*S);
        V B=A+D*(Rise*.27*S)+V(0,0,Rise*(.61-.27*S));
        V Tip=B+D*(Rise*(.08+.25*S))+V(0,0,Rise*(.48-.54*S));
        V W=Edge*(Height*.021+.58);
        Color Green=Dye(I%5?0x627735:0x9e963e,G.FRandRange(.63,1.19));
        V Normal=(W^(B-A)).GetSafeNormal();
        int K=Leaves.Add(A-W,Normal,Surface(Green*.68f,0));
        Leaves.Add(A+W,Normal,Surface(Green*.68f,0));
        Leaves.Add(B+W*.7,Normal,Surface(Green,.17f));
        Leaves.Add(B-W*.7,Normal,Surface(Green,.17f));
        Leaves.Add(Tip,Normal,Surface(Green*1.31f,.5f));
        Leaves.Face(K,K+1,K+2); Leaves.Face(K,K+2,K+3); Leaves.Face(K+3,K+2,K+4);
    }
    if(Height<65)return;
    for(int I=0;I<3;++I){
        V Stem(G.FRandRange(-23,23),G.FRandRange(-24,24),Height*G.FRandRange(.87,1.45));
        Leaves.Rod(Root,Root+Stem*1.07,.86,.41,Surface(Dye(0x877637),.18f),5);
        Leaves.Rod(Root+Stem*.8,Root+Stem,1.95,1.4,Surface(Dye(0x744129),.18f),6);
    }
}

void Wildflowers(Clay& Flowers,FRandomStream& G,Point P)
{
    uint32 Tint=G.FRand()>.6?0xf0aa32:0xf6e5c4;
    for(int I=0;I<6;++I){
        V Base=Valley::At(P+Point(G.FRandRange(-25,25),G.FRandRange(-16,16)),-4);
        V Head=Base+V(G.FRandRange(-10,10),G.FRandRange(-10,10),G.FRandRange(32,59));
        Flowers.Rod(Base,Head,.54,.32,Surface(Dye(0x657138),.17f),4);
        for(int K=0;K<7;++K){
            V D=FRotator(0,K*360./7+I*17,0).Vector(),Across(-D.Y,D.X,0);
            V Mid=Head+D*3+V(0,0,.92);
            Flowers.Quad(Head,Mid-Across*1.5,Head+D*5.3+V(0,0,2.5),Mid+Across*1.5,Surface(Dye(Tint),.17f));
        }
        Flowers.Egg(Head+V(0,0,.83),{1.95,1.95,1.45},Surface(Dye(0xe78a18),.17f),6,3);
    }
}

void Verges(Clay& Leaves,FRandomStream& G)
{
    const auto& Path=Lane();
    for(int I=1;I<Path.Num();++I){
        Point D=Path[I]-Path[I-1],Along=D.GetSafeNormal(),Across(-Along.Y,Along.X);
        for(int Side:{-1,1})for(double T=0;T<D.Size();T+=G.FRandRange(25,65)){
            Point P=Path[I-1]+Along*T+Across*(Side*G.FRandRange(137,313));
            if(P.Y<930)continue;
            for(int J=0;J<6;++J){
                Point Q=P+Point(G.FRandRange(-56,56),G.FRandRange(-44,44));
                if(Valley::TrailDistance(Q,Path)>111)Sedge(Leaves,G,Q,G.FRandRange(14,41));
            }
            if(G.FRand()<.27)Wildflowers(Leaves,G,P);
        }
    }
}

void Shingle(Clay& Stones,Clay& Leaves,FRandomStream& G)
{
    for(bool Far:{false,true})for(double X=-15810;X<-11820;X+=G.FRandRange(83,191)){
        auto At=[&](double Offset,double Inland){
            double U=X+Offset;
            return Point(U,Far?FarBank(U)+Inland:Bank(U)-Inland);
        };
        for(int J=0;J<34;++J){
            Point P=At(G.FRandRange(-85,85),G.FRandRange(-13,84));
            double R=G.FRandRange(1.8,11.5);
            Stones.Egg(Valley::At(P,-.65),{R,.68*R,.41*R},
                       Dye(J%2?0x8a7c68:0x625f58,G.FRandRange(.56,1.26)),7,4,FRotator(0,G.FRandRange(0,180),0));
        }
        if(!Far&&FMath::Abs(X+13850)<285)continue;
        int Count=G.RandRange(5,15);
        for(int J=0;J<Count;++J){
            Point P=At(G.FRandRange(-82,82),G.FRandRange(-24,160));
            Sedge(Leaves,G,P,G.FRandRange(26,109));
        }
        if(G.FRand()<.51)Wildflowers(Leaves,G,At(0,134));
    }
}
}

void AWalker::Riverside()
{
    using namespace Glenoran;
    auto* Root=Land->GetOwner();
    FRandomStream G(60591);
    Clay Water,Stones,Understory,Bark,Crown,Spray,Foam[UE_ARRAY_COUNT(Drift)];
    Reach(Water);
    // Small groups leave a quiet pool in front of the open shelf.
    struct RockSite {double X,Across,Radius;};
    const RockSite Riffles[]={{-15300,.36,89},{-15160,.38,51},{-14380,.69,61},
        {-14290,.64,40},{-14195,.59,27},{-13600,.32,36},{-13537,.35,19},
        {-13070,.61,84},{-12960,.52,38},{-12400,.28,68}};
    for(auto [X,T,R]:Riffles){
        Point P(X,FMath::Lerp(Bank(X),FarBank(X),T));
        RiverStone(Stones,G,V(P,WaterZ),R,R*G.FRandRange(.45,.85));
        Riffle(Spray,Foam,G,P,R);
    }
    // Slabs framing the shingle, with a broad flat stone by the landing.
    auto Slab=[&](double X,double Inland,double R,double H){
        Point P(X,Inland<0?FarBank(X)-Inland:Bank(X)-Inland);
        RiverStone(Stones,G,Valley::At(P),R,H);
        Map.Block(P,2*R,1.46*R);
    };
    Slab(-14740,115,118,94); Slab(-14610,66,62,48);
    Slab(-14183,164,91,42); Slab(-14251,78,43,24);
    Slab(-13534,54,63,39); Slab(-13350,106,81,57);
    Slab(-14668,-76,93,72); Slab(-14534,-32,60,40);
    Slab(-13784,-114,145,87); Slab(-13615,-46,73,52); Slab(-13510,-73,52,33);
    Slab(-12654,-103,163,109);

    auto Tree=[&](double X,double Inland,double Height){
        Point P(X,Inland<0?FarBank(X)-Inland:Bank(X)-Inland);
        Willow(Bark,Crown,G,P,Height,Inland<0?-.14:.12);
        Map.Block(P,.13*Height,.16*Height);
    };
    Tree(-15820,106,730); Tree(-15960,-121,860); Tree(-15300,-272,550);
    Tree(-14545,257,620); Tree(-14335,-167,690); Tree(-14117,-303,420);
    Tree(-13271,-142,535); Tree(-13041,-214,805); Tree(-13234,217,566);
    Tree(-11975,139,718); Tree(-11725,-114,647); Tree(-12064,-258,490);
    Verges(Understory,G);
    Shingle(Stones,Understory,G);
    Water.Mount(Root,Pool,Land,false);
    Stones.Mount(Root,Grain,Land);
    Bark.Mount(Root,Grain,Land);
    Crown.Mount(Root,Wind,Land);
    Understory.Mount(Root,Wind,Land,false);
    Spray.Mount(Root,Lit,Land,false);
    for(int I=0;I<UE_ARRAY_COUNT(Drift);++I)
        Parts.Add(Drift[I],Foam[I].Mount(Root,Lit,Land,false));
    ShowRiver();
}

void AWalker::ShowRiver()
{
    // Sink each sheet beneath the water before wrapping it back upstream.
    for(int I=0;I<UE_ARRAY_COUNT(Drift);++I){
        double T=FMath::Fmod(Day.Time*.47+double(I)/UE_ARRAY_COUNT(Drift),1.);
        double Lift=Ease(0,.2,T)*Ease(1.,.67,T);
        Parts.FindChecked(Drift[I])->SetRelativeLocation({-121*T,3*FMath::Sin(7*T),-2.+3.5*Lift});
    }
}
