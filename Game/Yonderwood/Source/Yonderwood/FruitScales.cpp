#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace Orchard
{
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const Color Iron=Surface(Dye(0x393534),.8f),Brass=Surface(Dye(0xc88b3b),.8f);
const Color Rubbed=Surface(Dye(0xffdb87),.8f),Bronze=Surface(Dye(0x80502a),.8f);
const Color Green=Surface(Dye(0x25645e),.8f);
constexpr double Arm=37,Drop=34,Width=118,Depth=64;
const FName BeamKey(TEXT("OrchardBeam")),ApplesKey(TEXT("ApplePan")),WeightKey(TEXT("WeightPan"));

// The two smaller weights rest on the far side from the player's reach.
// A polished edge and a ring in the wood show where each one goes.
void SpareWeight(Clay& M,V Foot,double R)
{
    const Color Patina=Surface(Dye(0x695036),.8f);
    V P=Foot+Z*.06;
    for(int I=0;I<18;++I){
        V U=FRotator(0,20.*I,0).Vector(),W=FRotator(0,20.*I+20,0).Vector();
        M.Quad(P+U*R,P+U*(R+.6),P+W*(R+.6),P+W*R,
               Lumber(Dye(I%5?0x704324:0x976437),X));
    }
    V Shoulder=Foot+Z*R;
    M.Rod(Foot,Shoulder,R,.78*R,Patina,12);
    M.Rod(Shoulder,Shoulder+Z*.6,.78*R,.72*R,Brass,12);
    M.Rod(Shoulder+Z*.6,Shoulder+Z*2,.26*R,.35*R,Bronze,8);
    M.Rod(Shoulder+Z*2,Shoulder+Z*3,.45*R,.37*R,Rubbed,10);
}

void Counter(Clay& M,FRandomStream& G)
{
    // Local zero is the top of a pan at rest. Match the neighbouring trestle.
    M.Joinery=true;
    for(double S:{-1.,1.}){
        for(double T:{-1.,1.}){
            V Foot(48*S,23*T,-118);
            Hew(M,G,Foot,Foot+Z*82,9,9,Dye(0x784429));
            M.Box(Foot+Z*7,{10,10,5},Iron);
            V Nail(48*S,28*T,-43);
            M.Rod(Nail,Nail+Y*T,1.1,.72,Iron,7);
        }
        EasedBoard(M,{48*S,0,-91},Y*23,Z*4,6,Dye(0x825635));
        EasedBoard(M,{48*S,0,-43},Y*23,Z*7,6,Dye(0x8b5631));
        EasedBoard(M,{0,26*S,-43},X*53,Z*7,5,Dye(0x396e62));
    }
    EasedBoard(M,{0,0,-91},X*53,Z*5,7,Dye(0x895330));
    for(int I=0;I<4;++I)
        EasedBoard(M,{0,16.*I-24,-33},X*(Width/2),Y*7.9,6,Dye(0xad7446,G.FRandRange(.78,1.16)));

    SpareWeight(M,{-39,23,-30},5.2);
    SpareWeight(M,{-28,24,-30},3.8);

    // Knife slips on the cutting end and a tally nicked through the paint.
    for(int I=0;I<13;++I){
        V A(G.FRandRange(25,48),G.FRandRange(18,29),-29.93);
        M.Rod(A,A+V(G.FRandRange(-11,9),G.FRandRange(-8,1),0),.13,.04,I%3?Bronze:Rubbed,4);
    }
    for(int K=0;K<7;++K){
        V A(-39+K*2.4,28.55,-46);
        M.Rod(A,A+V(.75,0,G.FRandRange(5,7)),.3,.15,Surface(Dye(0xd6a76c),.8f),5);
    }
    M.Rod({-40,28.8,-41},{-30,28.8,-45.5},.25,.2,Rubbed,5);
}

void Stand(Clay& M)
{
    // Keep the upright behind the axle so the beam can swing freely in front.
    const V Foot(0,-7,-30),Hub=Z*Drop;
    M.Rod(Foot,Foot+Z*3,13,12,Dye(0x744022),24);
    M.Rod(Foot+Z*3,Foot+Z*4,12.1,11,Brass,24);
    M.Rod(Foot+Z*4,Foot+Z*9,10,5,Green,20);
    M.Rod(Foot+Z*9,Hub-Y*7,3.9,2,Iron,16);
    for(double H:{9.,12.,39.,57.}){
        V A=Foot+Z*H;
        double R=5.8-H*.045;
        M.Rod(A,A+Z*1.6,R,R-.4,Brass,16);
        M.Rod(A+Z*1.6,A+Z*2,R-.4,R-.9,Rubbed,16);
    }
    M.Rod(Hub-Y*9,Hub,3.3,2.5,Bronze,16);
    // A small fixed fan with a long centre scratch to read the balance.
    M.Rod(Hub-Y*7-Z*13,Hub-Z*13,2,2,Iron);
    auto Down=[](int I){return FRotator(I*5,0,0).RotateVector(-Z);};
    for(int I=-5;I<=5;++I){
        V D=Down(I);
        M.Rod(Hub+D*(I?13.2:11),Hub+D*16,.22,.26,I?Brass:Rubbed,5);
        if(I==5)break;
        V E=Down(I+1);
        M.Quad(Hub+D*10,Hub+E*10,Hub+E*17,Hub+D*17,Green);
        M.Rod(Hub+D*17,Hub+E*17,.5,.5,Brass);
    }
}

void Beam(Clay& M)
{
    for(double S:{-1.,1.}){
        V Axis=X*S,A=-Y*2.6,End=A+Axis*Arm;
        M.Rod(A,End,1.65,.95,Brass,10);
        // A bowed wrought brace leaves daylight between the two rails.
        auto Bow=[&](int I){
            return A+Axis*(5+I*3.5)-Z*(4.6*FMath::Sin(UE_PI*I/8.));
        };
        for(int I=0;I<8;++I)M.Rod(Bow(I),Bow(I+1),.61,.61,Bronze);
        M.Rod(A+Axis*19,Bow(4),.65,.65,Brass);
        for(double At:{7.,29.,32.})
            M.Rod(A+Axis*At,A+Axis*(At+1.3),1.92,1.8,Rubbed,10);
        M.Rod(End-Y*1.4,End+Y*1.4,2.45,2.45,Brass,14);
        M.Rod(End,End+Y*4,.9,.9,Iron);
        M.Rod(End+Y*3.7,End+Y*4.4,1.62,1.32,Rubbed,12);
    }
    M.Rod(-Y*4,Y*2,5,4.6,Brass,20);
    M.Rod(Y*2,Y*2.6,3.9,3.6,Green,20);
    M.Egg(Y*2.7,{2.4,1,2.4},Rubbed,12,6);
    M.Rod(Y*1.4,Y*1.4-Z*15,1.06,.12,Rubbed);

    // A forged lifting ring turns with the balance. Wear is brightest
    // at the crown where a hook would carry it.
    M.Rod(Z*4,Z*6,2.6,2,Bronze,12);
    M.Rod(Z*5.7,Z*6.5,2.4,2.2,Brass,12);
    auto Ring=[](int I){return Z*10+FRotator(22.5*I,0,0).Vector()*4.25;};
    for(int I=0;I<16;++I)
        M.Rod(Ring(I),Ring(I+1),.85,.85,I>=2&&I<6?Rubbed:Brass,7);
}

void Pan(Clay& M)
{
    // Follow a beaten sheet from the shallow interior over the rolled lip
    // and back beneath the bowl. Bright facets catch along the worn rim.
    struct Turn { double R,H; Color Tint; };
    const Turn Profile[]={{6,-5,Brass},{11,-3.8,Brass},{14.6,-.1,Rubbed},
                          {15,.55,Rubbed},{15.9,.25,Brass},{16,-.7,Bronze},
                          {15,-1.1,Brass},{11,-4.6,Bronze},{6,-5.8,Bronze}};
    M.Rod(-Z*5.8,-Z*5,6,6,Brass,32);
    for(int I=0;I<32;++I){
        V U=FRotator(0,I*11.25,0).Vector(),W=FRotator(0,(I+1)*11.25,0).Vector();
        for(int J=1;J<UE_ARRAY_COUNT(Profile);++J){
            const auto& A=Profile[J-1];
            const auto& B=Profile[J];
            M.Quad(U*A.R+Z*A.H,U*B.R+Z*B.H,W*B.R+Z*B.H,W*A.R+Z*A.H,
                   A.Tint*float(.85+.05*((I*5+J)%7)));
        }
    }
    // An eye on the end pin takes three taut wire stays. The near pair
    // leaves the lip clear so the hand can touch it between them.
    auto Eyelet=[](int I){return Z*(Drop-.6)+FRotator(I*30,0,0).Vector()*1.9;};
    for(int I=0;I<12;++I)M.Rod(Eyelet(I),Eyelet(I+1),.46,.46,Brass,6);
    const V Neck=Z*(Drop-3);
    M.Rod(Neck-Z,Neck+Z,1.24,1,Brass,10);
    for(int I=0;I<3;++I){
        V Lug=FRotator(0,30+120*I,0).Vector()*15.5;
        M.Egg(Lug,V(1.15),Bronze);
        M.Rod(Lug,Neck,.39,.36,Brass,6);
        for(double T:{.07,.87})
            M.Rod(FMath::Lerp(Lug,Neck,T),FMath::Lerp(Lug,Neck,T+.06),.61,.6,Rubbed,6);
    }
}

void Fruit(Clay& M,V P,uint32 Skin,double Turn,double Radius,double Height)
{
    // Round shoulders with a hollow at the stalk. Streak the skin in
    // different directions so the apples don't look turned on a lathe.
    int First=M.Points.Num();
    M.Egg(P,{Radius,Radius,Height},Dye(Skin),20,12);
    for(int I=First;I<M.Points.Num();++I){
        V& Vertex=M.Points[I];
        V D=Vertex-P;
        double A=FMath::Atan2(D.Y,D.X)+Turn,H=D.Z/Height;
        double WidthFactor=1+.13*H+.028*FMath::Cos(A*5);
        Vertex=P+V(D.X*WidthFactor,D.Y*WidthFactor,D.Z-1.3*Ease(.84,1,H));
        // One cheek ripens first. Fade the streaks before they meet at the poles.
        double Band=1-H*H;
        float Blush=float(Band*Ease(.23,.96,FMath::Cos(A)+.13*FMath::Cos(8*A)));
        Color Peel=FMath::Lerp(Dye(Skin),Dye(0xb3311d),Blush*.72f);
        M.Colors[I]=Surface(Peel*float(.88+.19*H+.06*Band*FMath::Cos(8*A)),1.f);
    }
    V Stem=P+Z*6.1+X*FMath::Cos(Turn);
    M.Rod(P+Z*2.65,Stem,.39,.24,Dye(0x553422),6);
}

void Weight(Clay& M)
{
    M.Rod(-Z*5,-Z*3,6,6.4,Iron,20);
    M.Rod(-Z*3,Z*3,6.4,4.6,Iron,20);
    M.Rod(Z*3,Z*4,4.6,4,Brass,20);
    for(int I=0;I<10;++I){
        auto Handle=[](int J){return Z*4+FRotator(J*18,0,0).Vector()*3.25;};
        M.Rod(Handle(I),Handle(I+1),.9,.9,Iron);
    }
    M.Rod(Y*5,Y*5.9,1.74,1.6,Brass,12);
    M.Rod(Y*5.9,Y*6.2,1,.94,Bronze,4);
}
}

void AWalker::FruitScales()
{
    using namespace Orchard;
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+5312);
    Clay Table,Lever,Apples,Mass;
    Counter(Table,G);
    Stand(Table);
    Table.Mount(Root,Grain,Land)->SetRelativeLocation(ScaleSpot());
    Map.Block(XY(ScaleSpot()),Width,Depth);
    Beam(Lever);
    Pan(Apples);
    Pan(Mass);
    Fruit(Apples,{-5,3,-.39},0xda6234,1.,4.65,4.7);
    Fruit(Apples,{5,3,-.39},0xe8a739,3.,5.05,4.55);
    Fruit(Apples,{0,-5.75,-.39},0x99ad42,5.,4.8,4.65);
    Fruit(Apples,{0,0,6.8},0xd33a23,2.,4.58,5.);
    Apples.Egg({-2.46,-.53,13.48},{2.45,1.13,.33},Dye(0x799331),9,4,FRotator(-20,15,0));
    Weight(Mass);
    Parts.Add(BeamKey,Lever.Mount(Root,Lit,Land))->SetRelativeLocation(ScaleSpot()+Z*Drop);
    Parts.Add(ApplesKey,Apples.Mount(Root,Lit,Land));
    Parts.Add(WeightKey,Mass.Mount(Root,Lit,Land));
    ShowScales();
}

void AWalker::ShowScales()
{
    using namespace Orchard;
    // Drive the first dip by hand. Release from rest into a damped swing,
    // fading the last fraction of a degree before a second tap is allowed.
    const double Age=Day.Road.ScaleAge,T=FMath::Max(0.,Age-.53);
    constexpr double Speed=UE_PI/.468,Drag=1.24;
    double Swing=FMath::Exp(-Drag*T)*(FMath::Cos(Speed*T)+Drag/Speed*FMath::Sin(Speed*T));
    FRotator Pitch(-21*Ease(.25,.53,Age)*Swing*(1-Ease(2.45,3.2,Age)),0,0);
    Parts.FindChecked(BeamKey)->SetRelativeRotation(Pitch);
    // Translate the entire bridle with its pin. Gravity keeps both pans level.
    V Offset=Pitch.Vector()*Arm;
    Parts.FindChecked(ApplesKey)->SetRelativeLocation(ScaleSpot()+Offset);
    Parts.FindChecked(WeightKey)->SetRelativeLocation(ScaleSpot()-Offset);
}
