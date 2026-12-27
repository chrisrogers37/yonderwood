#include "Evening.h"
#include "Clay.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;
namespace
{
constexpr int Fliers=5, Lanterns=17;
FName WingKey(int I,int Side){return FName(*FString::Printf(TEXT("Wing%d_%d"),I,Side));}
FName GlowKey(int I){return FName(*FString::Printf(TEXT("Firefly%d"),I));}

// Paint both faces of one board. Right is the viewer's right on this face.
void TrailPaint(Clay& M,V Center,V Right,int Turn,bool Home)
{
    const V Up(0,0,1),Out=Up^Right;
    const Color Ink=Dye(0x412a20),Red=Dye(0xb72d27);
    auto P=[&](double X,double Z,double Depth=.24){return Center+Right*X+Up*Z+Out*Depth;};
    M.Quad(P(-34,-15,.1),P(-33,15,.1),P(34,15.5,.1),P(33,-14,.1),Surface(Dye(0xffe4a8),.4f));
    for(int S:{-1,1})M.Rod(P(S*35.5,0,0),P(S*35.5,0,.6),1.05,.82,Ink,6);

    // Broad strokes for a distant view across the fork.
    const double X=17*Turn;
    M.Quad(P(4*Turn,-3*Turn),P(4*Turn,3.5*Turn),P(X,3*Turn),P(X,-3.5*Turn),Ink);
    M.Tri(P(X,-10*Turn),P(X,10*Turn),P(31*Turn,0),Ink);

    const double B=-15*Turn;
    if(Home){
        M.Quad(P(B-10,-11),P(B-10,1),P(B+10,1),P(B+10,-11),Ink);
        M.Quad(P(B+5,2),P(B+5,10),P(B+9,10),P(B+9,2),Ink);
        M.Tri(P(B-14,-1,.36),P(B,13,.36),P(B+14,-1,.36),Red);
        M.Quad(P(B-6,-11,.36),P(B-6,-4,.36),P(B-1,-4,.36),P(B-1,-11,.36),Dye(0xd29b5c));
        M.Quad(P(B+2,-8,.36),P(B+2,-4,.36),P(B+7,-4,.36),P(B+7,-8,.36),Dye(0xffcd53));
        return;
    }
    M.Quad(P(B,5),P(B-8,5),P(B-13,12),P(B-5,11),Dye(0x385831));
    M.Quad(P(B,5),P(B+5,12),P(B+12,13),P(B+8,6),Dye(0x567433));
    auto Berry=[&](double U,double Z,Color Tint){
        V A=P(B+U,Z,.16);
        M.Rod(A,A+Out*.24,5.45,5.45,Tint,11);
        A+=Up*1.9-Right*1.5;
        M.Rod(A,A+Out*.36,1.35,1.35,Dye(0xff9e81),6);
    };
    Berry(-6,1,Dye(0xc42138));
    Berry(6,1.5,Dye(0xe23339));
    Berry(0,-8,Dye(0xa91239));
}

void Waypost(Clay& M,FRandomStream& Cuts,Point Foot,double Heading,int Turn)
{
    const V Base=Valley::At(Foot),Up(0,0,1);
    const V Forward=FRotator(0,Heading,0).Vector(),Right=Up^Forward;
    const V Board=Base+Up*124;
    Hew(M,Cuts,Base-Up*13,Board-Up*18,14,14,Dye(0x785438));
    EasedBoard(M,Board,Right*38,Up*19,8,Dye(0x855633));
    TrailPaint(M,Board-Forward*4,Right,Turn,false);
    TrailPaint(M,Board+Forward*4,-Right,-Turn,true);
}

void Fern(Clay& M,V P,double Size,FRandomStream& R)
{
    for(int J=0;J<8;++J)
    {
        V U=FRotator(0,137.5*J+R.FRandRange(-14,14),0).Vector(),Across(-U.Y,U.X,0);
        double Length=Size*R.FRandRange(.54,1.23),Height=Size*R.FRandRange(.34,.83);
        auto Bend=[&](double T){return P+U*(Length*T*T)+V(0,0,Height*(2.9*T-2.35*T*T));};
        Color Green=Dye(J%3?0x56843e:0x7d973e,R.FRandRange(.63,1.18));
        for(int K=0;K<10;++K)
        {
            double T=.1*K,Width=(1-T)*.53+.13;
            V A=Bend(T),B=Bend(T+.1);
            M.Quad(A-Across*Width,B-Across*Width,B+Across*Width,A+Across*Width,Surface(Dye(0x96a853),T*.3));
            if(!K)continue;
            for(int S:{-1,1})
            {
                V Tip=A+(Across*S+U*.48+V(0,0,.16))*(Length*.18*FMath::Sin(T*UE_PI)*R.FRandRange(.85,1.17));
                V Mid=FMath::Lerp(A,Tip,.55)+V(0,0,1.7);
                V Stem=(B-A)*.27;
                M.Quad(A,Mid-Stem,Tip,Mid+Stem,Surface(Green*float(.61+.59*T),T*.42));
            }
        }
    }
}

void Foxglove(Clay& M,V P,double H,FRandomStream& R)
{
    V Bow=FRotator(0,R.FRandRange(0,360),0).Vector()*H*.13;
    auto At=[&](double T){return P+Bow*T*T+V(0,0,T*H);};
    Color Leaf=Dye(0x50753b);
    for(int J=0;J<5;++J)M.Rod(At(J*.2),At((J+1)*.2),.89-J*.12,.8-J*.12,Leaf,5);
    for(int J=0;J<8;++J)
    {
        V U=FRotator(0,J*137.,0).Vector(),Side(-U.Y,U.X,0);
        V Start=At(.047*J),Tip=Start+U*(27-J*2)+V(0,0,11);
        V Mid=(Start+Tip)*.5+V(0,0,7);
        M.Quad(Start,Mid-Side*5,Tip,Mid+Side*4,Leaf*R.FRandRange(.74,1.48));
    }
    Color Petal=Dye(R.FRand()<.27?0xffe7c8:0xc65789,R.FRandRange(.86,1.29));
    for(int J=0;J<16;++J)
    {
        double T=J/16.,W=1.-T*.62;
        V A=At(.46+.54*T),Axis=FRotator(-36+T*51,137.*J,0).Vector();
        V Rim=A+Axis*10*W;
        M.Rod(A,Rim,.99,3.6*W,Petal,8);
        M.Rod(Rim,Rim+Axis*.54,3.6*W,3.6*W,Dye(0xffd4c1),8);
        M.Rod(Rim+Axis*.54,Rim+Axis*.62,2.74*W,2.74*W,Dye(0x682844),8);
        M.Egg(Rim+Axis*.92,V(.87*W),Dye(0xffbd4b),6,3);
    }
}

void FallenBranch(Clay& M,Point P,Point Along,FRandomStream& R)
{
    V A=Valley::At(P-Along*123,12),B=Valley::At(P+Along*106,15);
    V Axis=(B-A).GetSafeNormal(),Side(-Axis.Y,Axis.X,0);
    M.Rod(A,B,23,16,Dye(0x4e3727),19);
    for(int I=0;I<6;++I)
        M.Rod(B+Axis*(I*.17),B+Axis*(I*.17+.16),14.-I*2,14.-I*2,Dye(I%2?0xb1875e:0x95724c),17);
    for(int I=0;I<66;++I)
    {
        double F=R.FRandRange(.03,.95),T=R.FRandRange(-1.24,1.24);
        V D=Side*FMath::Sin(T)+V(0,0,FMath::Cos(T));
        V Start=FMath::Lerp(A,B,F)+D*(22-F*6);
        M.Rod(Start-Axis*8,Start+Axis*R.FRandRange(2,13),R.FRandRange(1,4),1,Dye(T<-.41?0x634329:0x637037,R.FRandRange(.54,1.21)),5);
    }
    for(int I=0;I<13;++I)
    {
        V Ledge=FMath::Lerp(A,B,R.FRandRange(.17,.68))+Side*R.FRandRange(14,23)+V(0,0,R.FRandRange(-2,16));
        double W=R.FRandRange(5,13);
        M.Egg(Ledge,{W,W*.88,2.7},Dye(0xf3d09a),11,4);
        M.Egg(Ledge+V(0,0,1.3),{W*.9,W*.82,2.4},Dye(0x994724,R.FRandRange(.78,1.29)),11,4);
    }
}

void Butterfly(Clay& M,int S,int I)
{
    const Color Ink=Dye(0x33251c);
    const Color Gold=Dye(I%3==1?0xffda57:0xf67822,1.38);
    M.Egg({0,0,0},{2.6,.49,.56},Ink,8,4);
    M.Rod({1.6,0,0},{4,S*1.4,1.1},.11,.06,Ink,4);
    V Tips[]={{3.7,S*1.8,.2},{6.,S*5.2,.4},{5.,S*7.1,.5},{3.6,S*7.6,.45},{1.,S*6.9,.4},{-.6,S*5.,.18},{-2.,S*5.7,.32},{-3.8,S*5.,.21},{-4.6,S*3.6,.25},{-3.4,S*1.7,.2},{-1,0,0}};
    V Base(0,0,0);
    for(int J=1;J<UE_ARRAY_COUNT(Tips);++J)
    {
        V A=Tips[J-1],B=Tips[J];
        V Center=(A+B)*.5;
        M.Quad(A*.81,A,B,B*.81,Ink);
        V Vein=FMath::Lerp(A,B,.1)*.81;
        M.Tri(Base,A*.81,Vein,Ink);
        M.Tri(Base,Vein,B*.81,Gold);
        M.Egg(Center*.92+V(0,0,.06),V(.21),Dye(0xffebb5),5,3);
    }
}
}

void AWalker::Woodland()
{
    FRandomStream R(Map.Seed+733);
    auto* Root=Land->GetOwner();
    // Inside each turn, below eye level. Keep tool marks off the woodland seed stream.
    FRandomStream Cuts(Map.Seed+734);
    Clay Posts;
    Waypost(Posts,Cuts,{-1430,-2955},200,1);   // Garden corner to the cut
    Waypost(Posts,Cuts,{-2140,-7935},-51,1);   // Meadow fork to the west trail
    Waypost(Posts,Cuts,{1680,-8430},-8,-1);    // Turn off the trail for the bramble
    Posts.Mount(Root,Grain,Land);
    Clay Understory,Floor;
    // Keep the path edges open. The fallen wood lies beyond the flowers.
    for(int I=0;I<FlowerBanks.Num()-1;++I)
    {
        Point Bank=FlowerBanks[I];
        FallenBranch(Floor,Bank+Point(104,3),{0,1},R);
        Map.Block(Bank+Point(104,-6),36,223);
        for(int J=0;J<20;++J)
        {
            Point P=Bank+Point(R.FRandRange(-34,145),R.FRandRange(-237,231));
            Fern(Understory,Valley::At(P,-3),R.FRandRange(34,79),R);
        }
        for(int J=0;J<13;++J)
        {
            Point P=Bank+Point(R.FRandRange(-26,50),R.FRandRange(-134,134));
            Foxglove(Understory,Valley::At(P,-4),R.FRandRange(67,131),R);
        }
        for(int J=0;J<32;++J)
        {
            Point P=Bank+Point(R.FRandRange(-72,-28),R.FRandRange(-145,127));
            V A=Valley::At(P,-2);
            double H=R.FRandRange(8,23);
            Floor.Rod(A,A+V(0,0,H),H*.13,H*.056,Dye(0xf2d6ae),7);
            Floor.Egg(A+V(0,0,H),{H*.41,H*.41,H*.26},Dye(J%3?0xc57328:0x994129),9,5);
        }
    }
    // More widely scattered clumps beyond the main landmarks.
    for(int I=0;I<154;++I)
    {
        Point Center=FlowerBanks[I%3];
        Point P=Center+Point(R.FRandRange(-986,947),R.FRandRange(-1917,1886));
        if(Map.Path(P)<115||Valley::Lake(P)<130||Valley::CreekSide(P)<191)continue;
        Fern(Understory,Valley::At(P,-2),R.FRandRange(32,83),R);
        if(I%4==0)Foxglove(Understory,Valley::At(P,-3),R.FRandRange(89,128),R);
    }
    Understory.Mount(Root,Wind,Land);
    Floor.Mount(Root,Lit,Land);
    for(int I=0;I<Fliers;++I)for(int S:{-1,1})
    {
        Clay Wing;
        Butterfly(Wing,S,I);
        Parts.Add(WingKey(I,S),Wing.Mount(Root,Lit,Land,false));
    }
    Clay Spark;
    Spark.Egg(V::ZeroVector,V(1.33),Dye(0xffd052,1.3),8,5);
    for(int I=0;I<Lanterns;++I)Parts.Add(GlowKey(I),Spark.Mount(Root,Glow,Land,false));
}

void AWalker::Flutter(float Light)
{
    // Reuse one flock between clearings outside the visible radius.
    double Distance=1800;
    Point Bank(0,0);
    for(Point P:FlowerBanks)
    {
        double D=(XY(Position)-P).Size();
        if(D<Distance){Distance=D;Bank=P;}
    }
    double Range=1.-Ease(980,1610,Distance);
    if(Range==0&&BeyondBanks)return;
    BeyondBanks=Range==0;
    Butterflies=Fireflies=0;
    double Sunlight=Ease(.31,.59,Light);
    double T=Day.Time;
    V Center=Valley::At(Bank);
    for(int I=0;I<Fliers;++I)
    {
        double Phase=T*(.63+.09*I)+I*4.71;
        double Glide=FMath::Sin(1.86*Phase);
        V Loop(-23+FMath::Cos(Phase)*49,48.*(I-2)+FMath::Sin(Phase*1.19)*44,114+29*Glide+6*FMath::Sin(Phase*6.));
        double Beat=21+51*FMath::Sin(T*(29+I)+I*2.4);
        double Yaw=FMath::RadiansToDegrees(FMath::Atan2(FMath::Cos(Phase*1.19),-FMath::Sin(Phase)));
        for(int S:{-1,1})
        {
            auto* Wing=Parts.FindChecked(WingKey(I,S)).Get();
            double Size=Range*Sunlight;
            Wing->SetVisibility(Size>.03);
            if(Size<=.03)continue;
            if(S==1)++Butterflies;
            Wing->SetWorldLocationAndRotation(Center+Loop,FRotator(14*Glide,Yaw,S*Beat+9*Glide));
            Wing->SetRelativeScale3D(V(Size));
        }
    }
    for(int I=0;I<Lanterns;++I)
    {
        auto* Lightbug=Parts.FindChecked(GlowKey(I)).Get();
        double Phase=I*2.4+T*(.41+.013*I);
        double Size=Range*(1.-Sunlight)*Ease(-.69,.91,FMath::Sin(Phase*3.69));
        Lightbug->SetVisibility(Size>.04);
        if(Size<=.04)continue;
        ++Fireflies;
        Lightbug->SetWorldLocation(Center+V(62*FMath::Sin(Phase),22.*(I-8)+46*FMath::Cos(Phase),87+49*FMath::Sin(Phase*1.74)));
        Lightbug->SetRelativeScale3D(V(Size));
    }
}
