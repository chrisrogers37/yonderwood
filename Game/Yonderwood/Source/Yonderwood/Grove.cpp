#include "Evening.h"
#include "RiverSite.h"
#include "StockLane.h"
#include "LandscapeGrid.h"
#include "Clay.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
// Broad slabs broken along a common bedding plane. Keep the large blocks
// in the same places as the boundary stones used for player movement.
void Crag(Clay& M,V B,V Extent,Color Stone)
{
    FRandomStream Fault(int32(B.Y+3*B.X));
    constexpr int Sides=13;
    V Edge[Sides];
    for(int I=0;I<Sides;++I){
        double A=I*2*UE_PI/Sides;
        V D(FMath::Cos(A),FMath::Sin(A),0);
        Edge[I]=D*Extent*Fault.FRandRange(.88,1.04);
    }
    V Lean=V(.13,-.08,0)*Extent;
    V Previous[Sides];
    double Rise[]={-.61,.06,.12,.38,.43,.68,.74,.9,1.};
    double Width[]={1.,1.,.95,.89,.84,.79,.74,.68,.56};
    for(int J=0;J<9;++J){
        V Ring[Sides];
        for(int I=0;I<Sides;++I){
            V P=Edge[I]*(Width[J]+Fault.FRandRange(-.025,.025))+Lean*Rise[J];
            P.Z=Extent.Z*Rise[J]+P.Y*.14+P.X*.07+Fault.FRandRange(-15,15);
            Ring[I]=B+P;
        }
        for(int I=0;I<Sides;++I){
            int K=(I+1)%Sides;
            if(J>0){
                auto Shade=Stone*float((J%2?.95:.74)*Fault.FRandRange(.8,1.14));
                M.Quad(Previous[I],Previous[K],Ring[K],Ring[I],Surface(Shade,.5f));
            }
            if(J==8)M.Tri(Ring[I],Ring[K],B+Lean+V(0,0,Extent.Z*1.02),Surface(Dye(0x707350),.5f));
        }
        for(int I=0;I<Sides;++I)Previous[I]=Ring[I];
    }
}

// A real jug on the post catches the light from either approach. The
// upper finger points down the lane, the lower one back to the bridge.
void PottersPost(Clay& Wood,Clay& Pot,FRandomStream& G,V Base)
{
    const V Up(0,0,1),Home(1,0,0),Lane(0,-1,0);
    Hew(Wood,G,Base-Up*14,Base+Up*151,16,16,Dye(0x70422d));
    EasedBoard(Wood,Base+Up*151,Lane*22,Home*21,6,Dye(0x895834));
    const Color Teal=Dye(0x167676),Ochre=Dye(0xe29339),Cream=Dye(0xffdea0);
    auto Finger=[&](V Face,V Along,double Z,Color Paint){
        V C=Base+Up*Z+Face*10+Along*10;
        EasedBoard(Wood,C,Along*46,Up*16,6,Dye(0x72402b));
        auto At=[&](double X,double H,double Depth=3.55){return C+Along*X+(Along^Face)*H+Face*Depth;};
        Pot.Quad(At(-43,-13,3.1),At(-43,13,3.1),At(43,13,3.1),At(43,-13,3.1),Paint);
        Pot.Quad(At(-6,-3),At(-6,3),At(21,3),At(21,-3),Cream);
        Pot.Tri(At(21,-11),At(21,11),At(39,0),Cream);
        for(int S:{-1,1})Pot.Egg(At(-10,S*9),V(1.15),Dye(0x412f22),7,4);
    };
    Finger(Home,Lane,130,Teal);
    Finger(Lane,Home,91,Dye(0x623728));
    // Red roof and glowing window on the cottage side.
    V Door=Base+Up*87+Lane*13.5-Home*15;
    Pot.Box(Door,{18,1,13},Cream);
    Pot.Box(Door+Lane*.6,{6,1,7},Ochre);
    Pot.Tri(Door+Home*14+Up*6,Door+Up*16,Door-Home*14+Up*6,Dye(0xe05930));
    V Foot=Base+Up*154;
    auto Band=[&](double A,double B,double R,double T,Color C){
        Pot.Rod(Foot+Up*A,Foot+Up*B,R,T,C,24);
    };
    Band(0,4,14,14,Teal);
    Band(4,15,14,22,Ochre);
    Band(15,25,22,23,Teal);
    Band(18,20,22.5,22.7,Cream);
    Band(25,33,23,19,Ochre);
    Band(33,39,19,10,Ochre);
    Band(39,50,10,11,Teal);
    Band(50,54,14,14,Ochre);
    Band(54,54.3,11,11,Dye(0x46291e));
    V Last=Foot+Up*46-Lane*9;
    for(int I=1;I<=12;++I){
        double T=I/12.;
        V Next=Foot+Up*(46-22*T)-Lane*(9+11*T+16*FMath::Sin(T*UE_PI));
        Pot.Rod(Last,Next,3.4,3.4,Teal);
        Last=Next;
    }
}

// The ochre wheel reads from the bridge. The return finger carries
// the red roof and lit doorway used at the potter's turn.
void MillPost(Clay& Wood,Clay& Paint,FRandomStream& G,V Base)
{
    const V Up(0,0,1),Bridge(1,0,0),Lane(0,1,0);
    const Color Cream=Dye(0xffe7af),Gold=Dye(0xffb439),Oak=Dye(0x714527);
    Hew(Wood,G,Base-Up*16,Base+Up*182,17,17,Oak);
    EasedBoard(Wood,Base+Up*183,Lane*16,Bridge*16,7,Dye(0x99623a));
    auto Finger=[&](V Face,V Along,double Height,Color Tint){
        V C=Base+Up*Height+Face*11+Along*16;
        EasedBoard(Wood,C,Along*60,Up*26,7,Oak);
        C+=Face*3.7;
        V H=Face^Along;
        Paint.Quad(C-Along*57-H*23,C+Along*57-H*23,C+Along*57+H*23,C-Along*57+H*23,Tint);
        C+=Face*.5;
        Paint.Quad(C+Along*6-H*4,C+Along*30-H*4,C+Along*30+H*4,C+Along*6+H*4,Cream);
        Paint.Tri(C+Along*30-H*14,C+Along*53,C+Along*30+H*14,Cream);
        return C-Along*27;
    };
    V Hub=Finger(Bridge,Lane,147,Dye(0x16475a));
    V Last=Hub+Lane*17;
    for(int I=1;I<=16;++I){
        double A=I*UE_PI/8;
        V Radial=Lane*FMath::Cos(A)+Up*FMath::Sin(A);
        V Rim=Hub+Radial*17;
        Paint.Rod(Last,Rim,2.2,2.2,Gold);
        if(I%2==0){
            Paint.Rod(Hub,Rim,1.55,1.55,Cream);
            Paint.Rod(Rim,Rim+Radial*5,3,3,Gold);
        }
        Last=Rim;
    }
    Paint.Rod(Hub,Hub+Bridge*5,5,5,Gold,12);
    V House=Finger(Lane,Bridge,86,Dye(0x473328));
    Paint.Box(House-Up*5,{29,1,20},Cream);
    Paint.Box(House-Up*9+Lane,{10,1,12},Gold);
    Paint.Tri(House+Bridge*21+Up*5,House-Bridge*21+Up*5,House+Up*20,Dye(0xf36532));
}

// Only dress the walking corridor. Keep the two carved signs and their
// approaches clear, including trees from the older forest scatter.
bool TrailTree(const Valley& Map,Point P)
{
    if((P-Point(-6055,-614)).Size()<800 || (P-Point(-14240,-928)).Size()<800)return false;
    return StockLane::Distance(P)<720 || Map.Path(P)<660;
}

// Flute the foot into the bank. Each rib meets its own ground height,
// including the downhill side where a flat end cap could show through.
void FlutedTrunk(Clay& Wood,V Base,V Top,double R,double End,Color Bark,FRandomStream& Detail)
{
    constexpr int Sides=12;
    const V Up(0,0,1);
    const double Phase=Detail.FRandRange(0,360);
    const V Bend=FRotator(0,Phase,0).Vector()*R*.13;
    V Foot[Sides],Waist[Sides],High[Sides],Rim[Sides];
    for(int I=0;I<Sides;++I){
        const V Out=FRotator(0,Phase+I*30,0).Vector();
        const V Low=Base+Out*R*Detail.FRandRange(1.09,I%3==0?1.63:1.23);
        Foot[I]=V(XY(Low),Valley::Bed(XY(Low))-32);
        Waist[I]=Base+Out*R*Detail.FRandRange(.91,1.09)+Up*R*Detail.FRandRange(1.4,2.1);
        High[I]=FMath::Lerp(Base,Top,.54)+Bend+Out*(R*.46+End*.54);
        Rim[I]=Top+Out*End;
    }
    for(int I=0;I<Sides;++I){
        const int J=(I+1)%Sides;
        Color Strip=Bark*Detail.FRandRange(.74,1.35);
        if(Wood.Joinery)Strip=Lumber(Strip,Up);
        Wood.Quad(Foot[I],Foot[J],Waist[J],Waist[I],Surface(Strip*.74f,Strip.A));
        Wood.Quad(Waist[I],Waist[J],High[J],High[I],Strip);
        Wood.Quad(High[I],High[J],Rim[J],Rim[I],Surface(Strip*1.09f,Strip.A));
        Wood.Tri(Top,Rim[I],Rim[J],Strip);
    }
}

// Overlapping, folded sprays break up the edge without opening holes in
// the old screening crowns. Only the ends move with the wind.
void LeafSpray(Clay& Leaves,V Start,V Tip,V Wing,Color Tint)
{
    V Mid=FMath::Lerp(Start,Tip,.56)+V(0,0,Wing.Size()*.46);
    int Root=Leaves.Add(Start,V(0,0,1),Surface(Tint*.63f,.08f));
    Leaves.Add(Mid-Wing,V(0,0,1),Surface(Tint*.89f,.41f));
    Leaves.Add(Mid,V(0,0,1),Surface(Tint*1.17f,.36f));
    Leaves.Add(Mid+Wing,V(0,0,1),Surface(Tint,.46f));
    Leaves.Add(Tip-Wing*.69,V(0,0,1),Surface(Tint*.93f,.83f));
    Leaves.Add(Tip+(Tip-Start)*.21,V(0,0,1),Surface(Tint*1.12f,.95f));
    Leaves.Add(Tip+Wing*.47,V(0,0,1),Surface(Tint,.81f));
    Leaves.Face(Root,Root+1,Root+2);
    Leaves.Face(Root,Root+2,Root+3);
    Leaves.Face(Root+1,Root+4,Root+2);
    Leaves.Face(Root+4,Root+5,Root+2);
    Leaves.Face(Root+2,Root+5,Root+6);
    Leaves.Face(Root+2,Root+6,Root+3);
}

void Pine(Clay& Wood,Clay& Needles,V Base,double H,FRandomStream& G,bool NearPath=false,bool Close=false)
{
    FRandomStream Detail(int32(Base.X*41+Base.Y*17));
    if(Close)FlutedTrunk(Wood,Base,Base+V(0,0,H*.98),H*.028,3,Dye(0x76543c),Detail);
    else Wood.Rod(Base-V(0,0,40),Base+V(0,0,H*.98),H*.028,3,Dye(0x68503c),NearPath?11:6);
    const Color Bloom=Dye(Detail.FRand()<.5?0x426341:0x3a6654);
    // Preserve the layout stream independently of the extra branch detail.
    FRandomStream Twigs(int32(H*100));
    const int Count=7;
    for(int J=0;J<Count;++J)
    {
        double T=J/double(Count), Radius=(.21-.145*T)*H;
        double Height=H*(.20+.105*J);
        V Top=Base+V(0,0,Height+H*.29);
        for(int K=0;K<=16;++K)
        {
            double A=2*UE_PI*K/16.+J*.61;
            double R=Radius*(K%2?.66:1.)*G.FRandRange(.82,1.15);
            V P=Base+V(R*FMath::Cos(A),R*FMath::Sin(A),Height+(K%2?H*.055:0)+G.FRandRange(-12,12));
            auto C=Dye(J>4?0x42735b:J>2?0x32604a:0x284e42,G.FRandRange(.76,1.38));
            if(!K)continue;
            V Out(FMath::Cos(A),FMath::Sin(A),0),Across(-Out.Y,Out.X,0);
            V Tip=P+Out*(Radius*Twigs.FRandRange(-.06,.22))+V(0,0,H*Twigs.FRandRange(-.044,.105));
            if(NearPath)
            {
                if(Tip.Z-Base.Z<242)continue;
                V Shoulder=Base+V(0,0,Height+.113*H);
                V Stem=FMath::Lerp(Shoulder,Tip,.69)-V(0,0,H*.023);
                if(K%2)Wood.Rod(Shoulder,Stem,H*.0046,1.5,Dye(0x614732),5);
                for(int N=0;N<6;++N)
                {
                    double F=.24+.119*N;
                    V Sprig=FMath::Lerp(Shoulder,Tip,F)-V(0,0,H*.016*FMath::Sin(F*UE_PI));
                    double L=(.32-.19*F)*Radius;
                    for(int S:{-1,1})
                    {
                        V End=Sprig+Across*(S*L*Twigs.FRandRange(.66,1.35))+Out*(L*1.07)-V(0,0,L*Twigs.FRandRange(.62,1.66));
                        V Spine=FMath::Lerp(Sprig,End,.61)+V(0,0,L*.23);
                        V Spread=(Across-Out*S)*(.29*L);
                        Color Shade=C*Twigs.FRandRange(.77,1.29);
                        Needles.Quad(Sprig,Spine-Spread,End,Spine+Spread,Surface(Shade,.48));
                        Needles.Tri(Spine-Spread,End+Spread*.91-V(0,0,L*.52),Spine+Spread*.28,Surface(Shade*.85f,.84));
                        Needles.Tri(Spine,End-Spread*1.22-V(0,0,L*.23),Spine+Spread,Surface(Shade*1.18f,.74));
                    }
                }
                continue;
            }
            V Fork=Top*.32+Tip*.68+V(0,0,-H*.044);
            if(Close && J<3 && K%3==0){
                if(J==0)Wood.Rod(Base+V(0,0,Height+H*.12),Fork,H*.004,1.3,Dye(0x79563a),3);
                for(int Side:{-1,1}){
                    double L=Radius*Detail.FRandRange(.19,.34);
                    V Start=FMath::Lerp(Fork,Tip,Detail.FRandRange(.04,.48));
                    V End=Start+Out*L*.79+Across*(Side*L*.73)-V(0,0,L*Detail.FRandRange(.48,1.06));
                    V Wing=(Across-Out*(Side*.72))*(L*.41);
                    LeafSpray(Needles,Start,End,Wing,(C+Bloom)*Detail.FRandRange(.49,.78));
                }
            }
            V Span=Across*(Radius*.24);
            Needles.Tri(Top,Fork-Span,Fork+Span,C*.77f);
            Needles.Tri(Fork-Span,Tip,Fork+Span,C);
            for(int I:{-1,1}){
                V End=Fork+Span*I*1.47+Out*(.11*Radius)-V(0,0,H*Twigs.FRandRange(.017,.086));
                Needles.Tri(Top*.37+Fork*.63,End,Tip*.62+Fork*.38,C*Twigs.FRandRange(.75,1.35));
            }
        }
    }
}

// Asymmetric fans catch light along their tips. This detail stream must
// never move a tree or obstacle when the amount of foliage changes.
void LeafFans(Clay& M,V P,double Scale,Color Tint,FRandomStream& Stream,int Count)
{
    for(int I=0;I<Count;++I)
    {
        V Out=FRotator(0,137.5*I+Stream.FRandRange(-24,24),0).Vector();
        V Left(-Out.Y,Out.X,0);
        double H=Stream.FRandRange(-.43,.86);
        V Origin=P+V(0,0,Scale*H);
        V Crown=Origin+Out*Scale*.57+V(0,0,Scale*.23);
        V End=Origin+Out*Scale*Stream.FRandRange(.83,1.31)-V(0,0,.12*Scale);
        V Edge=Left*Scale*.43;
        Color Hue=Tint*float(.89+.32*H);
        int K=M.Add(Origin,V(0,0,1),Surface(Hue*.55f,.08f));
        M.Add(Crown-Edge,V(0,0,1),Surface(Hue,.52f));
        M.Add(Crown,V(0,0,1),Surface(Hue*1.24f,.42f));
        M.Add(Crown+Edge,V(0,0,1),Surface(Hue,.58f));
        M.Add(End-Edge*.7,(Out+V(0,0,1)).GetSafeNormal(),Surface(Hue*.87f,.96f));
        M.Add(End+Out*Scale*.09,(Out+V(0,0,1)).GetSafeNormal(),Surface(Hue,.94f));
        M.Add(End+Edge*.51,(Out+V(0,0,1)).GetSafeNormal(),Surface(Hue*.73f,.76f));
        M.Face(K,K+1,K+2); M.Face(K,K+2,K+3);
        M.Face(K+1,K+4,K+2); M.Face(K+1,K+5,K+2); M.Face(K+2,K+6,K+3);
        M.Face(K+2,K+5,K+3);
    }
}

void PottersLane(Clay& Edge,Clay& Flowers,FRandomStream& G,const TArray<Point>& Spur)
{
    // A broken border of low fieldstones and daisies ends where the yard opens.
    for(int I=1;I<=2;++I){
        Point Along=(Spur[I]-Spur[I-1]).GetSafeNormal();
        Point Across(-Along.Y,Along.X);
        for(int S:{-1,1})for(double D=I==1?180:18;D<(Spur[I]-Spur[I-1]).Size();D+=G.FRandRange(24,39)){
            Point P=Spur[I-1]+Along*D+Across*(S*G.FRandRange(80,98));
            if(G.FRand()<.68){
                Color Stone=Dye(G.FRand()<.4?0xa58f76:0x817968,G.FRandRange(.74,1.25));
                Edge.Egg(Valley::At(P,-2),{G.FRandRange(8,13),G.FRandRange(11,18),G.FRandRange(5,12)},Stone,8,5);
            }
            V Base=Valley::At(P+Across*(S*G.FRandRange(22,57)),-2);
            LeafFans(Flowers,Base+V(0,0,6),G.FRandRange(10,19),Dye(0x718338),G,7);
            if(G.FRand()<.5)continue;
            for(int J=0;J<3;++J){
                V Head=Base+V(G.FRandRange(-12,12),G.FRandRange(-12,12),G.FRandRange(23,42));
                Edge.Rod(Base,Head,.67,.41,Dye(0x657638),5);
                for(int K=0;K<7;++K){
                    FRotator Tilt(27,K*(360./7.)+J*29,0);
                    Edge.Egg(Head+Tilt.Vector()*3,{3.4,1.8,.6},Dye(J?0xffecc4:0xffae38),6,3,Tilt);
                }
                Edge.Egg(Head+V(0,0,1),{2.3,2.3,1.6},Dye(0xe7851d),7,4);
            }
        }
    }
}

void MillLane(Clay& Edge,Clay& Flowers,FRandomStream& G,const TArray<Point>& Route)
{
    // Cart-worn grit, with small ears of barley amongst the leaves at the verge.
    for(int I=2;I<Route.Num()-1;++I){
        Point Segment=Route[I]-Route[I-1],Along=Segment.GetSafeNormal();
        Point Across(-Along.Y,Along.X);
        for(int S:{-1,1})for(double D=12;D<Segment.Size();D+=G.FRandRange(24,43)){
            Point P=Route[I-1]+Along*D;
            if(P.Y< -640 || P.Y>600)continue;
            Point Track=P+Across*(S*G.FRandRange(34,62));
            Edge.Egg(Valley::At(Track,-1),{7,5,2.8},Dye(0xd4b58c,G.FRandRange(.64,1.15)),6,4);
            V Root=Valley::At(P+Across*(S*G.FRandRange(95,128)),-3);
            LeafFans(Flowers,Root+V(0,0,10),G.FRandRange(14,25),Dye(0x77893e),G,8);
            if(G.FRand()>.33)continue;
            for(int J=0;J<4;++J){
                V Head=Root+V(G.FRandRange(-15,15),G.FRandRange(-13,13),G.FRandRange(35,58));
                V Rise=(Head-Root).GetSafeNormal();
                Edge.Rod(Root,Head,.71,.53,Dye(0x958841),5);
                for(int K=0;K<7;++K){
                    V Grain=Head+Rise*(K*1.6)+V(0,K%2?1:-1,0);
                    Edge.Egg(Grain,{1.5,1.3,2.5},Dye(K%2?0xf6cc70:0xc78c39),5,3);
                    Edge.Rod(Grain,Grain+Rise*9+V(0,K%2?3:-3,0),.31,.04,Dye(0xffe29a),4);
                }
            }
        }
    }
    // Low cobbles at the waterline, leaving the race itself to the wheel.
    for(double Y=135;Y<1230;Y+=G.FRandRange(21,43)){
        Point P(Valley::Stream(Y)-G.FRandRange(139,163),Y);
        double R=G.FRandRange(11,26);
        V Rock(P,Valley::Water(P)-2);
        Edge.Egg(Rock,{R,R*1.32,R*.76},Dye(0x817c6c,G.FRandRange(.63,1.12)),8,5);
        if(G.FRand()<.52)
            LeafFans(Flowers,Valley::At(P-Point(31,0),5),G.FRandRange(14,25),Dye(0x719447),G,8);
    }
}

// Keep the original hollow, bark ribs and buttress roots at the landmark.
// Only the crown changes. The rest of the forest still draws from G.
void HollowOak(LivingCanopy& DetailLayer,Clay& Wood,Clay& Leaves,V P,FRandomStream& G)
{
    const auto Shape=Canopy::Form(Canopy::Species::Oak,1.03);
    const double K=Shape.ForkHeight/250.;
    FRandomStream Detail(int32(P.X*13+P.Y*11));
    const V Offset(-21*K,13*K,Shape.ForkHeight);
    const V Fork=P+Offset;
    Wood.Rod(P-V(0,0,35),Fork,Shape.BaseRadius,Shape.ForkRadius,Dye(0x63452e));
    for(int I=0;I<13;++I)
    {
        V Radial=FRotator(0,27.7*I,0).Vector();
        V Lower=Valley::At(XY(P+Radial*69),23);
        V Root=Valley::At(XY(P+Radial*Detail.FRandRange(131,257)),-5);
        Wood.Rod(Lower,Root,Detail.FRandRange(18,35),5,Dye(0x543b27),9);
        Wood.Rod(Lower,P+Radial*39+V(0,0,Detail.FRandRange(90,260)),31,6,Dye(0x644e36),8);
        for(int N=0;N<4;++N)
        {
            V Ridge=FRotator(0,7*N,0).RotateVector(Radial);
            V Low=P+Ridge*(40*K)+V(0,0,Detail.FRandRange(7,62));
            V High=Fork+Ridge*22*K;
            V Middle=FMath::Lerp(Low,High,.48)+V(Ridge.Y,-Ridge.X,0)*Detail.FRandRange(-6,6);
            Color Bark=Dye(0x604732,Detail.FRandRange(.65,1.21));
            Wood.Rod(Low,Middle,Detail.FRandRange(3,8),4,Bark,6);
            Wood.Rod(Middle,High,4,2,Bark,6);
        }
    }
    Canopy::AdvanceBroadleaf(G,true);
    DetailLayer.Plant(Wood,Leaves,Canopy::At(Shape,{{P.X,P.Y,P.Z},0},
        {Offset.X,Offset.Y,Offset.Z},"farm.woodland","hollow-oak"));
}

void Broadleaf(Clay& Wood,Clay& Canopy,V P,double S,FRandomStream& G,bool Close)
{
    double K=S;
    FRandomStream Detail(int32(P.X*13+P.Y*11));
    V Fork=P+V(-21,13,250)*K;
    FRandomStream BarkDetail(int32(P.X*41+P.Y*17));
    if(Close)FlutedTrunk(Wood,P,Fork,41*K,23*K,Dye(0x755338),BarkDetail);
    else Wood.Rod(P-V(0,0,35),Fork,41*K,23*K,Dye(0x63452e));
    auto LeafColor=[&](){return Dye(0x587737,G.FRandRange(.68,1.25));};
    for(int J=0;J<6;++J)
    {
        double T=J*2.399;
        double D=153*G.FRandRange(.6,1.15);
        V End=P+V(FMath::Cos(T)*D,FMath::Sin(T)*D,G.FRandRange(350,540))*K;
        V Mid=(End+Fork)*.5+V(0,0,-55);
        if(Close)Mid+=V(-FMath::Sin(T),FMath::Cos(T),0)*BarkDetail.FRandRange(-34,34);
        Wood.Rod(Fork,Mid,16*K,12*K,Dye(0x5f4530),6);
        Wood.Rod(Mid,End,12*K,6*K,Dye(0x71513c),6);
        LeafFans(Canopy,End,139*K,LeafColor(),Detail,12);
        for(int N=0;N<5;++N)
        {
            V Q=End+G.VRand()*K*121;
            auto C=LeafColor();
            if(N<2)Wood.Rod(End,Q,4*K,1.3,Dye(0x59402b),5);
            LeafFans(Canopy,Q,68*K,C,Detail,5);
        }
    }
}

// A multi-stem river alder. A solid, lobed inner crown keeps distant
// rooftops from flickering through the lighter leaves on the outside.
void Alder(Clay& Wood,Clay& Leaves,V Base,double H,FRandomStream& G,bool Close=false)
{
    const V Up(0,0,1);
    V Fork=Base+Up*H*.27;
    FRandomStream Detail(int32(Base.X*41+Base.Y*17));
    if(Close)FlutedTrunk(Wood,Base,Fork,H*.032,H*.022,Dye(0x72523c),Detail);
    else Wood.Rod(Base-Up*42,Fork,H*.032,H*.022,Dye(0x564632),9);
    const Color Green=Dye(G.FRand()<.5?0x4c7139:0x5b783c,G.FRandRange(.76,1.15));
    for(int I=0;I<8;++I){
        V Ray=FRotator(0,I*137.5,0).Vector();
        double F=I/7.;
        V Crown=Base+Up*H*(.40+.39*F)+Ray*H*(.18-.16*F);
        double R=H*G.FRandRange(.152,.213);
        Wood.Rod(Fork,Crown,H*.013,H*.006,Dye(0x645239),7);
        Color Shade=Green*float(.62+.39*F);
        Leaves.Egg(Crown,{R,R*.97,R*1.21},Surface(Shade,.14f),9,6);
        if(Close)for(int J=0;J<8;++J){
            V Out=FRotator(0,J*45+I*73+Detail.FRandRange(-14,14),0).Vector();
            double Drop=Detail.FRandRange(.12,.78);
            V Start=Crown+Out*(R*.68)-Up*(R*Drop);
            V Tip=Start+Out*(R*Detail.FRandRange(.38,.67))-Up*(R*.23);
            LeafSpray(Leaves,Start,Tip,(Up^Out)*(R*.26),Shade*Detail.FRandRange(1.19,1.77));
        }
        for(int J=0;J<8;++J){
            V Dir=FRotator(G.FRandRange(-48,69),J*45+I*13,0).Vector();
            LeafFans(Leaves,Crown+Dir*R*.89,R*.56,Shade*1.24f,G,8);
        }
    }
}

void Roadside(Clay& Edge,Clay& Leaves,FRandomStream& G,const TArray<Point>& Road,bool Branch=false)
{
    // Ferns, small slate outcrops and gravel break up the long climb.
    for(int I=1;I<Road.Num();++I){
        Point Segment=Road[I]-Road[I-1],Along=Segment.GetSafeNormal();
        Point Across(-Along.Y,Along.X);
        for(int S:{-1,1})for(double D=12;D<Segment.Size();D+=G.FRandRange(25,58)){
            Point P=Road[I-1]+Along*D;
            if(P.X< -11800 || (Branch && (P.Y< -3400 || P.Y> -470)))continue;
            Point Shoulder=P+Across*(S*G.FRandRange(98,167));
            V Base=Valley::At(Shoulder,-2);
            // Preserve the roadside draws but leave the fork free of rocks and ferns.
            Clay Skip;
            bool Opening=!Branch && StockLane::Distance(Shoulder)<135;
            LeafFans(Opening?Skip:Leaves,Base+V(0,0,10),G.FRandRange(16,31),Dye(0x5c7c39),G,8);
            if(G.FRand()<.28){
                double R=G.FRandRange(12,32);
                (Opening?Skip:Edge).Egg(Base,{R,R*.87,R*.69},Dye(0x847e6d,G.FRandRange(.69,1.16)),8,4);
            }
            V Pebble=Valley::At(P+Across*(S*G.FRandRange(21,65)),-1);
            Edge.Egg(Pebble,{6,4,2.8},Dye(0xb29d80,G.FRandRange(.75,1.22)),6,3);
        }
    }
}
}
void AWalker::Grove()
{
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+3);
    // The original grove skips the meadow down to Y=-6560. Beyond it,
    // test the original stream before discarding trees in the new channel.
    auto OldBank=[](Point P){
        return FMath::Abs(P.X-Valley::OriginalStream(P.Y))-(P.Y<7800?145:0);
    };
    Clay Wood,Canopy;
    Wood.Joinery=true;
    CanopyDetail.Bind(Land,Wind);
    HollowOak(CanopyDetail,Wood,Canopy,Valley::At({-3460,-5380}),G);
    Map.Block({-3460,-5380},120,120);
    for(int I=0;I<1420;++I)
    {
        Point P(G.FRandRange(-9300,9250),G.FRandRange(-13200,13200));
        bool Rim=FMath::Abs(P.Y)>10800||P.X>7100;
        bool Forest=P.X>1370 || (P.X>-2390&&(P.Y<-5850||P.Y>1050));
        if(!Rim&&!Forest&&G.FRand()>.066)continue;
        if(P.X< -2160&&P.Y>-6560&&P.Y<2000)continue;
        if(P.X<1200 && P.X> -3000 && P.Y> -5130&&P.Y<930)continue;
        if(P.X<2360&&P.X>600&&P.Y> -4350&&P.Y<580)continue;
        double BankDistance=P.Y< -5550?OldBank(P):Valley::CreekSide(P);
        if(Valley::Lake(P)<125||BankDistance<210||Map.Path(P)<155)continue;
        if((P-Map.Berry).Size()<630)continue;
        if(FMath::Abs(P.Y-(-2984-(P.X+500)*.69))<400&&P.X<5160&&P.X>400)continue;
        // Consume the original random draws in the clearing, without a
        // trunk through the path-side flower bed or an invisible blocker.
        const bool Clearing=Sq((P.X+1080)/1020.)+Sq((P.Y+6000)/940.)<1. || (P.Y< -5550 && Valley::CreekSide(P)<210) || (P-FlowerBanks[0]).Size()<358
            || (P.X> -6150 && P.X< -3380 && P.Y>=2000 && P.Y<2580);
        Clay Offstage;
        auto& Trunk=Clearing?Offstage:Wood;
        auto& LeavesMesh=Clearing?Offstage:Canopy;
        const V Foot=LandscapeGrid::FarBankWeight(P)>0?LandscapeGrid::Soil(P).Foot:Valley::At(P);
        if(G.FRand()<.73)Pine(Trunk,LeavesMesh,Foot,G.FRandRange(560,1280),G,Map.Path(P)<410,TrailTree(Map,P));
        else Broadleaf(Trunk,LeavesMesh,Foot,G.FRandRange(.86,1.3),G,TrailTree(Map,P));
        if(Clearing)continue;
        if(P.X<8000&&FMath::Abs(P.Y)<12000)Map.Block(P,54,54);
        if(Wood.Points.Num()>124000){
            Wood.Mount(Root,Grain,Land); Canopy.Mount(Root,Wind,Land);
            Wood=Clay();Wood.Joinery=true;Canopy=Clay();
        }
    }
    // A short wooded threshold between the farm and the meadow. Keep the
    // garden trail and the sightline to the first white flowers unobstructed.
    FRandomStream Fringe(Map.Seed+676);
    // Names stay attached to the original sites, including rejected ones.
    struct EdgeTree {const char* Name; Point Foot; bool Pine;};
    const EdgeTree Threshold[]={
        {"west-1",{-2160,-4230},true},{"west-2",{-2270,-4765},true},
        {"west-3",{-2300,-5410},true},{"west-4",{-2460,-6000},true},
        {"south",{-1980,-6630},false},{"east-1",{-1210,-4540},false},
        {"east-2",{-920,-4790},false},{"east-3",{-580,-4830},false},
        {"east-4",{-230,-5020},false},{"east-5",{-110,-5450},false},
        {"gate-1",{65,-5880},true},{"gate-2",{280,-5530},true}
    };
    for(const auto& Edge:Threshold){
        const Point P=Edge.Foot;
        if(Map.Path(P)<165||!Map.CanStand(P,42))continue;
        const V Base=Valley::At(P);
        const double Size=Edge.Pine ? Fringe.FRandRange(760,990) : Fringe.FRandRange(.8,1.04);
        const auto Shape=Canopy::Form(Edge.Pine ? Canopy::Species::Pine : Canopy::Species::Broadleaf,Size);
        const V Fork=Edge.Pine ? V(0,0,Shape.ForkHeight) : V(-21*Size,13*Size,Shape.ForkHeight);
        Wood.Rod(Base-V(0,0,Edge.Pine?40:35),Base+Fork,Shape.BaseRadius,Shape.ForkRadius,
                 Dye(Edge.Pine?0x68503c:0x63452e),Edge.Pine?6:8);
        if(Edge.Pine)Canopy::AdvancePine(Fringe);
        else Canopy::AdvanceBroadleaf(Fringe,false);
        CanopyDetail.Plant(Wood,Canopy,Canopy::At(Shape,{{Base.X,Base.Y,Base.Z},0},
            {Fork.X,Fork.Y,Fork.Z},"farm.threshold",Edge.Name));
        Map.Block(P,54,54);
    }
    if(!Wood.Points.IsEmpty()){Wood.Mount(Root,Grain,Land);Canopy.Mount(Root,Wind,Land);}
    // Test the original routes before drawing sizes, branches and ground
    // cover. Discard newly displaced meshes without shifting the seeds for
    // the rest of the valley, including colliders along the other trails.
    Valley Layout;
    Layout.Trails=Map.MeadowTrails();
    const auto& RiverLane=Map.Trail(TEXT("riverLane"));
    const auto& MillRoute=Map.Trail(TEXT("millRoute"));
    const auto& Spur=Map.Trail(TEXT("pottersSpur"));
    const auto& Road=Map.Trail(TEXT("villageRoad"));
    // Layer the south bank, leaving a broad gap for the village track.
    FRandomStream South(Map.Seed+85);
    Clay Bank, Boughs;
    // Clear trunks without changing the seeded branches beyond the bend.
    const Point HollowSite=XY(MouseSpot()),BellsSite=XY(ChimeSpot());
    auto ByCraft=[&](Point P){
        return (P-HollowSite).Size()<182 || (P-BellsSite).Size()<146;
    };
    auto SouthPine=[&](Point P,double H,bool Clear){
        Clay Offstage;
        Pine(Clear?Offstage:Bank,Clear?Offstage:Boughs,Valley::At(P),H,South,false,!Clear&&TrailTree(Map,P));
    };
    for(int I=0;I<270;++I)
    {
        Point P(South.FRandRange(-11200,-6530),South.FRandRange(-9950,8420));
        if(OldBank(P)<320 || Layout.Path(P)<445 || (P.X>-8400 && P.Y< -4200))continue;
        bool Clear=Valley::TrailDistance(P,Road)<315||Valley::CreekSide(P)<320||ByCraft(P)||StockLane::Clearing(P);
        SouthPine(P,South.FRandRange(380,990),Clear);
        if(!Clear && Map.CanStand(P,1))Map.Block(P,46,46);
    }
    for(int I=0;I<125;++I)
    {
        Point P(South.FRandRange(-9520,-8120),South.FRandRange(-10300,3450));
        if(Layout.Path(P)<250 || OldBank(P)<185)continue;
        bool Clear=Valley::TrailDistance(P,Road)<250||Valley::CreekSide(P)<185||ByCraft(P)||StockLane::Clearing(P);
        SouthPine(P,South.FRandRange(330,690),Clear);
        if(!Clear && Map.CanStand(P,1))Map.Block(P,38,38);
    }
    Bank.Mount(Root,Lit,Land);
    Boughs.Mount(Root,Wind,Land);
    // Shelter the farm behind two uneven bands of riverside woodland.
    // Leave the meadow trail, both bridge approaches and the mill yard open.
    FRandomStream Hills(Map.Seed+611);
    Clay Trunks,Crowns;
    auto MountStand=[&](){
        Trunks.Mount(Root,Lit,Land);
        Crowns.Mount(Root,Wind,Land);
        Trunks=Clay();
        Crowns=Clay();
    };
    auto Tree=[&](Point P,double H,bool Deciduous){
        if(Valley::CreekSide(P)<58 || Map.Path(P)<181)return;
        if(ByCraft(P)||StockLane::Clearing(P)){
            Clay Skip;
            if(Deciduous)Alder(Skip,Skip,Valley::At(P),H,Hills);
            else Pine(Skip,Skip,Valley::At(P),H,Hills);
            return;
        }
        const bool Close=TrailTree(Map,P);
        if(Deciduous)Alder(Trunks,Crowns,Valley::At(P),H,Hills,Close);
        else Pine(Trunks,Crowns,Valley::At(P),H,Hills,false,Close);
        if(P.X < -6380 && P.X > -11500 && Map.Path(P)<500)
            DressTrunk(Trunks,Crowns,P,H,Deciduous);
        if(Map.CanStand(P,1))Map.Block(P,H*.052,H*.052);
    };
    for(double Y=-420;Y<2230;Y+=174){
        double X=Valley::Stream(Y);
        Tree({X+Hills.FRandRange(233,273),Y},Hills.FRandRange(960,1180),true);
        Tree({X+Hills.FRandRange(300,407),Y+86},Hills.FRandRange(570,1210),false);
    }
    for(Point P:TArray<Point>{{-5390,-466},{-5110,-418},{-4860,-330},{-4650,-220},
                             {-4490,-90},{-4330,58},{-4120,187}}){
        Tree(P,Hills.FRandRange(945,1225),true);
        Tree(P+Point(-133,114),Hills.FRandRange(475,920),false);
    }
    // A second generation of alders fills the gap beneath the tall crowns
    // at bridge height. Beyond the turn, the player can see into the yard.
    for(Point P:TArray<Point>{{-5450,-585},{-5270,-555},{-5110,-256},
                             {-4890,-186},{-4630,-120},{-4480,45}})
        Tree(P,Hills.FRandRange(435,655),true);
    MountStand();
    // Woodland reclaims the old workshop clearing. The lane climbs into
    // taller timber on the saddle before opening onto the village green.
    for(int I=0;I<42;++I){
        Point P(Hills.FRandRange(-8000,-6310),Hills.FRandRange(-3690,-1150));
        Tree(P,Hills.FRandRange(570,1130),I%5==1);
    }
    for(int I=1;I<Road.Num();++I){
        Point Segment=Road[I]-Road[I-1],Along=Segment.GetSafeNormal();
        Point Across(-Along.Y,Along.X);
        for(int S:{-1,1})for(double D=65;D<Segment.Size();D+=Hills.FRandRange(158,284)){
            Point P=Road[I-1]+Along*D;
            if(P.X< -11500)continue;
            Tree(P+Across*(S*Hills.FRandRange(229,395)),Hills.FRandRange(650,1090),Hills.FRand()<.30);
            Tree(P+Across*(S*Hills.FRandRange(555,835)),Hills.FRandRange(635,1270),false);
        }
    }
    // Overlap the crowns on the shoulders of the two bends so the new
    // village roofs stay out of sight across the meadow and from the porch.
    for(Point P:TArray<Point>{{-7930,-3230},{-8090,-2840},{-8400,-2430},{-8630,-2070},
                             {-8850,-1580},{-9270,-1230},{-9560,-840},{-9980,-400},
                             {-10290,-210},{-10630,-295},{-11020,-430},{-8600,-286},
                             {-8820,-125},{-8930,140},{-9150,430},{-9390,640},
                             {-7910,-3490},{-8070,-2650},{-7930,-1870},{-7850,20},
                             {-8080,280},{-7760,-255}})
        Tree(P,Hills.FRandRange(830,1100),true);
    MountStand();
    for(int S:{-1,1})for(int I=0;I<22;++I){
        double Offset=S*Hills.FRandRange(2590,3150);
        // The old line of pines crosses the lane above the shops. Consume
        // its original draws so only the displaced trees and walls vanish.
        Point P(-11880.-I*211,-1320+Offset);
        double H=Hills.FRandRange(590,1120);
        if(Valley::TrailDistance(P,RiverLane)<430){
            Clay Offstage;
            Pine(Offstage,Offstage,Valley::At(P),H,Hills);
        }
        else Tree(P,H,false);
        Tree({-13700+Offset,-3640.+I*215},Hills.FRandRange(530,970),false);
    }
    MountStand();
    // Interleave young pines and high alder crowns on the two blind bends.
    // Use an independent stream so this stand never moves a roadside tree.
    FRandomStream Copse(Map.Seed+851);
    for(Point P:TArray<Point>{{-10130,-1190},{-10020,-1590},{-9830,-1890},
                             {-9650,-2140},{-9540,-2370},{-9470,-2630},
                             {-9540,-2900},{-9800,-3100},{-10110,-3190},
                             {-9220,-1100},{-9050,-1460},{-8840,-1860},
                             {-8630,-2280},{-8550,-2680},{-8650,-3110}}){
        double H=Copse.FRandRange(640,925);
        Alder(Trunks,Crowns,Valley::At(P),H,Copse,TrailTree(Map,P));
        Point Young=P+Point(P.X< -9400?60.:-60.,105);
        Pine(Trunks,Crowns,Valley::At(Young),H*.66,Copse,false,TrailTree(Map,Young));
        if(Map.CanStand(P,1))Map.Block(P,H*.06,H*.06);
        if(Map.CanStand(Young,1))Map.Block(Young,H*.04,H*.04);
    }
    MountStand();
    // Two young firs break the straight sightline from the fork to the windows.
    // The other trees sit outside the fences, staggered along the contours.
    FRandomStream Shelter(Map.Seed+852);
    auto Windbreak=[&](Point P,double H,bool Broad=false){
        if(Broad)Alder(Trunks,Crowns,Valley::At(P),H,Shelter,TrailTree(Map,P));
        else Pine(Trunks,Crowns,Valley::At(P),H,Shelter,false,TrailTree(Map,P));
        if(Map.CanStand(P,1))Map.Block(P,H*.06,H*.06);
    };
    Windbreak({-9360,-2490},535);
    Windbreak({-9290,-2740},650);
    // Low foliage where the village used to show through below the crowns.
    for(Point P:TArray<Point>{{-10880,-3250},{-11130,-3280},{-11275,-3470},
                              {-11375,-3670},{-11280,-3890},{-11395,-4100},
                              {-11300,-4310},{-11455,-4460},{-11285,-4690},
                              {-11420,-4900},{-11295,-5210},{-11470,-5370},
                              {-11350,-5670},{-11430,-6010}}){
        Windbreak(P,Shelter.FRandRange(465,705));
        for(int J=0;J<3;++J){
            V Clump=Valley::At(P+Point(J*41-28,J*87-90),34+J*12);
            Crowns.Egg(Clump,{72,105,83},Dye(0x456233,Shelter.FRandRange(.78,1.13)),7,4);
            LeafFans(Crowns,Clump+V(0,0,60),73,Dye(0x61783b),Shelter,12);
        }
    }
    for(Point P:TArray<Point>{{-11190,-3150},{-11390,-3850},{-11380,-4560},
                              {-11340,-5050},{-11475,-5780},{-11270,-6360},
                              {-10460,-6450},{-9720,-6550},{-8580,-6420},
                              {-7900,-5590},{-7810,-4650},{-7860,-3940}})
        Windbreak(P,Shelter.FRandRange(565,840),true);
    for(Point P:TArray<Point>{{-11000,-6510},{-10745,-6360},{-10240,-6600},
                              {-10070,-6380},{-9430,-6430},{-9150,-6630},
                              {-8830,-6380},{-8240,-6410},{-7930,-6080},
                              {-7840,-5790},{-7890,-5230},{-7810,-5050},
                              {-7900,-4390},{-7760,-4190},{-7900,-3690}})
        Windbreak(P,Shelter.FRandRange(510,885));
    MountStand();
    FRandomStream LaneSeed(Map.Seed+338);
    Clay Sign,Edge,Flowers;
    const Point Post(-14240,-928);
    PottersPost(Sign,Edge,LaneSeed,Valley::At(Post));
    Map.Block(Post,22,22);
    PottersLane(Edge,Flowers,LaneSeed,Spur);
    Roadside(Edge,Flowers,LaneSeed,Road);
    Roadside(Edge,Flowers,Copse,StockLane::Route(),true);
    FRandomStream MillSeed(Map.Seed+419);
    const Point Fork(-6055,-614);
    MillPost(Sign,Edge,MillSeed,Valley::At(Fork));
    Map.Block(Fork,22,22);
    MillLane(Edge,Flowers,MillSeed,MillRoute);
    Sign.Mount(Root,Grain,Land);
    Edge.Mount(Root,Lit,Land);
    Flowers.Mount(Root,Wind,Land,false);
    // Fine ground cover at the cottage. Fan the blades, keeping the
    // central run of stepping stones and the vegetable beds readable.
    Clay Meadow;
    FRandomStream Yard(Map.Seed+72);
    for(int I=0;I<5100;++I){
        Point P(Yard.FRandRange(-1700,-478),Yard.FRandRange(-3880,-2230));
        if(Map.Path(P)<Yard.FRandRange(44,87) || (P.Y>-2700&&P.X< -640&&P.X> -1430))continue;
        V Base=Valley::At(P);
        double Radius=Yard.FRandRange(9,26);
        for(int J=0;J<6;++J){
            V Side=FRotator(0,Yard.FRandRange(0,360),0).Vector(),Bend(-Side.Y,Side.X,0);
            V A=Base+Side*Yard.FRandRange(-8,8)-V(0,0,3);
            V B=A+Bend*Radius*.21+V(0,0,Radius*.63);
            V C=B+Bend*Radius*.39+V(0,0,Radius*.39);
            Color Green=Dye(J%3?0x55682e:0x64763b,Yard.FRandRange(.56,1.21));
            V N=(Bend+V(0,0,.58)).GetSafeNormal();
            int K=Meadow.Add(A-Side*.84,N,Surface(Green*.49f,0));
            Meadow.Add(A+Side*.84,N,Surface(Green*.49f,0));
            Meadow.Add(B+Side*.57,N,Surface(Green,.18f));
            Meadow.Add(B-Side*.57,N,Surface(Green,.18f));
            Meadow.Add(C,N,Surface(Dye(0x9fa945,Yard.FRandRange(.67,1.16)),.72f));
            Meadow.Face(K,K+1,K+2);Meadow.Face(K,K+2,K+3);Meadow.Face(K+3,K+2,K+4);
        }
    }
    Meadow.Mount(Root,Wind,Land,false);
    // Add pockets of individual blades, pebbles and flowering meadow along the walks.
    for(int Zone=0;Zone<8;++Zone)
    {
        Clay Tufts,Rocks;
        for(int I=0;I<6700;++I)
        {
            Point P(G.FRandRange(-8100,8100),G.FRandRange(-12000,12000));
            if(I<1150)P=Map.Step+Point(G.FRandRange(-5000,950),G.FRandRange(-2900,2700));
            const bool OriginalKitchen=P.X>-430 && P.X<267 && P.Y>-3424 && P.Y<-2544;
            if(Valley::IsBridge(P)||OriginalKitchen||Valley::Lake(P)<60||OldBank(P)<38)continue;
            if(P.X> -1460&&P.X< -650&&P.Y> -2730&&P.Y< -1570)continue;
            if((P-Map.Step).Size()<180)continue;
            double D=Layout.Path(P);
            // Keep seeded draws identical outside the new footprints. Allow for
            // wind displacement and the largest rock radius at each boundary.
            const bool Built=(P.X>560 && P.X<1320 && P.Y> -1580 && P.Y< -810) || (P.X>530 && P.X<1135 && P.Y>-2260 && P.Y< -1500) // shed
                || (P.X>190 && Sq(P.X-499)+Sq(P.Y+2778)<Sq(338.)) // terrace
                || (P.X> -181 && P.X<348 && P.Y>-3970 && P.Y< -3360) // bedroom
                || (P.X>750 && P.X<1080 && P.Y>-3750 && P.Y< -3430) // privy
                || (P.X> -510 && P.X<347 && P.Y>-3504 && P.Y< -2464);
            // Consume the same draws offstage for the two gravel approaches.
            const bool Shore=FMath::Abs(P.X-River::CenterX)<495 &&
                P.Y>=River::GapY-210 && P.Y<=River::FordY+210;
            bool Clear=Built||Shore||Sq((P.X+1080)/920.)+Sq((P.Y+6000)/880.)<1.||Valley::TrailDistance(P,Road)<120||Valley::CreekSide(P)<38
                || Valley::TrailDistance(P,MillRoute)<110 || StockLane::YardEdge(P)<95
                || (P.X> -5790 && P.X< -3520 && P.Y>490 && P.Y<2250);
            Clay Offstage;
            auto& Stones=Clear?Offstage:Rocks;
            auto& Grass=Clear?Offstage:Tufts;
            V Base=Valley::At(P);
            if(D<70)
            {
                if(I%3==0)Stones.Egg(Base,{G.FRandRange(3,9),G.FRandRange(5,13),G.FRandRange(1,3)},Dye(0xac977b,G.FRandRange(.67,1.34)),5,3);
                continue;
            }
            if(I%118==0&&D>136&&((P-Map.Step).Size()>1300)){
                double S=G.FRandRange(20,74);
                auto Stone=Dye(0x847d68,G.FRandRange(.75,1.));
                if((P-Map.Stray).Size()>880){
                    Stones.Egg(Base-V(0,0,8),V(S,S*.77,S*.54),Stone,8,5);
                    if(!Clear&&S>48)Map.Block(P,S*1.25,S);
                }
            }
            double Size=G.FRandRange(12,39);
            auto C=Dye(I%3==0?0x789239:0x486534,G.FRandRange(.7,1.3));
            C.A=0;
            for(int J=0;J<6;++J)
            {
                V A=Base+V(G.FRandRange(-11,11),G.FRandRange(-10,10),-4);
                V B=A+V(G.FRandRange(-6,6),G.FRandRange(-6,6),0);
                V Top=A+V(G.FRandRange(-12,12),G.FRandRange(-5,10),Size*G.FRandRange(.6,1.2));
                V N=((B-A)^(Top-A)).GetSafeNormal();
                int K=Grass.Add(A,N,C);
                Grass.Add(B,N,C);
                Color Tip=Dye(0xabc561,G.FRandRange(.65,1.3)); Tip.A=.75;
                Grass.Add(Top,N,Tip);Grass.Face(K,K+1,K+2);
            }
            if(I%13==0&&P.X<1300)
            {
                static const uint32 Bloom[]={0xffcd44,0xf0e5d3,0xa881d2,0xe99286};
                uint32 B=Bloom[I%4];
                for(int J=0;J<3;++J)
                {
                    V T=Base+V(G.FRandRange(-14,14),G.FRandRange(-14,14),G.FRandRange(23,41));
                    Grass.Tri(Base,Base+V(1.2,1.2,0),T,Dye(0x64732f));
                    Grass.Tri(T+V(-4,0,1),T+V(4,4,0),T+V(1,-4,-2),Dye(B));
                    Grass.Tri(T+V(-3,-3,0),T+V(0,0,4),T+V(4,3,-1),Dye(B));
                }
            }
        }
        Tufts.Mount(Root,Wind,Land,false);
        Rocks.Mount(Root,Lit,Land);
    }
    Clay Outcrop;
    for(int I=0;I<260;++I)
    {
        Point P=I<140?Point(7540+G.FRandRange(-220,320),G.FRandRange(-11900,11900)):
            Point(G.FRandRange(-8050,7910),(I%2?-1:1)*11640+G.FRandRange(-140,140));
        V B=Valley::At(P);
        Crag(Outcrop,B,V(G.FRandRange(250,610),G.FRandRange(250,510),G.FRandRange(270,840)),Dye(0x827e74,G.FRandRange(.8,1.28)));
        Map.Block(P,510,510);
    }
    Outcrop.Mount(Root,Grain,Land);
}
