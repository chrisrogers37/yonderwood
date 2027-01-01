#include "Evening.h"
#include "Clay.h"
#include "BreezeResponse.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace GardenMargin
{
const V Up(0,0,1);
struct Flower
{
    FName Name;
    Point Foot;
    V Crown;
    uint32 Petal;
};
// Two small drifts, along the inside of the southern and western rails.
// Each stem pivots at its own root. A visiting bee shares the tip's motion.
const Flower Patch[]={
    {TEXT("GateRose"),{-1038,-2693},{0,0,98},0xf66074},
    {TEXT("GateCream"),{-1080,-2689},{6,3,77},0xfff6cf},
    {TEXT("GatePink"),{-1118,-2700},{-8,5,91},0xffa6ae},
    {TEXT("RailCream"),{-1377,-2302},{4,-6,84},0xfff6cf},
    {TEXT("RailRose"),{-1370,-2258},{1,7,102},0xe84a62},
    {TEXT("RailPink"),{-1382,-2215},{-2,9,72},0xffa6ae}
};
struct Visitor { FName Body,Left,Right; };
const Visitor Guests[]={
    {TEXT("GardenBee"),TEXT("GardenBeeL"),TEXT("GardenBeeR")},
    {TEXT("RailBee"),TEXT("RailBeeL"),TEXT("RailBeeR")},
    {TEXT("Copper"),TEXT("CopperL"),TEXT("CopperR")},
    {TEXT("Blue"),TEXT("BlueL"),TEXT("BlueR")}
};

void Ladybird(Clay& M,V P)
{
    const Color Ink=Dye(0x241820);
    M.Egg(P,{1.72,1.36,1.11},Dye(0xf72e19),14,8);
    M.Egg(P+V(1.51,0,0),{.85,1,.77},Ink);
    M.Rod(P+V(-1.6,0,.36),P+V(0,0,1.1),.067,.067,Ink,5);
    M.Rod(P+V(0,0,1.1),P+V(1.45,0,.56),.067,.067,Ink,5);
    for(double S:{-1.,1.}){
        M.Egg(P+V(1.76,S*.66,.5),V(.19),Dye(0xffedda),6,3);
        for(int J=-1;J<=1;++J){
            M.Egg(P+V(.94*J,S*.68,J?.72:.92),V(.24),Ink,7,4);
            M.Rod(P+V(J,S*.6,0),P+V(J*1.29,S*1.64,-.44),.11,.06,Ink,4);
        }
    }
}

void Mallow(Clay& M,V Top,uint32 Petal,int Index)
{
    const Color Green=Dye(0x507f39);
    V Bend=Top*.55+V(4,-3,0);
    M.Rod(-Up*4,Bend,.77,.52,Green,6);
    M.Rod(Bend,Top,.53,.33,Green,6);
    for(int I=0;I<13;++I){
        const V P=I<8?Bend*(I*.12):FMath::Lerp(Bend,Top,.17*(I-8));
        const double A=I*2.4+Index,L=25.-I;
        V D(FMath::Cos(A),FMath::Sin(A),0),W=(Up^D)*(.25*L);
        V Ridge=P+D*(.56*L)+Up*(.38*L),Tip=P+D*L+Up*(.23*L);
        for(double S:{-1.,1.}){
            V Edge=Ridge+W*S-Up*1.7;
            Color Hue=Dye(S>0?0x75a740:0x598733,.73f+.036f*I);
            if(S>0){
                M.Tri(P,Ridge,Edge,Hue);
                M.Tri(Edge,Ridge,Tip,Hue);
            }else{
                M.Tri(P,Edge,Ridge,Hue);
                M.Tri(Edge,Tip,Ridge,Hue);
            }
        }
        M.Rod(P,Ridge,.27,.145,Dye(0xa9be57),4);
    }
    const V N=(Up+V(.33,-.24,.11*Index)).GetSafeNormal();
    const V U=(N^Up).GetSafeNormal(),W=N^U;
    // Cupped scalloped petals with a dark throat and fine radial veins.
    for(int I=0;I<5;++I){
        const double A=1.256637*I+Index;
        V D=U*FMath::Cos(A)+W*FMath::Sin(A),Across=N^D;
        V Previous,Last;
        for(int J=-5;J<=5;++J){
            const double T=J*.2;
            V Mid=Top+D*5+Across*(3.65*T)+N*(.34+T*T);
            V Edge=Top+D*(10.7-3*T*T-(J==0?.94:0))+Across*(5.34*T)+N*(2.3+1.25*T*T+.6*FMath::Cos(A));
            if(Index==0&&I==2&&J==0)Ladybird(M,FMath::Lerp(Mid,Edge,.52)+N*.57);
            if(J>-5){
                M.Tri(Top,Previous,Mid,Dye(Petal,.53f));
                M.Quad(Previous,Last,Edge,Mid,Dye(Petal,1.05f-.13f*T*T));
            }
            if(J%3==0)M.Rod(Mid+N*.09,FMath::Lerp(Mid,Edge,.71)+N*.1,.12,.023,Dye(Petal,.37),4);
            Previous=Mid;Last=Edge;
        }
    }
    M.Egg(Top,{2.7,2.7,1.85},Dye(0xba5010));
    for(int I=0;I<21;++I){
        double R=.52*FMath::Sqrt(double(I)),A=I*2.4;
        M.Egg(Top+V(R*FMath::Cos(A),R*FMath::Sin(A),1.86-.16*R*R),V(.49),Dye(I%3?0xffbd19:0xffe379),5,3);
    }
}

void Insect(Clay& Body,Clay& Left,Clay& Right,int I)
{
    const bool Bee=I<2;
    const Color Ink=Dye(0x251921),Gold=Dye(0xffb414);
    Body.Egg({0,0,0},Bee?V(1.56,1.48,1.55):V(2.65,.52,.63),Ink);
    Body.Egg({1.8,0,0},V(Bee?1.09:.68),Ink);
    if(Bee){
        Body.Egg({-1.68,0,0},{2.08,1.44,1.36},Gold,14,8);
        Body.Egg({-2.17,0,0},{.55,1.48,1.4},Ink,14,7);
        Body.Egg({-3.32,0,0},{.61,.98,.93},Ink);
        Body.Egg({.61,0,0},{.61,1.47,1.58},Gold);
    }
    for(double S:{-1.,1.}){
        V Tip=Bee?V(3.36,S*.96,1.43):V(4.63,S*1.6,1.73);
        Body.Rod({2,0,.25},Tip,.09,.055,Ink,5);
        Body.Egg(Tip,V(.16),Ink,5,3);
        Clay& Wing=S<0?Left:Right;
        if(Bee){
            for(int J=-1;J<=1;++J){
                V Knee(J,S*1.65,-1.14);
                Body.Rod({0,0,-.41},Knee,.15,.12,Ink,4);
                Body.Rod(Knee,{1.48*J,S*1.27,-1.87},.14,.06,Ink,4);
            }
            Body.Egg({-1,1.69*S,-1.19},V(.39),Gold);
            Wing.Egg({-1.3,S*2.26,1.05},{1.16,2.58,.135},Dye(0xdcfaff),12,4,FRotator(0,34*S,0));
            Wing.Rod({0,0,1.15},{-2.19,S*3.75,1.17},.079,.035,Dye(0x9da7a3),4);
        }else{
            const Color Hue=Dye(I==2?0xff8721:0x53c6ff);
            // Overlapping fore and hind wings, dark borders on both faces.
            for(int J=0;J<2;++J){
                V C=J?V(-2.44,S*3.21,.16):V(1.88,S*4.5,0);
                V R=J?V(3.09,3.6,.14):V(3.52,5.34,.14);
                FRotator Turn(0,S*(J?37:-32),0);
                Wing.Egg(C,R,Ink,16,4,Turn);
                Wing.Egg(C,R*V(.82,.81,1.6),Hue,16,5,Turn);
                for(int K=-2;K<=2;++K){
                    V Rim=C+Turn.RotateVector(V(R.X*FMath::Sin(.39*K),S*R.Y*FMath::Cos(.39*K),0)*.89);
                    Wing.Egg(Rim,V(.255),Dye(0xfff7dd),6,3);
                }
                Wing.Egg(C+V(0,S*1.6,0),{.69,.73,.34},Ink);
            }
        }
    }
}
}

void AWalker::BuildGardenLife()
{
    using namespace GardenMargin;
    auto* Root=Land->GetOwner();
    for(int I=0;I<UE_ARRAY_COUNT(Patch);++I){
        Clay Stem;
        Mallow(Stem,Patch[I].Crown,Patch[I].Petal,I);
        auto* Plant=Stem.Mount(Root,Lit,Land);
        Plant->SetRelativeLocation(Valley::At(Patch[I].Foot));
        Parts.Add(Patch[I].Name,Plant);
    }
    for(int I=0;I<UE_ARRAY_COUNT(Guests);++I){
        Clay Body,Left,Right;
        Insect(Body,Left,Right,I);
        auto* Bug=Body.Mount(Root,Lit,Land,false);
        Parts.Add(Guests[I].Body,Bug);
        Parts.Add(Guests[I].Left,Left.Mount(Root,Lit,Bug,false));
        Parts.Add(Guests[I].Right,Right.Mount(Root,Lit,Bug,false));
    }
    ShowGardenLife();
}

void AWalker::ShowGardenLife()
{
    using namespace GardenMargin;
    const bool Nearby=(XY(Position)-Point(-1050,-2230)).SizeSquared()<Sq(2050.);
    const double T=Day.Time;
    V Heads[UE_ARRAY_COUNT(Patch)];
    if(Nearby){
        const auto Air=BreezeResponse::Read(ValleyAir::Sample(T));
        for(int I=0;I<UE_ARRAY_COUNT(Patch);++I){
            auto* Stem=Parts.FindChecked(Patch[I].Name).Get();
            // At zero yaw a negative pitch carries the crown toward +X.
            const double Bob=1.34*FMath::Sin(T*1.87+I*.47)+.52*FMath::Sin(T*3.8+I);
            const FRotator Lean(-.32*Air.X+(.45+.55*Air.Gust)*Bob,0,
                                .32*Air.Y+.76*FMath::Sin(T*2.3+I*.59));
            Stem->SetRelativeRotation(Lean);
            Heads[I]=Stem->GetRelativeLocation()+Lean.RotateVector(Patch[I].Crown);
        }
    }
    const double Hour=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    const double Light=Ease(6.,7.4,Hour)*(1.-Ease(18.8,20.,Hour));
    for(int I=0;I<UE_ARRAY_COUNT(Guests);++I){
        const Visitor& Bug=Guests[I];
        auto* Body=Parts.FindChecked(Bug.Body).Get();
        const bool Active=Nearby&&Light>.08;
        if(Body->IsVisible()!=Active)Body->SetVisibility(Active,true);
        if(!Active)continue;
        V P;
        FRotator Pose;
        double Flutter;
        if(I<2){
            // Stay to feed, then rise and circle out over the neighbouring bed.
            const double Visit=T/(3.25+.31*I)+I*1.57;
            const int Stop=FMath::FloorToInt(Visit)%3;
            const double U=Ease(.37,1.,FMath::Frac(Visit)),Arc=FMath::Sin(UE_PI*U);
            const V A=Heads[I*3+Stop],B=Heads[I*3+(Stop+1)%3];
            P=FMath::Lerp(A,B,U)+V(0,0,4.08+.19*FMath::Sin(12*T));
            P+=Arc*V((I?44.:0.)+5*FMath::Sin(T*8),(I?0.:39.)+4*FMath::Cos(T*7),27.+4*FMath::Sin(T*9));
            Pose=FRotator(-16+22*Arc,54+120*Visit+19*FMath::Sin(T*3),11*Arc*FMath::Cos(T*7));
            Flutter=14+(5+41*Arc)*FMath::Sin(T*78+I);
        }else{
            const double A=T*(I==2?.83:.67)+I;
            const V Center=I==2?Heads[1]:Heads[4];
            V Drift(158*FMath::Sin(A),89*FMath::Sin(2*A),24*FMath::Cos(3*A)+6*FMath::Sin(7*A));
            P=Center+Drift+(I==2?V(81,122,37):V(162,78,19));
            Pose=FRotator(11*FMath::Sin(3*A),FMath::RadiansToDegrees(FMath::Atan2(178*FMath::Cos(2*A),158*FMath::Cos(A))),23*FMath::Sin(2*A));
            Flutter=29+47*FMath::Sin(33*A)*Ease(-1.,-.42,FMath::Cos(A*4));
        }
        Body->SetRelativeScale3D(V(Light));
        Body->SetRelativeLocationAndRotation(P,Pose);
        Parts.FindChecked(Bug.Left)->SetRelativeRotation(FRotator(0,0,Flutter));
        Parts.FindChecked(Bug.Right)->SetRelativeRotation(FRotator(0,0,-Flutter));
    }
}
