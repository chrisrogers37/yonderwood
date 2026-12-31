#include "Evening.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace RiverMargin
{
using namespace Glenoran;
const V Vertical(0,0,1);

// Bedrock showing through the cut. Bury the underside of each facet
// separately, especially where the bed rises steeply beyond the bend.
void Outcrop(Clay& Stone,FRandomStream& G,Point P,double Span,double Height,double Heading)
{
    const V Base=Valley::At(P),Along=FRotator(0,Heading,0).Vector(),Across=Vertical^Along;
    const uint32 Rock=G.FRand()>.42?0x766b61:0x5e6160;
    const double Tilt=G.FRandRange(-.18,.18);
    constexpr int Sides=9;
    V Sections[Sides][5];
    for(int I=0;I<Sides;++I){
        double A=I*2*UE_PI/Sides;
        V Edge=Along*FMath::Cos(A)+Across*(.59*FMath::Sin(A));
        Edge*=Span*G.FRandRange(.81,1.16);
        V Rise=Vertical*(Height*(G.FRandRange(.87,1.08)+Tilt*FMath::Cos(A)));
        V Lower=Base+Edge;
        Lower.Z=FMath::Min(Base.Z-Height*.32,Valley::Height(XY(Lower))-17.);
        Sections[I][0]=Lower;
        Sections[I][1]=Base+.96*Edge+.36*Rise;
        Sections[I][2]=Base+.87*Edge+.44*Rise;
        Sections[I][3]=Base+.92*Edge+.49*Rise;
        Sections[I][4]=Base+.69*Edge+.88*Rise;
    }
    for(int I=0;I<Sides;++I){
        const V* A=Sections[I],*B=Sections[(I+1)%Sides];
        double Light=G.FRandRange(.77,1.19);
        for(int J=0;J<4;++J){
            double Value=J==0?.65:J==1?1.12:J==2?.42:1.;
            Stone.Quad(A[J],B[J],B[J+1],A[J+1],Surface(Dye(Rock,Light*Value),.5f));
        }
        Stone.Tri(A[4],B[4],Base+Vertical*Height,Surface(Dye(I%4?0x76794a:Rock,Light),.5f));
    }
}

// Low, spreading clumps with dark cores and small sprays at the margins.
void Scrub(Clay& Green,FRandomStream& G,Point P,double Spread)
{
    const uint32 Hue=G.FRand()<.55?0x587237:0x42642e;
    for(int I=0;I<3;++I){
        V Out=FRotator(0,137.5*I+P.X,0).Vector();
        double R=Spread*G.FRandRange(.41,.74);
        V Foot=Valley::At(P+XY(Out)*(I?Spread*.52:0),-6);
        V Center=Foot+Vertical*(R*.28);
        Green.Egg(Center,{R,R*.86,R*.76},Surface(Dye(Hue,G.FRandRange(.67,1.18)),.055f),6,3);
        for(int J=0;J<7;++J){
            V Ray=FRotator(G.FRandRange(16,71),J*137.5+I*55,0).Vector();
            V Side=(Ray^Vertical)*(.42*R),Mid=Center+Ray*(.89*R);
            V Tip=Center+Ray*(R*G.FRandRange(1,1.36))+Vertical*(.13*R);
            Green.Quad(Center,Mid+Side,Tip,Mid-Side,Surface(Dye(J%2?0x739245:0x537833),.27f));
        }
    }
}

// Long folded blades curve away from the fan. Vertex alpha weights the
// breeze continuously along each blade, from a fixed heel to a loose tip.
void Fan(Clay& Green,FRandomStream& G,Point P,double H)
{
    V Foot=Valley::At(P,-5);
    const double Start=G.FRandRange(0,360);
    for(int I=0;I<9;++I){
        V Out=FRotator(0,I*137.5+Start,0).Vector(),Edge=Vertical^Out;
        double Height=H*G.FRandRange(.67,1.21);
        double Lean=G.FRandRange(.13,.68);
        Color Tint=Dye(I%2?0x80a044:0x538138,G.FRandRange(.74,1.13));
        V Base=Foot+Out*(Height*.065);
        V Knee=Base+Out*(Lean*Height*.22)+Vertical*(Height*.62);
        V Tip=Base+Out*(Lean*Height)+Vertical*(Height*(1.21-.63*Lean));
        V N=(Edge^(Knee-Base)).GetSafeNormal();
        V Wide=Edge*(Height*.036);
        double Flex=G.FRandRange(.43,.96);
        int K=Green.Add(Base-Wide,N,Surface(Tint*.46f,0));
        Green.Add(Base+Wide,N,Surface(Tint*.46f,0));
        Green.Add(Knee+Wide*.77,N,Surface(Tint,Flex*.31));
        Green.Add(Knee-Wide*.77,N,Surface(Tint,Flex*.31));
        Green.Add(Tip,N,Surface(Tint*1.43f,Flex));
        Green.Face(K,K+1,K+2); Green.Face(K,K+2,K+3); Green.Face(K+3,K+2,K+4);
    }
}

void Iris(Clay& Green,FRandomStream& G,Point P,double H,bool Gold)
{
    const V Foot=Valley::At(P,-4);
    const Color Shade=Surface(Dye(Gold?0xef961b:0x794bb4),.42f);
    const Color Light=Surface(Dye(Gold?0xffdf53:0xbc96ff),.42f);
    for(int I=0;I<3;++I){
        V Out=FRotator(0,P.Y+I*137.5,0).Vector();
        V Head=Foot+Out*(H*.22)+Vertical*(H*G.FRandRange(.85,1.21));
        Green.Rod(Foot,Head,.83,.46,Surface(Dye(0x7c8a31),.42f),4);
        for(int J=0;J<3;++J){
            V Ray=FRotator(0,120*J+I*35+P.X,0).Vector();
            V Side=Vertical^Ray,Middle=Head+Ray*4.4+Vertical*1.34;
            V Bend=Head+Ray*5,Edge=Side*3.5;
            Green.Quad(Head,Middle-Edge,Bend+Ray*4-Vertical*3,Middle+Edge,Shade);
            Green.Tri(Head+Vertical*.35,Middle-Side,Middle+Side,Surface(Dye(0xffc53e),.42f));
            V Upturned=Head-Ray*3.3+Vertical*4;
            Green.Quad(Head,Upturned+Side*2.7,Head-Ray*1.3+Vertical*8,Upturned-Side*2.7,Light);
        }
    }
}

// Follow the same willow bases as Riverside. The roots branch out from
// the existing flared trunks, run over the exposed lip and bury their tips.
void Roots(Clay& Wood,FRandomStream& G,Point Tree,double Reach,double Inland)
{
    const V Center=Valley::At(Tree);
    const double Side=Inland>0?1.:-1.;
    for(int I=-2;I<=2;++I){
        V Along=FRotator(0,90*Side+I*32,0).Vector(),Across=Vertical^Along;
        // A long central root seeks the water, smaller ones curl along the bank.
        double Length=I==0?FMath::Min(1.45*Reach,FMath::Abs(Inland)+27):Reach*(1.-.08*I*I);
        V A=Center+Vertical*(Reach*.45);
        double R=Reach*.112;
        for(int J=1;J<=5;++J){
            double T=.2*J;
            V D=Along*(Length*T)+Across*(G.FRandRange(-13,13)+I*Length*.08*FMath::Sin(UE_PI*T));
            V B=Valley::At(Tree+XY(D),Reach*.14*Sq(1.-T)+(J==5?-7:0));
            double End=Reach*(.13-.115*T);
            double Dry=Ease(1.,18.,B.Z-WaterZ);
            Color Bark=Lumber(Dye(I%2?0x684e35:0x57402b,.46+.54*Dry),B-A);
            Wood.Rod(A,B,R,End,Bark,6);
            if(J==3){
                Point Fork=XY(B+Along*(Reach*.26)+Across*(Reach*.24));
                Wood.Rod(B,Valley::At(Fork,-5),R*.64,1.4,Lumber(Dye(0x574033),Across+Along),5);
            }
            A=B; R=End;
        }
    }
}

void CutBanks(Clay& Rock,Clay& Green,FRandomStream& G)
{
    // Break up the exposed straight face at the head of the pool with
    // staggered shelves. Leave the water gap in front of them open.
    for(int J=0;J<4;++J){
        for(double Y=3780+J*37;Y<5140;Y+=G.FRandRange(141,228)){
            Point P(-16031-J*99+G.FRandRange(-35,34),Y);
            double R=G.FRandRange(87,183);
            if(G.FRand()<.78)Outcrop(Rock,G,P,R,R*.55,G.FRandRange(72,108));
            Scrub(Green,G,P+Point(49,63),G.FRandRange(62,116));
        }
    }
    // On the village side, set the outcrops beyond the short walls and
    // leave open ground behind the landmarks on the way to the bank.
    for(Point P:{Point(-14390,1190),Point(-14860,1850),Point(-14781,2270),
                 Point(-12930,1210),Point(-13274,1762),Point(-13473,2110),
                 Point(-13237,2544),Point(-13030,3050),Point(-14754,3060)}){
        for(int I=0;I<3;++I){
            Point Q=P+Point(G.FRandRange(-85,85),G.FRandRange(-117,117));
            double R=G.FRandRange(57,119);
            Outcrop(Rock,G,Q,R,R*.58,G.FRandRange(50,110));
            Scrub(Green,G,Q+Point(-72,50),G.FRandRange(47,104));
        }
    }
    for(int I=3;I<Glenoran::Lane().Num();++I){
        Point A=Glenoran::Lane()[I-1],B=Glenoran::Lane()[I],D=(B-A).GetSafeNormal();
        for(double S:{-1.,1.})for(double L=0;L<(B-A).Size();L+=G.FRandRange(67,125)){
            Point P=A+D*L+Point(D.Y,-D.X)*(S*G.FRandRange(314,711));
            if(P.Y<943||P.Y>3370||Valley::TrailDistance(P,Glenoran::Lane())<310)continue;
            Fan(Green,G,P,G.FRandRange(28,61));
            if(G.FRand()<.44)Iris(Green,G,P,G.FRandRange(52,77),G.FRand()<.22);
        }
    }
}

// Low, scalloped deposits of gravel. Sink both ends into the bed and
// darken the lip where it meets the pool. Keep a gap for the reed boat.
void GravelBar(Clay& Rock,double X,double Radius,double Depth)
{
    V Last[4];
    for(int I=-9;I<=9;++I){
        const double T=I/9.,U=X+Radius*T;
        double Swell=(1.-T*T)*(.83+.17*FMath::Sin(.081*U)+.084*FMath::Sin(.19*U));
        double Lip=Depth*Swell;
        auto At=[&](double Offset,double Rise){
            return Valley::At({U,Bank(U)+Offset},Rise);
        };
        V Row[]={At(-63,-4),At(-29,7*Swell-3),V(U,Bank(U)+Lip,WaterZ+6*Swell-3),At(Lip+9,-5)};
        if(I>-9){
            double Gain=.89+.15*FMath::Sin(.14*U);
            for(int J=0;J<3;++J){
                Color Silt=Surface(Dye(J==0?0x96815f:J==1?0x736049:0x473932,Gain),.7f);
                Rock.Quad(Last[J],Row[J],Row[J+1],Last[J+1],Silt);
            }
        }
        for(int J=0;J<4;++J)Last[J]=Row[J];
    }
}

void Waterline(Clay& Rock,Clay& Green,FRandomStream& G)
{
    GravelBar(Rock,-14543,163,37);
    GravelBar(Rock,-14065,114,23);
    GravelBar(Rock,-13712,112,19);
    GravelBar(Rock,-13428,144,31);
    GravelBar(Rock,-13186,92,26);
    struct WillowSite {double X,Inland,Spread;};
    const WillowSite Trees[]={{-15820,106,166},{-14545,257,202},{-13234,217,193},
        {-14335,-167,185},{-14117,-303,146},{-13271,-142,167},{-13041,-214,196}};
    for(auto [X,Inland,Spread]:Trees){
        Point Tree(X,(Inland>0?Bank(X):FarBank(X))-Inland);
        Roots(Rock,G,Tree,Spread,Inland);
        for(int I=-1;I<=1;++I){
            Point P=Tree+Point(I*114,Inland*.53);
            Outcrop(Rock,G,P,G.FRandRange(57,101),G.FRandRange(13,33),G.FRandRange(-23,23));
        }
    }
    for(double S:{-1.,1.}){
        for(double X=-15580;X<-12100;X+=G.FRandRange(123,232)){
            if(FMath::Abs(X+13820)<328)continue;
            double Y=S>0?Bank(X):FarBank(X);
            Point P(X,Y+S*G.FRandRange(-11,36));
            for(int I=-1;I<=1;++I)
                Fan(Green,G,P+Point(I*24,17*I),G.FRandRange(52,98));
            Iris(Green,G,P-Point(24,S*44),G.FRandRange(65,92),G.FRand()<.64);
        }
    }
    // The flags step down in height toward the open shingle at the landing.
    for(Point P:{Point(-14129,3560),Point(-14065,3662),Point(-14111,3735),
                 Point(-13591,3708),Point(-13568,3766),Point(-13555,3494),
                 Point(-14084,3140),Point(-13596,3107),Point(-13626,3295)}){
        Fan(Green,G,P,58);
        Fan(Green,G,P+Point(24,4),47);
        Iris(Green,G,P,65,P.X>-13850);
    }
    // Clumps higher up the opposite slope leave a clear patch around
    // the slab where the kingfisher lands.
    for(int I=0;I<23;++I){
        double X=G.FRandRange(-15170,-12060);
        if(FMath::Abs(X+13784)<215)continue;
        Point P(X,FarBank(X)+G.FRandRange(295,670));
        Scrub(Green,G,P,G.FRandRange(54,121));
    }
}

struct Darner
{
    FName Body,Left,Right;
    Point Pool;
};
const Darner Darners[]={
    {TEXT("RiverDarnerA"),TEXT("DarnerAL"),TEXT("DarnerAR"),{-13612,3887}},
    {TEXT("RiverDarnerB"),TEXT("DarnerBL"),TEXT("DarnerBR"),{-14122,3904}},
    {TEXT("RiverDarnerC"),TEXT("DarnerCL"),TEXT("DarnerCR"),{-13280,4200}}
};

void Dragonfly(Clay& Body,Clay& Left,Clay& Right,bool Copper)
{
    Color Ink=Dye(0x132432),Stripe=Dye(Copper?0xff8734:0x41e5ed,1.21);
    Body.Egg({0,0,0},{1.8,1.,.86},Ink);
    Body.Egg({1.72,0,.13},{.98,1.17,.85},Stripe);
    Body.Rod({-.8,0,0},{-8.4,0,-.59},.54,.21,Ink,6);
    for(int I=0;I<7;++I){
        V A(-1.-I,0,-.08*I);
        Body.Rod(A,A-V(.64,0,.05),.57-I*.047,.53-I*.047,Stripe,6);
    }
    for(double S:{-1.,1.}){
        Body.Egg({1.84,.74*S,.3},V(.64),Dye(0x153843),7,5);
        Body.Egg({2.11,1.16*S,.59},V(.19),Dye(0xe6fffc,1.58),6,4);
        // Both narrow wings grow from one hinge on this side. The pale,
        // raised leading edges flash as they turn toward the sun.
        Clay& Wing=S>0?Right:Left;
        for(double J:{-1.,1.}){
            V A(.58*J,0,0),Tip(2.2*J,8.6*S,.38);
            V Middle=(A+Tip)*.5+V(0,1.3*S,.47);
            V Front=Middle+V(.89,0,0),Back=Middle-V(J<0?1.4:.83,0,.25);
            Wing.Quad(A,Front,Tip,Back,Dye(J<0?0x72b9bd:0xcdede5));
            Wing.Rod(A,Front,.068,.051,Dye(0xfffadd,1.37),4);
            Wing.Rod(Front,Tip,.069,.04,Dye(0xfffadd,1.37),4);
            Wing.Egg(Tip*.86+V(.39,0,.16),{.19,.61,.11},Ink,6,4);
        }
    }
}
}

void AWalker::BankLife()
{
    using namespace RiverMargin;
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+702);
    Clay Rock,Green;
    CutBanks(Rock,Green,G);
    Waterline(Rock,Green,G);
    Rock.Mount(Root,Grain,Land);
    Green.Mount(Root,Wind,Land,false);
    for(int I=0;I<UE_ARRAY_COUNT(Darners);++I){
        const Darner& Fly=Darners[I];
        Clay Body,Left,Right;
        Dragonfly(Body,Left,Right,I==1);
        auto* Darter=Body.Mount(Root,Lit,Land,false);
        Parts.Add(Fly.Body,Darter);
        Parts.Add(Fly.Left,Left.Mount(Root,Lit,Darter,false));
        Parts.Add(Fly.Right,Right.Mount(Root,Lit,Darter,false));
    }
    ShowBankLife();
}

void AWalker::ShowBankLife()
{
    using namespace RiverMargin;
    const double Hour=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    double Light=Ease(6.,8.,Hour)*(1.-Ease(18.6,20.1,Hour));
    for(int I=0;I<UE_ARRAY_COUNT(Darners);++I){
        const Darner& Fly=Darners[I];
        auto* Body=Parts.FindChecked(Fly.Body).Get();
        if(Body->IsVisible()!=(Light>.03))Body->SetVisibility(Light>.03,true);
        if(Light<=.03)continue;
        double T=Day.Time*(.93+.12*I)+I*3.7;
        // A dart, a pause in the air and a slower turn back over the reeds.
        double Dart=Ease(-.45,.4,FMath::Sin(T*1.42));
        double Turn=Ease(-.39,.47,FMath::Sin(T*1.42+.78));
        V Drift(105*Dart-57+8*FMath::Cos(T*2.76),37*FMath::Sin(T*1.42)+6*FMath::Sin(T*4.17),
                67+18*FMath::Cos(T*2.13)+3*FMath::Sin(8*T));
        Body->SetRelativeScale3D(V(Light));
        Body->SetRelativeLocationAndRotation(V(Fly.Pool,Glenoran::WaterZ)+Drift,
            FRotator(5*FMath::Cos(T*5),199-180*Turn+17*FMath::Sin(2*T),9*FMath::Cos(T*2.3)));
        double Flutter=13+34*FMath::Sin(T*77.3);
        Parts.FindChecked(Fly.Left)->SetRelativeRotation(FRotator(0,0,Flutter));
        Parts.FindChecked(Fly.Right)->SetRelativeRotation(FRotator(0,0,-Flutter));
    }
}
