#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const FName WingNames[]={TEXT("SpinnerWingNear"),TEXT("SpinnerWingFar")};
const FName WheelName(TEXT("SpinnerWheel"));
const V Perch(0,0,36);

// The turned boss and all six vanes share the spindle's local Y axis.
void WindRose(Clay& Wheel)
{
    const Color Ash=Dye(0xc68a4d),Cream=Dye(0xffe1a1),Red=Dye(0xb5452a);
    for(int I=0;I<6;++I){
        const double A=(I+.5)*UE_PI/3;
        const V D(FMath::Cos(A),0,FMath::Sin(A));
        const V T(-D.Z,0,D.X),Across=T*.94+V(0,.34,0),Front=T*.34-V(0,.94,0);
        Wheel.Rod(D*2,D*14,1.08,.82,Ash,8);
        // Leave bare timber around the edges of each painted spoon.
        const Point Outline[]={{7,-.9},{12,-3},{18,-4.5},{21,-3.6},{22.6,-1},
                               {22,1.9},{20,3.8},{17,4.4},{12,3.3},{7,1.2}};
        const V C=D*15;
        const Color Paint=Dye(I%2?0x397a75:0x285d64);
        auto Edge=[&](Point P){return D*P.X+Across*P.Y;};
        for(int J=0;J<UE_ARRAY_COUNT(Outline);++J){
            V P=Edge(Outline[J]),Q=Edge(Outline[(J+1)%UE_ARRAY_COUNT(Outline)]);
            V U=FMath::Lerp(P,C,.11)+Front*.81,W=FMath::Lerp(Q,C,.11)+Front*.81;
            Wheel.Tri(C+Front*.81,U,W,Paint*float(.93+.026*J));
            Wheel.Quad(P,Q,W,U,Ash);
            Wheel.Quad(P-Front*.68,Q-Front*.68,Q,P,Dye(0x89532e));
            Wheel.Tri(C-Front*.68,Q-Front*.68,P-Front*.68,Paint);
        }
        const V Mid=D*16+Front*.85;
        Wheel.Quad(Mid-D*4,Mid-Across*2.4,Mid+D*4,Mid+Across*2.4,Cream);
        const V Heart=Mid+Front*.04;
        Wheel.Quad(Heart-D*2.95,Heart-Across*1.58,Heart+D*2.95,Heart+Across*1.58,Red);
        for(double S:{-1.,1.}){
            const V Tip=Mid+Across*(S*3.05);
            Wheel.Rod(Tip-D*1.9,Tip+D*2.4,.19,.07,Cream,5);
        }
    }
    Wheel.Rod({0,9,0},{0,-2,0},1.16,1.38,Dye(0x514333),12);
    Wheel.Rod({0,2,0},{0,-2.2,0},4.3,4.8,Dye(0x844829),16);
    Wheel.Rod({0,-2.2,0},{0,-3,0},4.8,4.2,Red,16);
    Wheel.Rod({0,-3,0},{0,-3.48,0},3.75,3.48,Cream,16);
    Wheel.Egg({0,-3.3,0},{2.95,1.51,2.95},Dye(0xd59235),16,8);
    Wheel.Rod({0,-4.4,0},{0,-5.3,0},1.3,1,Dye(0x493626),6);
}

// Carve a single silhouette from tail root through crown. Tint the lower
// facets in warm ivory and carry the russet bib right up to the bill.
void Redbreast(Clay& Wood)
{
    struct Cut { double X,Z,Width,Height; };
    const Cut Shape[]={{-13,1,.5,.6},{-10,.3,3,3.2},{-7,-.4,5,5.3},{-3,-.6,6.4,6.8},
                       {0,0,7,7.5},{3,2,6.55,8.9},{6,3.6,5.78,9.1},{9,4.9,4.7,7.3},
                       {11,6.2,3.56,5},{12.4,6.8,2,2.9},{13,7,.35,.48}};
    constexpr int Sides=20;
    V Prev[Sides];
    for(int I=0;I<UE_ARRAY_COUNT(Shape);++I){
        const auto [X,Z,W,H]=Shape[I];
        const V Mid=Perch+V(X,0,Z);
        V Rim[Sides];
        for(int J=0;J<Sides;++J){
            double A=J*2*UE_PI/Sides;
            Rim[J]=Mid+V(0,W*FMath::Cos(A),H*FMath::Sin(A));
        }
        for(int J=0;J<Sides;++J){
            const int K=(J+1)%Sides;
            const double Level=(Rim[J].Z+Rim[K].Z)*.5-Perch.Z;
            const bool Bib=X>=6&&Level>-.8*X+1&&Level<8.7;
            Color Tint=Dye(Bib?0xc74a20:Level< -2?0xead19c:Level>8?0x654026:0x93603a);
            if(I)Wood.Quad(Prev[J],Prev[K],Rim[K],Rim[J],Lumber(Tint,{1,0,0}));
            if(!I||I==UE_ARRAY_COUNT(Shape)-1)Wood.Tri(Mid,Rim[J],Rim[K],Tint);
        }
        for(int J=0;J<Sides;++J)Prev[J]=Rim[J];
    }
    const Color Ink=Surface(Dye(0x271914),.8f),Ivory=Surface(Dye(0xffe7b8),.8f);
    Wood.Rod(Perch+V(11.7,0,7),Perch+V(18,0,7.7),1.57,.09,Ink,8);
    for(double S:{-1.,1.}){
        const V Eyelet=Perch+V(8,S*4.78,7.1);
        Wood.Egg(Eyelet,{1.53,.74,1.56},Ivory,12,7);
        Wood.Egg(Eyelet+V(.08,S*.35,0),{1.2,.84,1.24},Ink,12,7);
        Wood.Egg(Eyelet+V(.55,S*1.08,.52),V(.25),Ivory,7,4);
        V Foot=Perch+V(1,S*2.6,-11);
        Wood.Rod(Foot,Foot+V(-2,0,5),.74,.83,Ink);
        for(double Toe:{-.6,.6})Wood.Rod(Foot,Foot+V(3,Toe,-.8),.57,.35,Ink);
    }
    for(int I=-1;I<=1;++I){
        V Root=Perch+V(-8,I*1.1,.4),Tip=Perch+V(-24+2*FMath::Abs(I),I*3.8,7);
        EasedBoard(Wood,(Root+Tip)*.5,(Tip-Root)*.5,{0,1.8,0},1.6,Dye(I?0x593c2d:0x885b37));
    }
}

// The cottage bee is painted on the underside. It only comes into view
// when the wings lift. Local Y runs out from the hinge on each side.
void CarvedWing(Clay& Wing,double S)
{
    const Color Dark=Dye(0x442c21),Honey=Dye(0xefaa41),Milk=Dye(0xffe8b5);
    const Point Edge[]={{-4,0},{1,0},{3,3},{3,6},{1,10},{-3,14},{-7,16},
                        {-7.2,14.4},{-11,15.6},{-10.6,13.7},{-14,14.2},{-10,7}};
    const V Mid(-4,S*8,0),H(0,0,.69);
    auto At=[&](Point P){return V(P.X,P.Y*S,0);};
    for(int I=0;I<UE_ARRAY_COUNT(Edge);++I){
        V A=At(Edge[I]),B=At(Edge[(I+1)%UE_ARRAY_COUNT(Edge)]);
        if(S<0)Swap(A,B);
        Wing.Tri(Mid+H,A+H,B+H,Dye(I>=5&&I<=10?0x385557:0x467478));
        Wing.Tri(Mid-H,B-H,A-H,Dye(0x315456));
        Wing.Quad(A-H,B-H,B+H,A+H,Dye(0xb77b44));
    }
    for(int I=0;I<3;++I){
        const V Start(-1-2.2*I,S*4,.67),End(-5-3*I,S*(13-I*.5),.67);
        Wing.Rod(Start,End,.43,.13,Milk,6);
    }
    V Bee=Mid-V(0,0,.74);
    for(double Side:{-1.,1.})
        Wing.Egg(Bee+V(1,Side*1.97,0),{1.17,1.76,.18},Milk,9,4,FRotator(0,-Side*31,0));
    Wing.Egg(Bee,{2.7,1.39,.21},Honey);
    Wing.Egg(Bee+V(2.33,0,-.06),{.93,.93,.2},Dark);
    for(double X:{-1.19,.55})Wing.Egg(Bee+V(X,0,-.12),{.39,1.38,.22},Dark);
}

// A low hurdle along the first two spans. Alternate the osiers around
// each stake, keeping the older pair of rails visible above and below.
void Willow(Clay& Wood,FRandomStream& G,Point Post)
{
    for(int Bay=0;Bay<2;++Bay){
        auto Along=[&](double T){return Valley::At(Post+Point(0,150*(Bay+T)));};
        for(int I=1;I<6;++I){
            V Foot=Along(I/6.);
            Wood.Rod(Foot-V(0,0,3),Foot+V(0,0,G.FRandRange(53,60)),1.76,1.41,Dye(0x83522c),7);
        }
        for(int Course=0;Course<7;++Course){
            V Prev;
            Color Bark=Dye(Course%3?0xad7949:0x8d5a34,G.FRandRange(.79,1.13));
            for(int I=0;I<=24;++I){
                double T=I/24.;
                double X=(Course%2?-2.52:2.52)*FMath::Cos(6*UE_PI*T);
                V P=Along(T)+V(X,0,28.6+2.48*Course+.67*FMath::Sin(T*10+Course*.38));
                if(I)Wood.Rod(Prev,P,1.24-.25*T,1.23-.25*T,Bark,5);
                Prev=P;
            }
        }
    }
}

void HerbLeaves(Clay& Greens,FRandomStream& G,V P,V Axis,bool Sage)
{
    const V Up(0,0,1),Side=Up^Axis;
    const Color Tint=Dye(Sage?0x76936a:0x649138,G.FRandRange(.68,1.18));
    const double L=G.FRandRange(8,15);
    V End=P+Axis*L+Up*G.FRandRange(-1,7);
    V Prev=P,Edge=V::ZeroVector;
    const V Rib=Side*.14;
    for(int I=1;I<=6;++I){
        double T=I/6.,Curve=FMath::Sin(UE_PI*T);
        V C=FMath::Lerp(P,End,T)+Up*Curve*3;
        Greens.Quad(Prev-Rib,C-Rib,C+Rib,Prev+Rib,Sage?Dye(0xbbc18b):Tint);
        if(Sage){
            V Span=Side*(.15+2.75*Curve);
            for(double S:{-1.,1.}){
                V A=Prev+Edge*S-Up*(Edge.Size()*.19),B=C+Span*S-Up*(Span.Size()*.19);
                Color Green=Tint*float(S<0?.77:1.04);
                if(I==1)Greens.Tri(Prev+Rib*S,C+Rib*S,B,Green);
                else Greens.Quad(Prev+Rib*S,C+Rib*S,B,A,Green);
            }
            Edge=Span;
        }else{
            for(double S:{-1.,1.}){
                V Tip=Prev+Axis*2.6+Side*((1.2+Curve*2.8)*S)+Up*1.7;
                Greens.Tri(Prev-Axis*.3,Prev+Axis*.5,Tip,Tint);
            }
        }
        Prev=C;
    }
}

void HerbPatch(Clay& Greens,FRandomStream& G,Point Bed,bool Sage)
{
    const V Up(0,0,1);
    int Count=G.RandRange(6,10);
    for(int I=0;I<Count;++I){
        const int First=Greens.Points.Num();
        const V Out=FRotator(0,I*137.51+G.FRandRange(-32,32),0).Vector();
        const V Base=Valley::At(Bed+XY(Out)*G.FRandRange(2,11),-3);
        const double H=G.FRandRange(.67,1.13)*(Sage?62:42);
        const V Mid=Base+Out*7+Up*(H*.54),Tip=Base+Out*G.FRandRange(8,17)+Up*H;
        Color Green=Dye(Sage?0x637745:0x738337);
        Greens.Rod(Base,Mid,.37,.29,Green,5);
        Greens.Rod(Mid,Tip,.29,.17,Green,5);
        for(int Leaf=0;Leaf<5;++Leaf)
            HerbLeaves(Greens,G,FMath::Lerp(Base,Mid,.21+.18*Leaf),FRotator(0,I*64+Leaf*149,0).Vector(),Sage);
        if(Sage){
            Color Bloom=Dye(I%3?0x8461a8:0x9279ba,G.FRandRange(.8,1.23));
            for(int J=0;J<13;++J){
                V Root=FMath::Lerp(Tip,Mid,J*.043);
                V D=FRotator(0,J*138+I*73,0).Vector();
                V Lip=Root+D*(.68+J*.14)+Up*1.41;
                Greens.Rod(Root,Lip,.42,.7,Bloom,5);
                Greens.Egg(Lip,{1.04,.88,1.15},Bloom*1.39f,6,4);
            }
        }else{
            const V N=(Up+Out*.54).GetSafeNormal(),U=(N^Out).GetSafeNormal(),W=N^U;
            for(int J=0;J<13;++J){
                double Angle=2*UE_PI*J/13;
                V D=U*FMath::Cos(Angle)+W*FMath::Sin(Angle),Across=(N^D)*.73;
                V Rim=Tip+D*G.FRandRange(2.6,3.45)-N*G.FRandRange(0,1.6);
                Greens.Quad(Tip,Rim-Across,Rim+D*.71,Rim+Across,Dye(0xfff4db));
            }
            Greens.Egg(Tip+N*.3,{1.31,1.31,1.16},Dye(0xe9a528),8,5);
        }
        for(int K=First;K<Greens.Points.Num();++K)
            Greens.Colors[K].A=.44f*Ease(0,H,Greens.Points[K].Z-Base.Z);
    }
}
}

void AWalker::GardenSpinner()
{
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+7583);
    const V Spindle=SpinnerSpot();
    const Color Oak=Dye(0x855533);
    Clay Frame,Wheel;
    Frame.Joinery=true;
    // Socket into the original 63 cm post. The wheel runs clear of the cap.
    Hew(Frame,G,{0,0,-72},{0,0,22},9,9,Oak);
    EasedBoard(Frame,{0,0,-67},{8,0,0},{0,8,0},4.2,Dye(0x694328));
    EasedBoard(Frame,{0,0,22},{12,0,0},{0,6,0},4,Dye(0x9e6638));
    for(double Z:{-61.,-57.,15.})Frame.Rod({0,0,Z},{0,0,Z+2},7.1,7.1,Dye(0x97542e),8);
    Frame.Rod({0,5,0},{0,-7,0},3.2,3.4,Dye(0x523524),12);
    for(double S:{-1.,1.})
        Frame.Rod(Perch+V(-5.6,S*5.9,2),Perch+V(.6,S*5.9,2),1.08,1.08,Dye(0x463b2b));
    Redbreast(Frame);
    auto* Stand=Frame.Mount(Root,Grain,Land);
    Stand->SetRelativeLocation(Spindle);

    // Use local colours on moving wood so the projected grain stays put.
    WindRose(Wheel);
    auto* Rotor=Wheel.Mount(Root,Lit,Stand);
    Rotor->SetRelativeLocation({0,-10,0});
    Parts.Add(WheelName,Rotor);
    for(int I=0;I<2;++I){
        const double S=I?1.:-1.;
        Clay Wing;
        CarvedWing(Wing,S);
        auto* Hinge=Wing.Mount(Root,Lit,Stand);
        Hinge->SetRelativeLocation(Perch+V(-1,S*5.9,2));
        Parts.Add(WingNames[I],Hinge);
    }
    ShowSpinner();

    Clay Wattle,Herbs;
    Wattle.Joinery=true;
    const Point Post=XY(Spindle);
    Willow(Wattle,G,Post);
    Wattle.Mount(Root,Grain,Land);
    for(Point Offset:{Point(15,29),Point(19,76),Point(15,181),Point(18,281)})
        HerbPatch(Herbs,G,Post+Offset,true);
    for(Point Offset:{Point(27,6),Point(31,51),Point(13,128),Point(24,209),Point(20,311)})
        HerbPatch(Herbs,G,Post+Offset,false);
    Herbs.Mount(Root,Wind,Land,false);
}

void AWalker::ShowSpinner()
{
    // Four turns under constant friction, one lift per revolution. The
    // pinned wings and the vanes always come back to the same resting pose.
    double Remaining=FMath::Clamp((4.-Day.Yard.SpinAge)/3.8,0.,1.);
    double Turns=4*(1-Remaining*Remaining);
    double Lift=18-44*FMath::Cos(Turns*2*UE_PI);
    Parts.FindChecked(WheelName)->SetRelativeRotation(FRotator(Turns*360,0,0));
    Parts.FindChecked(WingNames[0])->SetRelativeRotation(FRotator(0,0,Lift));
    Parts.FindChecked(WingNames[1])->SetRelativeRotation(FRotator(0,0,-Lift));
}
