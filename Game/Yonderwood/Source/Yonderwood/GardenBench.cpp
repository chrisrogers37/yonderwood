#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Sweep a bevelled section along the grain. The crest rises between the posts.
// On the seat the two polished hollows are deepest on the middle board.
void BenchBoard(Clay& Oak,V Center,double Span,Color Stain,bool Crest,double Wear=0)
{
    const V Across=Crest?V(0,0,-1):V(0,1,0),Face=Crest?V(0,1,0):V(0,0,1);
    V Previous[8];
    constexpr int Steps=32;
    for(int I=0;I<=Steps;++I){
        const double X=Span*(2.*I/Steps-1);
        const double Polish=Wear*(1-Ease(0,31,FMath::Abs(FMath::Abs(X)-34)));
        const double Rise=Crest?8*(1-Ease(0,49,FMath::Abs(X))):0;
        const double A=-(Crest?8.:6.8)-Rise,B=Crest?8.:6.8,H=2.2-Polish;
        const V P=Center+V(X,0,0);
        const Point Profile[]={{A+.8,H},{B-.8,H},{B,H-.8},{B,-1.7},
                               {B-.5,-2.2},{A+.5,-2.2},{A,-1.7},{A,H-.8}};
        V Ring[8];
        for(int J=0;J<8;++J)Ring[J]=P+Across*Profile[J].X+Face*Profile[J].Y;
        for(int J=0;J<8;++J){
            const int K=(J+1)%8;
            const float Gain=J==0?1+.45*Polish:J==1||J==7?1.32f:.73f;
            if(I)Oak.Quad(Previous[J],Ring[J],Ring[K],Previous[K],Lumber(Stain*Gain,{1,0,0}));
            if(!I)Oak.Tri(P,Ring[J],Ring[K],Surface(Stain*.73f,.8f));
            if(I==Steps)Oak.Tri(P,Ring[K],Ring[J],Surface(Stain*.73f,.8f));
        }
        for(int J=0;J<8;++J)Previous[J]=Ring[J];
    }
}

// The same little bee as the lantern hood, here in dark oak and honey-coloured ash.
void BeeInlay(Clay& Oak,V P)
{
    const Color Ash=Surface(Dye(0xd8a763),.1f),Dark=Surface(Dye(0x472b1b),.1f);
    for(double S:{-1.,1.}){
        const V Wing=P+V(S*3.6,0,2);
        const FRotator Angle(S*32,0,0);
        Oak.Egg(Wing,{3.8,.31,1.98},Dark,12,6,Angle);
        Oak.Egg(Wing+V(0,.16,0),{3.38,.26,1.52},Ash,12,6,Angle);
        Oak.Rod(P+V(0,.08,4),P+V(S*1.8,.08,6),.23,.14,Dark,5);
    }
    Oak.Egg(P+V(0,.15,-1),{2.12,.42,4.3},Ash,12,8);
    Oak.Egg(P+V(0,.22,3),{1.65,.43,1.65},Dark);
    for(double H:{-2.5,0.})Oak.Egg(P+V(0,.22,H),{2.15,.46,.55},Dark);
}

void Wildflowers(Clay& Leaves,FRandomStream& G,Point Bed,double Height)
{
    const V Z(0,0,1);
    for(int I=0;I<7;++I){
        const int First=Leaves.Points.Num();
        const V Base=Valley::At(Bed+Point(G.FRandRange(-12,12),G.FRandRange(-14,14)),-2);
        const V Out=FRotator(0,I*137.5,0).Vector();
        const double H=Height*G.FRandRange(.65,1.08);
        const V Bend=Base+Z*(H*.6)+Out*3,Tip=Base+Z*H+Out*9;
        const Color Green=Dye(I%2?0x6c813d:0x567334);
        Leaves.Rod(Base,Bend,.38,.32,Green,5);
        Leaves.Rod(Bend,Tip,.32,.21,Green,5);
        for(int J=0;J<5;++J){
            const V Axis=FRotator(0,137.5*J+32*I,0).Vector();
            const V Stem=FMath::Lerp(Base,Bend,J*.18);
            const V End=Stem+Axis*G.FRandRange(9,18)+Z*G.FRandRange(4,11);
            const V Rib=(Stem+End)*.5+Z*4,Side=(Z^Axis)*2.8;
            Leaves.Tri(Stem,Rib+Side,End,Green);
            Leaves.Tri(Stem,End,Rib-Side,Green*.78f);
        }
        const Color Petal=Dye(I%3?0xffedcb:0xa6a1df,G.FRandRange(.83,1.06));
        const V Normal=(Z+Out*.52+V(0,.38,0)).GetSafeNormal();
        const V U=(Normal^Out).GetSafeNormal(),W=Normal^U;
        for(int J=0;J<9;++J){
            const double Angle=2*UE_PI*J/9;
            const V D=U*FMath::Cos(Angle)+W*FMath::Sin(Angle);
            const V Side=(Normal^D)*.91;
            const V Rim=Tip+D*G.FRandRange(2.8,4.2)+Normal*.74;
            Leaves.Quad(Tip,Rim-Side,Rim+D*.84,Rim+Side,Petal);
        }
        Leaves.Egg(Tip+Normal*.45,{1.34,1.34,.94},Dye(0xe8a032),7,4);
        for(int J=First;J<Leaves.Points.Num();++J)
            Leaves.Colors[J].A=.44f*Ease(0,H,Leaves.Points[J].Z-Base.Z);
    }
}
}

void AWalker::GardenBench()
{
    const V Seat=BenchSpot();
    FRandomStream G(Map.Seed+781);
    Clay Oak,Blooms;
    const Color Frame=Dye(0x785137),Peg=Surface(Dye(0x533421),.8f);
    for(double Side:{-1.,1.}){
        const V End=Seat+V(Side*70,0,0);
        auto Foot=[&](double Y){return Valley::At(XY(End)+Point(0,Y),-5);};
        Hew(Oak,G,Foot(17),End+V(0,16,18),9,9,Frame);
        Hew(Oak,G,Foot(-20),End+V(0,-34,47),11,10,Frame);
        EasedBoard(Oak,End+V(0,-4,-9),{0,24,0},{0,0,5},7,Frame);
        EasedBoard(Oak,End+V(0,-4,20),{0,26,0},{5.5,0,0},5,Dye(0xa57b51));
        // Proud through-tenons in the back posts and pegs in the armrests.
        for(double H:{13.,33.}){
            const V Tenon=End+V(Side*5,H==13?-28:-31,H);
            Oak.Box(Tenon,{4,3.4,6.5},Surface(Dye(0xb78a58),.8f));
            Oak.Rod(Tenon,Tenon+V(Side*2.35,0,0),.86,.82,Peg);
        }
        Oak.Rod(End+V(0,16,22),End+V(0,16,22.7),1.1,1,Peg);
        Oak.Rod(End+V(0,17,-9),End+V(0,22,-9),1.3,1.1,Peg);
    }
    EasedBoard(Oak,Seat+V(0,15,-9),{70,0,0},{0,0,4.9},5.4,Dye(0x80593b));
    EasedBoard(Oak,Seat+V(0,-4,-29),{70,0,0},{0,0,4},5,Frame);
    for(double X:{-70.,70.})
        EasedBoard(Oak,Seat+V(X,-4,-29),{0,21,0},{0,0,4.5},6,Frame);
    EasedBoard(Oak,Seat+V(0,-28,13),{70,0,0},{0,0,5.4},4,Dye(0x8b6041));
    BenchBoard(Oak,Seat+V(0,-31,33),70,Dye(0x966b46),true);
    BeeInlay(Oak,Seat+V(0,-28.8,37));
    BenchBoard(Oak,Seat+V(0,-12,-2.2),82,Dye(0x906b4d),false,.46);
    BenchBoard(Oak,Seat+V(0,2.5,-2.2),82.5,Dye(0xa27c56),false,.88);
    BenchBoard(Oak,Seat+V(0,17,-2.2),82,Dye(0x99724e),false,.31);
    Oak.Mount(Land->GetOwner(),Grain,Land);
    Map.Block(XY(Seat)+Point(0,-8),166,64);

    Wildflowers(Blooms,G,XY(Seat)+Point(-98,-19),54);
    Wildflowers(Blooms,G,XY(Seat)+Point(-87,14),35);
    Wildflowers(Blooms,G,XY(Seat)+Point(97,2),42);
    Blooms.Mount(Land->GetOwner(),Wind,Land,false);
}
