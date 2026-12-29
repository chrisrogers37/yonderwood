#include "Evening.h"
#include "Woodwork.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
// The inner edge pulls towards the jamb at the tie. Let the cloth
// open out again below it, with deeper folds just above the sill.
void WindowLinen(Clay& Cloth,V Rod,V Across,V Inward)
{
    const double Drop[]={0,19,42,65,73,79,91,113,116,118,124};
    auto Fold=[&](int I,int J){
        double T=I/24.,D=Drop[J],Wave=FMath::Cos(T*8*UE_PI);
        double Pull=FMath::Exp(-Sq((D-76.)/26.));
        double Width=44.-29.*Pull;
        double Billow=FMath::Sin(D*.025)*5.+Wave*(3.8-2.7*Pull);
        return Rod+Across*(56.+T*Width+Pull*27.)+Inward*(J?Billow+4.:1.)-V(0,0,D+Wave*D*.009);
    };
    const bool Reverse=((Across^V(0,0,-1))|Inward)<0;
    for(int I=0;I<24;++I)for(int J=0;J+1<int(UE_ARRAY_COUNT(Drop));++J){
        uint32 Tint=J==4?0x456465:J==7?0x906146:J==9?0x517071:0xebd4ad;
        int A=Reverse?I+1:I,B=Reverse?I:I+1;
        Cloth.Quad(Fold(A,J),Fold(B,J),Fold(B,J+1),Fold(A,J+1),
                   Dye(Tint,.85+.1*FMath::Cos((I+.5)*UE_PI/3.)));
    }
}

void TableLinen(Clay& Cloth,V Center)
{
    // The loaf and candle sit 1.6 cm above the boards. Keep the middle
    // nearly flat, then turn the cloth down over both edges.
    const double Profile[][2]={{0,1.5},{42,1.5},{51,1.42},{52.8,.78},{53.7,-.6},{54.4,-13},{54.8,-17}};
    for(double S:{-1.,1.}){
        auto Hem=[&](int I,int J){
            double X=I-16.,Fold=FMath::Sin(X*.79+S*Profile[J][0]*.018);
            double Drop=Profile[J][1],Drape=FMath::Max(-Drop/17.,0.);
            return Center+V(X,S*(Profile[J][0]+Fold*Drape*.96),Drop+Fold*(.08+Drape*.7));
        };
        for(int I=0;I<32;++I){
            int Stripe=FMath::Min(I,31-I);
            auto C=Dye(Stripe==2||Stripe==5||Stripe==6?0x9b3930:Stripe==4?0xca9053:0xf0d7aa);
            int A=S<0?I+1:I,B=S<0?I:I+1;
            for(int J=0;J<6;++J)
                Cloth.Quad(Hem(A,J),Hem(B,J),Hem(B,J+1),Hem(A,J+1),C);
            V Fringe=Hem(I,6);
            Cloth.Rod(Fringe,Fringe+V(.18,S*.62,-3.8-.4*(I%3)),.42,.24,C,4);
        }
        // Small woven lozenges echo the large floor runner, continuing the
        // border across the bend. Follow the actual cloth surface.
        for(int I:{8,24})for(int J=0;J<7;++J){
            auto Stitch=[&](int X,double Y){
                return FMath::Lerp(Hem(X,0),Hem(X,1),(J+Y)/7.)+V(0,0,.044);
            };
            int Step=S>0?1:-1;
            Cloth.Quad(Stitch(I,.11),Stitch(I+Step,.5),Stitch(I,.89),Stitch(I-Step,.5),Dye(0x41616b));
        }
        for(int I:{0,32})for(int J=0;J<3;++J){
            V A=Hem(I,J),B=Hem(I,J+1);
            if((I==0)==(S<0))Swap(A,B);
            Cloth.Quad(A,B,V(B.X,B.Y,Center.Z),V(A.X,A.Y,Center.Z),Dye(0xc7ab84));
        }
    }
}

// The hollows of the spoons and the dark turned rings are visible at
// sitting height. Keep the centre of each trencher flush with the bowl.
void PlaceSetting(Clay& M,V Base,double Facing)
{
    const V Z(0,0,1);
    auto Rim=[&](int I,double R,double H){
        double A=I*UE_PI/24.;
        return Base+V(R*FMath::Cos(A),R*FMath::Sin(A),H);
    };
    const double Profile[][2]={{14.8,0},{16,.68},{15.64,1.36},{15.23,1.42},
        {14.89,1.27},{14.71,1.39},{14.15,1.39},{13.87,1.17},{12.6,1.}};
    const uint32 Tones[]={0x7c492c,0xb77947,0xd8a86a,0x774729,
        0x926038,0xd8a86a,0x804b2d,0xc89359};
    const Color Maple=Surface(Dye(0xbb8851),.1f);
    for(int I=0;I<48;++I){
        auto Edge=[&](int J,int K){return Rim(J,Profile[K][0],Profile[K][1]);};
        for(int K=0;K<8;++K)
            M.Quad(Edge(I,K),Edge(I+1,K),Edge(I+1,K+1),Edge(I,K+1),Surface(Dye(Tones[K]),.1f));
        M.Tri(Base+Z,Edge(I,8),Edge(I+1,8),Maple);
        if(I%3==0)
            M.Quad(Rim(I-1,14.42,1.41),Rim(I,14.69,1.41),Rim(I+1,14.42,1.41),
                   Rim(I,14.15,1.41),Surface(Dye(0x835632),.1f));
    }
    V Spoon=Base+V(8*Facing,-24,2.44);
    V Along=V(1,.14,0).GetSafeNormal()*Facing,Across=Z^Along;
    Color Pear=Surface(Dye(0xbe844d),.1f);
    V End=Spoon-Along*22-Z*1.14;
    M.Rod(End,Spoon-Along*3-Z*.57,1.26,.78,Pear,12);
    M.Egg(End,{1.94,1.54,1.21},Pear,12,6);
    for(double Offset:{2.4,3.23,15.}){
        V Band=End+Along*Offset+Z*(Offset*.03);
        double R=1.36-.023*Offset;
        M.Rod(Band,Band+Along*.44,R,R,Surface(Dye(0x774128),.1f),12);
    }
    auto Hollow=[&](int I,double R,double Height){
        double A=I*UE_PI/12.;
        return Spoon+Along*(4.46*R*FMath::Cos(A))+Across*(2.94*R*FMath::Sin(A))+Z*Height;
    };
    for(int I=0;I<24;++I){
        auto Band=[&](double R,double H,double Next,double Rise,Color C){
            M.Quad(Hollow(I,R,H),Hollow(I+1,R,H),Hollow(I+1,Next,Rise),Hollow(I,Next,Rise),C);
        };
        Band(.24,-2.44,.73,-1.66,Pear);
        Band(.73,-1.66,1.,0.,Pear);
        Band(1.,0.,.86,.12,Surface(Dye(0xe9b970),.1f));
        Band(.86,.12,.62,-1.17,Surface(Dye(0xa46738),.1f));
        M.Tri(Spoon-Z*1.79,Hollow(I,.62,-1.17),Hollow(I+1,.62,-1.17),Surface(Dye(0x86512d),.1f));
        M.Tri(Spoon-Z*2.44,Hollow(I+1,.24,-2.44),Hollow(I,.24,-2.44),Pear);
    }
}

// A shallow arch under the lintel. The hanging chain and bail sit behind it.
void HearthArch(Clay& M)
{
    const uint32 Stone[]={0x8a7e6f,0x736657,0x817566,0x897969,0xa39178,0x847863,0x74675b,0x907e68,0x776c60};
    const V Front(0,1,0);
    auto Spring=[](double T,bool Crown){
        return V(-6.+T*(Crown?66.:55.),-3256,Crown?190.:176.-29.*T*T);
    };
    for(int I=0;I<9;++I){
        double A=(I-4.5)/4.5,B=(I-3.5)/4.5;
        V Face[]={Spring(A,false),Spring(A,true),Spring(B,true),Spring(B,false)};
        V Center=(Face[0]+Face[1]+Face[2]+Face[3])*.25;
        Color Hue=Surface(Dye(Stone[I]),.5f);
        auto Bevel=[&](int J){
            return FMath::Lerp(Face[J],Center,.14)+Front*(I==4?9.:5.+FMath::Sin(I*11.+J));
        };
        for(int J=0;J<4;++J){
            int K=(J+1)%4;
            M.Quad(Face[J]-Front*21,Face[K]-Front*21,Face[K],Face[J],Surface(Hue*.52f,.5f));
            M.Quad(Face[J],Face[K],Bevel(K),Bevel(J),Surface(Hue*(J==3?.48f:.76f),.5f));
            M.Tri(Bevel(J),Bevel(K),Center+Front*(I==4?10.:6.),Hue);
        }
    }
}

// Two well-used copper utensils hang on forged hooks over the stone cheeks.
void HearthCopper(Clay& M,V Pin,bool Pan)
{
    const V Out(0,1,0),Down(0,0,-1);
    const Color Iron=Surface(Dye(0x382f2c),.84f),Brass=Surface(Dye(0xefbc78),.84f);
    const Color Copper=Surface(Dye(0xae6039),.84f);
    M.Rod(Pin-Out*18,Pin+Out*3,1.4,1.08,Iron);
    M.Rod(Pin+Out*3,Pin+Out*4-Down*4,1.12,.92,Iron);
    auto Loop=[&](int I){
        double T=I*UE_PI/7.;
        return Pin+V(3.3*FMath::Cos(T),0,3.5*FMath::Sin(T)-2.1);
    };
    for(int I=0;I<14;++I)M.Rod(Loop(I),Loop(I+1),.75,.75,Brass,6);
    double Reach=Pan?30.:43.;
    M.Rod(Pin+Down*5,Pin+Down*Reach,1.56,1.22,Iron,10);
    M.Rod(Pin+Down*7,Pin+Down*21,2.1,1.86,Dye(0x76432a),12);
    for(double H:{6.,8.,20.,22.})M.Rod(Pin+Down*H,Pin+Down*(H+1.03),2.17,2.17,Brass,12);
    if(Pan){
        V P=Pin+Down*(Reach+12.);
        M.Rod(P-Out*2,P+Out*4,11.75,14.6,Copper,28);
        M.Rod(P+Out*4,P+Out*4.76,14.84,14.82,Brass,28);
        M.Rod(P+Out*4.76,P+Out*4.89,13.87,13.51,Iron,28);
        for(double S:{-1.,1.})M.Egg(P+V(S*2.4,5,10),V(.82),Brass,7,4);
    }else{
        V P=Pin+Down*Reach+Out*5;
        M.Egg(P,{8.44,7.25,7.61},Copper,18,9);
        M.Rod(P-Down*3.,P-Down*4.05,8.61,8.65,Brass,20);
        M.Rod(P-Down*4.05,P-Down*4.17,8.,7.82,Iron,20);
    }
}

// A narrow, red-striped shelf cloth marks the place even between batches.
void PantryLinen(Clay& Cloth)
{
    static constexpr double Fold[][2]={{189,114},{157,114},{155.6,113.1},{155.2,112},
        {155,105},{154.9,103.8},{154.9,102}};
    auto Edge=[](int I,int J){
        double Drape=FMath::Max(0.,112.-Fold[J][1])/10.;
        double Wave=FMath::Cos(I*.91);
        return V(Fold[J][0]-.41*Drape*Wave,-2984+(I-20)*1.8,Fold[J][1]+Drape*Wave*.45);
    };
    for(int I=0;I<40;++I){
        int Stripe=FMath::Min(I,39-I);
        for(int J=0;J<6;++J){
            bool Red=Stripe==1||Stripe==3||J==4;
            Cloth.Quad(Edge(I,J),Edge(I+1,J),Edge(I+1,J+1),Edge(I,J+1),
                       Dye(Red?0xa62238:Stripe<3?0xffe0ae:0xe2c08d));
        }
    }
}

const V LavenderHook(222,-3186,243);
const FName SprigName(TEXT("Lavender"));
const FName PetalNames[]={TEXT("PetalLeft"),TEXT("PetalMiddle"),TEXT("PetalRight")};
// Three forward-facing spikes give the loose florets a known point of departure.
const V FrontTips[]={{-9,-7,-42},{-11,0,-47},{-9,6,-39}};

FRotator BrushSwing(double Time)
{
    double Decay=FMath::Exp(-1.6*Time);
    return {7.*Decay*FMath::Sin(6.5*Time),0.,-19.*Decay*FMath::Sin(7.2*Time)};
}

void DryLavender(Clay& Herbs,V Hook,FRandomStream& G,int Bunch)
{
    const V Z(0,0,1),Tie=Hook-Z*12;
    const Color Straw=Dye(0xd5ac72),Stem=Dye(0xa69e63);
    Herbs.Rod(Hook,Tie,.48,.44,Straw,6);
    for(int J=0;J<17;++J){
        // Keep the previous five draws per stem so the window and mantel stay put.
        double Angle=J*2.4+Bunch+G.FRandRange(-.24,.24);
        double Span=G.FRandRange(.83,1.14)*FMath::Sqrt(J+1.)*3.;
        double Drop=G.FRandRange(41,55)-Span*.38;
        double Tone=G.FRandRange(.78,1.25);
        double Cut=G.FRandRange(3,7);
        V Radial(FMath::Cos(Angle),FMath::Sin(Angle),0);
        V Tip=Hook+Radial*Span-Z*Drop;
        if(Bunch==2&&J<3)Tip=Hook+FrontTips[J];
        V Neck=Tie+Radial*Span*.14;
        V Axis=(Tip-Neck).GetSafeNormal();
        Herbs.Rod(Neck-Axis*Cut,Tip,.33,.15,Stem*Tone,5);
        // Opposed, narrow sage-green leaves curling away from each stalk.
        for(int S:{-1,1}){
            V Base=Neck+Axis*(5.+J%6);
            V Mid=Base+Radial*(S*3.)+Axis*3.;
            V Edge=(Z^Radial)*.89;
            V End=Mid+Radial*(S*1.7)+Axis*4.;
            V Ridge=Mid+Radial*(S*.5);
            for(int Side:{-1,1}){
                V Margin=Mid+Edge*Side;
                Color Tint=Dye(Side<0?0x73805a:0x95a36e,Tone);
                Herbs.Quad(Base,Margin,End,Ridge,Tint);
                Herbs.Quad(Base,Ridge,End,Margin,Tint);
            }
        }
        // Leave a little bare stem between the lower whorls. Buds close up at the tip.
        for(int K=0;K<6;++K){
            V Node=Tip-Axis*(K*1.35+K*K*.16);
            double R=.56+K*.067;
            Herbs.Egg(Node,V(R),Dye(0x66547a,Tone),5,3);
            for(int S=0;S<3;++S){
                double A=Angle+K*1.12+S*2.*UE_PI/3.;
                V Facing(FMath::Cos(A),FMath::Sin(A),0);
                V Dir=(Facing*.63+Axis).GetSafeNormal();
                Herbs.Egg(Node+Dir*R,{1.11,R*.8,R*.72},
                          Dye((K+J+S)%4?0x997bbe:0xc2a0de,Tone),5,3,Dir.Rotation());
            }
        }
    }
    for(int I=-1;I<=1;++I)
        Herbs.Rod(Tie+Z*(I*.8-.42),Tie+Z*(I*.8+.42),2.54,2.43,I?Straw:Dye(0xb68b55),14);
    V Knot=Tie+V(-2.5,0,0);
    Herbs.Egg(Knot,{1.1,1.4,.95},Straw);
    for(int S:{-1,1}){
        V Bend=Knot+V(-1,S*2.,-2);
        Herbs.Rod(Knot,Bend,.36,.32,Straw,5);
        Herbs.Rod(Bend,Bend+V(-.4,S*1.3,-4.+S),.32,.21,Straw,5);
    }
}
}

void AWalker::ShowLavender()
{
    // Allow the hand to reach the bundle first. All motion uses active play time.
    double Time=FMath::Max(0.,Day.Home.BrushAge-.20);
    Parts.FindChecked(SprigName)->SetRelativeRotation(BrushSwing(Time));
    for(int I=0;I<3;++I){
        auto* Petal=Parts.FindChecked(PetalNames[I]).Get();
        double Release=.16+.13*I,T=Time-Release;
        bool Visible=T>=0&&Day.Home.BrushAge<10.;
        Petal->SetVisibility(Visible);
        if(!Visible)continue;
        V Start=LavenderHook+BrushSwing(Release).RotateVector(FrontTips[I]);
        // Accelerate briefly, then flutter at terminal speed until the floorboards.
        double Speed=76.+I*8.;
        double Landing=(Start.Z-22.27)/Speed+.12;
        T=FMath::Min(T,Landing);
        double Fall=Speed*(T<.24?T*T/.48:T-.12);
        V Drift(-T*(8.+I)+3.*FMath::Sin(7.*T),(I-1)*T*9.+5.*FMath::Sin((5.+I)*T),-Fall);
        Petal->SetRelativeLocationAndRotation(Start+Drift,
            FRotator(0,157*T+I*97,58*FMath::Sin(11.*T)*FMath::Min(1.,(Landing-T)*6.)));
    }
}

void AWalker::Cottage()
{
    auto* Root=Land->GetOwner();
    Clay Frame,Cloth,Embers,Flame;
    Frame.Joinery=true;
    FRandomStream G(Map.Seed+11);
    const Color Oak=Dye(0x5e402b),Pale=Surface(Dye(0xe1c9a3),.4f),Iron=Dye(0x372e2a),Linen=Dye(0xffeacc),Blue=Dye(0x3b616c);
    auto Wood=[&](){return Dye(0x805b3e,G.FRandRange(.66,1.24));};
    auto Solid=[&](V P,V Dim,Color Tint){
        Frame.Box(P,Dim,Tint);
        Map.Block(XY(P),Dim.X,Dim.Y);
    };
    // South opening. Different floorboard lengths and a pair of stone steps.
    Frame.Box({-487,-2984,6},{119,286,30},Surface(Dye(0x898072),.5f));
    Frame.Box({-555,-2984,1},{52,286,20},Surface(Dye(0x817664),.5f));
    for(int I=0;I<40;++I)
    {
        double Y=-3413+22*I;
        double Cut=G.FRandRange(-270,65);
        EasedBoard(Frame,{(Cut-430)*.5,Y,11},{(Cut+430)*.5,0,0},{0,10.85,0},22,Wood());
        EasedBoard(Frame,{(Cut+267)*.5,Y,11},{(267-Cut)*.5,0,0},{0,10.85,0},22,Wood());
        for(int S:{-1,1})for(int T:{-1,1}){
            V Nail(Cut+S*4.,Y+T*6.,22);
            Frame.Egg(Nail,{.78,.71,.11},Iron,7,4);
        }
    }
    for(int S:{-1,1})
    {
        double Y=-2984+S*259;
        Map.Block({-430,Y},28,362);
        for(int J:{-1,1})Frame.Box({-430,Y+J*137.,174},{28,88,396},Pale);
        Frame.Box({-430,-2984+S*79,152},{36,15,270},Oak);
        Frame.Box({-429,-2984+S*259,297},{42,378,18},Wood());
    }
    Frame.Box({-430,-2984,310},{35,156,124},Oak);
    Frame.Box({-443,-2984,382},{58,962,26},Oak);
    // Framed windows with deep sills, curtain folds and real openings.
    auto Window=[&](V Mid,bool Side){
        auto Part=[&](V Offset,V Size,Color C){
            if(Side){Swap(Offset.X,Offset.Y);Swap(Size.X,Size.Y);}
            Frame.Box(Mid+Offset,Size,C);
        };
        Part({0,0,64},{30,186,129},Pale);
        Part({0,0,305},{30,186,144},Pale);
        for(int I=-2;I<=2;++I)Part({0,42.*I,181},{20,6,116},Oak);
        for(int I=-1;I<=1;++I)Part({0,0,181.+I*56},{23,177,6},Wood());
        Part({0,0,123},{63,213,9},Wood());
        // The crockery shelf reaches through the recess on the east wall.
        if(Side&&Mid.Y>-2984)return;
        V Across=Side?V(1,0,0):V(0,1,0);
        V Inward=Side?V(0,Mid.Y<-2984?1:-1,0):V(Mid.X<0?1:-1,0,0);
        V Rod=Mid+Inward*22+V(0,0,254);
        Frame.Rod(Rod-Across*120,Rod+Across*120,2.5,2.5,Wood(),12);
        for(int S:{-1,1}){
            Frame.Egg(Rod+Across*S*120,{4.4,4.4,4.4},Oak);
            Frame.Box(Rod+Across*S*108-Inward*5,{11,11,11},Oak);
            WindowLinen(Cloth,Rod,Across*S,Inward);
        }
    };
    for(double Y:{-3243.,-2725.})Window({-430,Y,0},false);
    Solid({267,-3248,183},{27,352,392},Pale);
    Solid({267,-2925,183},{27,301,392},Pale);
    Solid({267,-2565,183},{27,69,392},Pale);
    Window({267,-2683,0},false);
    Map.Block({267,-2683},25,185);
    for(double Y:{-3424.,-2544.})
    {
        Solid({-345,Y,180},{170,27,392},Pale);
        Solid({93,Y,180},{351,27,392},Pale);
        Window({-171,Y,0},true);
        Map.Block({-171,Y},182,25);
        Frame.Tri({-430,Y,368},{267,Y,368},{-82,Y,624},Pale);
        for(int I=0;I<6;++I)Frame.Box({-421.+I*136,Y,184},{19,48,387},Wood());
        Frame.Box({-82,Y,352},{720,51,26},Oak);
    }
    for(int I=0;I<5;++I)
    {
        double Y=-3420+216*I;
        Frame.Box({-82,Y,327},{730,20,24},Wood());
        for(int S:{-1,1})Frame.Rod({-82,Y,617},{-82+S*374.,Y,348},15,15,Oak,6);
    }
    for(int S:{-1,1})
    {
        Frame.Box({-82+S*198.,-2984,490},{490,1020,19},Oak,FRotator(-S*34,0,0));
        Tiling(Frame,G,{-82.+S*9,-3484,645},{0,1,0},{S*21.,0,-14.15},44,20,23.);
        for(int J=0;J<19;++J)
            Hew(Frame,G,{-82.+S*337,-3459.+J*52,397},{-82.+S*426,-3459.+J*52,335},13,16,Oak);
    }
    // The small, offset attic gable breaks up the long run of weathered roof.
    constexpr double Loft=-3218;
    const Color Soot=Dye(0x382b22),Plaster=Surface(Dye(0xcfb993),.4f);
    Frame.Box({-363,Loft,505},{10,164,122},Plaster);
    Frame.Tri({-369,Loft-83,558},{-369,Loft+83,558},{-369,Loft,640},Plaster);
    Frame.Box({-370,Loft,506},{12,103,94},Soot);
    for(double Side:{-1.,1.}){
        Frame.Tri({-362,Loft+Side*82,440},{-362,Loft+Side*82,565},{-187,Loft+Side*82,565},Plaster);
        Tiling(Frame,G,{-394,Loft+Side*6,652},{1,0,0},{0,Side*16,-16},13,7,22.);
        Hew(Frame,G,{-409,Loft+Side*112,534},{-409,Loft-Side*9,658},13,16,Oak);
        Hew(Frame,G,{-373,Loft+Side*72,438},{-373,Loft+Side*72,575},15,14,Oak);
        for(int I=0;I<5;++I)
            Frame.Box({-379,Loft+Side*(5.+I*9.1),506},{7,8.6,85},Dye(0x634b36,G.FRandRange(.65,1.22)));
        for(double Z:{478.,532.}){
            Frame.Box({-384,Loft+Side*28, Z},{4,39,5},Iron);
            Frame.Egg({-386,Loft+Side*18,Z},V(1.5),Dye(0xab8951),7,4);
        }
    }
    Hew(Frame,G,{-380,Loft-87,554},{-380,Loft+87,554},18,11,Oak);
    Hew(Frame,G,{-379,Loft-92,457},{-379,Loft+92,457},21,13,Oak);
    Hew(Frame,G,{-381,Loft,554},{-381,Loft,642},12,12,Oak);
    for(int J=0;J<26;++J){
        V Ridge(-82,-3504.+J*40,644);
        Frame.Rod(Ridge,Ridge+V(0,42,0),16,14,Surface(Dye(J%4?0x8d4030:0x77392c),.6f),12);
    }
    // Stone cheeks and a soot-dark back, with the original collision footprint.
    FRandomStream Hearth(Map.Seed+797);
    const V Up(0,0,1), East(1,0,0), Out(0,1,0);
    const Color Charcoal=Surface(Dye(0x312723),.5f);
    const Color CastIron=Surface(Dye(0x292624),.84f);
    Solid({-12,-3392,306},{171,77,612},Charcoal);
    Rubble(Frame,Hearth,{-104,-3354,195},East,Up,Out,184,182,9);
    for(int Side:{-1,1}){
        double X=-6+Side*82.;
        Frame.Box({X,-3304,109},{41,91,158},Charcoal);
        Rubble(Frame,Hearth,{X-20,-3262,33},East,Up,Out,40,157,8);
        Rubble(Frame,Hearth,{X-19*Side,-3354,33},Out,Up,-East*double(Side),93,157,8);
        Rubble(Frame,Hearth,{X+19*Side,-3354,33},Out,Up,East*double(Side),93,157,8);
    }
    for(int J=0;J<11;++J)for(int I=0;I<6;++I){
        V P(-104+32.*I+(J%2?15:0),-3352,43.+14*J);
        double Smoke=1.-.61*Ease(58.,169.,P.Z)*(1.-Ease(9.,72.,FMath::Abs(P.X+6.)));
        Frame.Box(P,{30.8,9,13.1},Surface(Dye(0x44322d,Hearth.FRandRange(.62,1.2)*Smoke),.5f));
    }
    HearthArch(Frame);
    for(int S:{-1,1}){
        V Pin(-6.+82.*S,-3232,194);
        HearthCopper(Frame,Pin,S==1);
        Frame.Box(Pin-Out*9,{9,6,16},CastIron);
        for(double Z:{-5.,5.})
            Frame.Egg(Pin-Out*5.4+Up*Z,{1.25,.94,1.25},Surface(Dye(0xc39454),.84f),9,4);
    }
    Hew(Frame,Hearth,{-127,-3284,194},{104,-3284,194},86,18,Oak);
    Solid({-12,-3300,31},{215,140,20},Surface(Dye(0x70655a),.5f));
    for(int J=0;J<58;++J){
        V A(Hearth.FRandRange(-62,51),Hearth.FRandRange(-3321,-3245),42);
        Frame.Egg(A,{7,5,2.9},Surface(Dye(0x42352e,Hearth.FRandRange(.4,1.4)),.5f),7,4);
        Embers.Egg(A+V(0,0,2),{3,2,1.5},Dye(0xff490b,Hearth.FRandRange(.3,1.45)),6,4);
    }
    for(int J=0;J<6;++J){
        V A(-51.+J*17,-3326,49);
        Frame.Rod(A,A+V(J%2?12:-12,-3245-A.Y,3),7,6,Charcoal,9);
    }
    for(int K=0;K<45;++K){
        double X=Hearth.FRandRange(-47,39),Y=Hearth.FRandRange(-3313,-3260);
        double Height=Hearth.FRandRange(14,48),W=Hearth.FRandRange(3,9);
        double Lean=Hearth.FRandRange(-6,6);
        int First=Flame.Points.Num();
        for(int I=0;I<=6;++I){
            double T=I/6.;
            double Radius=W*FMath::Pow(1.-T,1.27);
            V P(X+T*Lean+W*.53*FMath::Sin(T*7.+K),Y,T*Height);
            Color C=FMath::Lerp(Dye(0xffc245,1.72),Dye(0xdb3706,.88),float(Ease(0,1,T)));
            for(int J=0;J<6;++J){
                double A=J*UE_PI/3.;
                Flame.Add(P+Radius*V(FMath::Cos(A),FMath::Sin(A),0),Up,C);
                if(I==0)continue;
                int L=First+(I-1)*6+J,R=First+(I-1)*6+(J+1)%6;
                Flame.Face(L,R,R+6); Flame.Face(L,R+6,L+6);
            }
        }
    }
    auto* Firelight=Flame.Mount(Root,Glow,Land,false);
    Firelight->SetRelativeLocation({0,0,50});
    Parts.Add(TEXT("Flame"),Firelight);

    // Revolve an open iron kettle around its local axis. The broth sits
    // below the rolled lip. The bail and hanging chain pass behind the soup.
    const V Pot(-6,-3272,0);
    constexpr double Profile[][2]={{0,91},{12,91},{19,94},{24,101},{25,109},{23,119},
        {21.5,124},{23,125},{23.3,126.7},{22,128},{20.6,127},{20,124},{21.3,117},{20,106},{0,106}};
    constexpr int Slices=42;
    auto Wall=[&](int I,int K){
        double A=I*2.*UE_PI/Slices;
        return Pot+V(FMath::Cos(A)*Profile[K][0],FMath::Sin(A)*Profile[K][0],Profile[K][1]);
    };
    // Heat blackens the belly unevenly. Wear exposes a narrow lighter
    // edge on the roll, falling away into the shadow inside the pot.
    auto KettleTint=[&](int I,int K){
        const double A=(I%Slices)*2.*UE_PI/Slices;
        const double Bloom=FMath::Sin(5*A+.09*Profile[K][1])+.45*FMath::Cos(11*A);
        const double Charring=1.-Ease(94.,117.,Profile[K][1]+4.*Bloom);
        constexpr double LipWear[]={.12,.46,.83,.26};
        const double Wear=K>=7&&K<=10?LipWear[K-7]:0.;
        const Color Base=FMath::Lerp(CastIron,Dye(0x82766a),float(Wear*(.79+.14*Bloom)));
        return Surface(Base*float((1.-.62*Charring)*(1.+.12*Bloom)),.84f);
    };
    for(int I=0;I<Slices;++I){
        for(int K=0;K+1<int(UE_ARRAY_COUNT(Profile));++K){
            Frame.Quad(Wall(I,K),Wall(I+1,K),Wall(I+1,K+1),Wall(I,K+1),KettleTint(I,K));
            Frame.Colors.Last(2)=KettleTint(I+1,K);
            Frame.Colors.Last(1)=KettleTint(I+1,K+1);
            Frame.Colors.Last()=KettleTint(I,K+1);
        }
    }
    for(int Side:{-1,1}){
        V Ear=Pot+V(24.*Side,0,117);
        Frame.Egg(Ear,{4,2.2,4.8},CastIron,12,7);
        Frame.Egg(Ear+Out*2.,V(1.5),Surface(Dye(0x99806d),.84f),9,5);
    }
    auto Bail=[&](int I){
        double A=I*UE_PI/26.;
        return Pot+V(26*FMath::Cos(A),-12*FMath::Sin(A),118+42*FMath::Sin(A));
    };
    for(int I=0;I<26;++I)Frame.Rod(Bail(I),Bail(I+1),1.05,1.05,CastIron,8);
    for(int J=0;J<5;++J){
        auto Link=[&](int I){
            double A=I*UE_PI/6.;
            return Pot+V(0,-12,162+J*5.5+4*FMath::Sin(A))+(J%2?East:Out)*2.3*FMath::Cos(A);
        };
        for(int I=0;I<12;++I)Frame.Rod(Link(I),Link(I+1),.81,.81,CastIron,6);
    }
    Frame.Rod(Pot+Up*114,Pot+Up*120,20.3,20.6,Surface(Dye(0x985525),.8f),Slices);
    for(int I=0;I<45;++I){
        double A=I*2.4,R=2.66*FMath::Sqrt(double(I));
        V P=Pot+V(R*FMath::Cos(A),R*FMath::Sin(A),120.1);
        Frame.Egg(P,{1.9,.73,.35},Surface(Dye(I%3?0xe5b464:0x663915),.8f),8,4,FRotator(0,I*113,0));
    }
    auto Light=[&](V P,float Range,Color C,float Power){
        auto* L=NewObject<UPointLightComponent>(Root);L->SetupAttachment(Land);
        L->SetRelativeLocation(P);L->SetAttenuationRadius(Range);
        L->SetCastShadows(false);L->SetLightColor(C);L->SetIntensity(Power);L->RegisterComponent();return L;
    };
    Fire=Light({-6,-3220,89},402,Dye(0xff913e),3800);
    // Warm bounce under the lintel catches the lip of the kettle and tools.
    Light({-18,-3204,166},158,Dye(0xffce95),365);
    Light({-120,-2793,209},437,Dye(0xffe5c9),2360);
    Light({-415,-2984,203},202,Dye(0xffc168),620);
    // Woven runner.
    for(int J=0;J<50;++J)
    {
        uint32 Shades[]={0x7d3533,0x324d58,0xa95140,0xcb8656,0x8f5641,0x415761};
        Frame.Box({-371.+J*6,-2988,22.7},{6.1,136,1},Dye(J%9==0?0xe9c590:Shades[(J/3)%6]));
    }
    // Pantry, jars, the boy's height marks and a loft railing.
    Light({112,-3006,157},119,Dye(0xffe4c2),153);
    PantryLinen(Cloth);
    FRandomStream Pantry(1365);
    const uint32 Glazes[]={0x47706c,0xa15b39,0xd09747,0x923933,0x6a7852,0x42576a};
    Solid({221,-2984,136},{63,172,228},Oak);
    for(int J=0;J<4;++J)
    {
        EasedBoard(Frame,{177,-2984,67.+J*44},Out*86,East*21,5,Wood());
        for(int I=-2;I<3;++I){
            V P(174+Pantry.FRandRange(-3,3),-2984+I*30,69.5+J*44);
            if(J==2&&I>0){
                for(int K=0;K<3;++K){
                    V Fold=P+V(.4*K,-4,3+K*6);
                    Frame.Box(Fold,{27,29,5.9},Surface(K==1?Blue:Linen,.8f));
                    Frame.Rod(Fold+V(-13,-14.5,0),Fold+V(-13,14.5,0),3,3,Surface(K==1?Blue:Linen,.8f));
                }
                continue;
            }
            double H=Pantry.FRandRange(16,29),R=Pantry.FRandRange(8,12);
            Color Glaze=Surface(Dye(Glazes[Pantry.RandRange(0,5)]),.8f);
            // Draw the same random values so the other pots stay as they were.
            if(J==1&&FMath::Abs(I)<=1)continue;
            const double Shape[]={.7,.86,.96,1.,1.,.92,.62,.62,.74};
            for(int K=0;K<8;++K)
                Frame.Rod(P+Up*(H*K/8),P+Up*(H*(K+1)/8),R*Shape[K],R*Shape[K+1],
                          K==4&&I%2?Surface(Linen,.8f):Glaze,18);
            P+=Up*H;
            if((I+J)%3){
                Frame.Rod(P-Up*4,P+Up*1,R*.98,R*.7,Surface(Linen,.8f),14);
                Frame.Rod(P-Up*2,P-Up*1,R*.89,R*.88,Surface(Dye(0x805029),.8f),14);
            }else{
                Frame.Egg(P,{R*.76,R*.76,2},Glaze);
                Frame.Egg(P+Up*2.6,{2.5,2.5,2.2},Glaze);
            }
        }
    }
    // Front edges worn pale by years of jars sliding over the lip.
    for(int J=0;J<4;++J){
        V Lip(156,-2984,67.+J*44);
        EasedBoard(Frame,Lip-Up*.9,Out*86,East*1.34,1.77,Dye(0xa37247));
        for(double S:{-1.,1.}){
            V Peg=Lip+Out*(S*78.);
            Frame.Rod(Peg-East*1.46,Peg-East*1.75,1.03,.87,Iron,8);
        }
    }
    Frame.Box({163,-3070,148},{18,19,252},Wood());
    for(int I=0;I<13;++I)Frame.Box({153,-3070,134.+I*5.4},{2,8.+(I%3)*3,1.2},Iron);
    Frame.Box({166,-2984,288},{195,865,18},Wood());
    for(int I=0;I<14;++I)Frame.Box({74,-3392.+I*60,331},{6,7,78},Oak);
    Frame.Box({74,-2984,366},{9,865,11},Wood());
    // Pantry crockery shelf and hanging herbs.
    Solid({-211,-2575,63},{192,61,90},Wood());
    Frame.Box({-211,-2574,Map.ShelfZ-4},{182,64,8},Oak);
    for(int S:{-1,1})Frame.Box({-211.+S*76,-2564,173},{8,8,113},Oak);
    Frame.Box({-211,-2574,229},{182,54,8},Wood());
    for(int J=0;J<5;++J){
        V P(-275+J*32,-2590,226);
        Frame.Rod(P,P-V(0,0,35),2,8,Dye(J%2?0x69763b:0x536033));
    }
    // Table and chairs. Leave the aisle to the north seat open.
    const V Top(-60,-2750,Map.TableZ);
    Map.Block(XY(Top),176,104);
    const uint32 Boards[]={0x815235,0x8e6240,0x795134,0x855a3a,0x765134};
    for(int I=0;I<5;++I){
        V P=Top+V(0,20.8*(I-2),0);
        EasedBoard(Frame,P-Up*2.8,East*88,Out*10.32,5.6,Dye(Boards[I]));
        for(int S:{-1,1}){
            V Peg=P+East*(S*73.);
            Frame.Rod(Peg-Up*.5,Peg+Up*.04,.94,.89,Oak,9);
        }
    }
    for(int S:{-1,1}){
        Frame.Box(Top+V(73.*S,0,-10),{6,85,10},Oak);
        Frame.Box(Top+V(0,41.*S,-10),{147,6,10},Oak);
        for(int T:{-1,1}){
            V Foot=Top+V(S*73.,T*41.,-81);
            Frame.Box(Foot+Up*36,{9,9,72},Wood());
            for(double H:{6.,60.})Frame.Rod(Foot+Up*H,Foot+Up*(H+3),6.9,6.5,Oak,8);
        }
    }
    TableLinen(Cloth,Top);
    Light({-62,-2724,133},184,Dye(0xffc47a),575);
    PlaceSetting(Frame,V(Map.Places[0],Map.TableZ),1.);
    PlaceSetting(Frame,V(Map.Places[1],Map.TableZ),-1.);
    // Folded linen under the heel saved for Cade.
    const V Napkin(Map.Places[0]+Point(2,24),Map.TableZ);
    Cloth.Box(Napkin+Up*.53,{18,14,1.06},Dye(0xdbc499));
    Cloth.Rod(Napkin-East*9+Out*7+Up*.53,Napkin+East*9+Out*7+Up*.53,.54,.54,Linen);
    for(double Y:{-5.96,-4.91,5.29})
        Cloth.Box(Napkin+Out*Y+Up*1.065,{18,.51,.04},Blue);
    auto Seat=[&](Point P,double Yaw){
        auto Local=[&](double X,double Y,double Z){return V(P,22)+FRotator(0,Yaw,0).RotateVector(V(X,Y,Z));};
        Frame.Box(Local(0,0,44),{48,53,7},Wood(),FRotator(0,Yaw,0));
        for(int S:{-1,1})for(int T:{-1,1})
            Frame.Rod(Local(S*20,T*21,0),Local(S*19,T*19,45),2.4,3,Wood());
        for(int S=-2;S<=2;++S)Frame.Rod(Local(-20,11*S,44),Local(-26,11*S,96),2,2.3,Wood());
        Frame.Rod(Local(-26,-25,95),Local(-26,25,95),4,4,Wood());
        for(int S:{-1,1}){
            Frame.Egg(Local(-26,23.*S,95),{4.42,4.42,4.42},Dye(0x986340),12,7);
            Frame.Rod(Local(-26,18.*S,95),Local(-26,19.6*S,95),4.18,4.25,Oak,12);
            Frame.Rod(Local(-19,20.*S,18),Local(19,20.*S,18),1.67,1.67,Oak,9);
        }
        Map.Block(P,45,49);
    };
    Seat(Map.Mending,72);Seat(Map.Chair,180);Seat(Map.HisChair(),0);
    for(int I=0;I<4;++I)Frame.Egg({-209.+I*9,-3199,36},V(13),I%2?Blue:Dye(0x8b3738));
    // A willow basket by the chair. Loose yarn lies above the woven rim.
    V Basket(-198,-3195,24);
    Frame.Rod(Basket,Basket+V(0,0,15),23,29,Dye(0x94613a),22);
    for(int J=0;J<5;++J)
        Frame.Rod(Basket+V(0,0,J*3.6),Basket+V(0,0,J*3.6+1.4),24+J*1.52,25+J*1.52,Dye(0xd29b58),24);
    for(int J=0;J<20;++J){
        V A=FRotator(0,J*18,0).Vector();
        Frame.Rod(Basket+A*23,Basket+A*30+V(0,0,16),1.3,1,Wood());
    }
    // Candles lean slightly from the heat. Light the wall behind the pot.
    for(double X:{-98., -84.,64.}){
        V B(X,-3284,202);
        double H=G.FRandRange(11,26);
        const Color Wax=Surface(Dye(0xf3d08e),.8f);
        Frame.Rod(B,B+V(0,0,3),7,6,Iron,12);
        Frame.Rod(B+Up*3,B+Up*H,4,3.6,Wax,14);
        Frame.Egg(B+Up*3,{5.3,5.45,.82},Wax,14,5);
        Frame.Rod(B+Up*H,B+Up*(H+2),.28,.19,CastIron,5);
        // Old wax has set in uneven trails down the side facing the room.
        for(int I=0;I<5;++I){
            V Side=FRotator(0,25.+I*33.+X*.11,0).Vector();
            double Length=(H-4)*(.37+.24*FMath::Cos(I*2.+X));
            V Start=B+Up*H+Side*3.52;
            V Bead=Start-Up*Length+Side*.32;
            Frame.Rod(Start,Bead,.78,.6,Wax,7);
            Frame.Egg(Bead,{.77,.77,1.06},Wax,7,4);
        }
        Embers.Egg(B+V(0,0,H+3.5),{1.4,1.4,4},Dye(0xffda84),6,5);
    }
    Light({-83,-3262,231},212,Dye(0xffaa55),534);
    // A tiny brass bee set into the worn face of the drying rail.
    EasedBoard(Frame,{238,-3196,244},Out*115.5,Up*6.5,32,Oak);
    V Bee=LavenderHook+Up*3.4;
    for(int S:{-1,1})
        Frame.Egg(Bee+Out*(S*2.)+Up,{.36,2.45,1.1},Surface(Linen,.8f),10,5,FRotator(0,0,-S*29));
    Frame.Egg(Bee,{.6,1.35,2.5},Surface(Dye(0xcf9242),.84f));
    for(double H:{-1.1,.27,2.})Frame.Egg(Bee+Up*H,{.65,1.38,H>1?.96:.34},CastIron);
    Clay Center;
    for(int J=0;J<5;++J){
        V Hook=LavenderHook+Out*((J-2)*37.);
        Frame.Rod(Hook+East*1,Hook-East*2,.92,1.14,CastIron);
        DryLavender(J==2?Center:Cloth,J==2?V::ZeroVector:Hook,G,J);
    }
    Center.Finish(.2f);
    auto* Hanging=Center.Mount(Root,Handwork,Land,true,true);
    Hanging->SetRelativeLocation(LavenderHook);
    Parts.Add(SprigName,Hanging);
    for(FName Name:PetalNames){
        Clay Petal;
        Petal.Egg({0,0,0},{1.35,.84,.29},Dye(0xc09adb),7,4);
        Petal.Finish(.2f);
        auto* Loose=Petal.Mount(Root,Handwork,Land,false,true);
        Loose->SetVisibility(false);
        Parts.Add(Name,Loose);
    }
    // The mixed bundles over the window stay still.
    auto Bundle=[&](V P,int I){
        Frame.Rod(P,P-V(0,0,10),.8,.8,Oak);
        for(int J=0;J<17;++J){
            V Tip=P+V(G.FRandRange(-10,10),G.FRandRange(-10,10),G.FRandRange(-51,-24));
            Frame.Rod(P-V(0,0,9),Tip,.6,.2,Dye(0x737434),5);
            Frame.Egg(Tip,{2.5,2.4,7},Dye(I%2?0x82699a:0x6d813b,G.FRandRange(.75,1.32)),6,4,FRotator(0,J*19,G.FRandRange(-25,25)));
        }
        Frame.Rod(P-V(0,0,13),P-V(0,0,9),3,3,Linen);
    };
    for(int J=0;J<4;++J)Bundle({-275.+J*38,-3376,250},J+1);
    // Glazed jug of field flowers and a few fallen petals on the mantel.
    auto Jug=[&](V P,Color Glaze){
        Frame.Egg(P+V(0,0,12),{10,10,14},Glaze,12,8);
        Frame.Rod(P+V(0,0,17),P+V(0,0,29),7,5,Glaze,12);
        Frame.Rod(P+V(0,0,27),P+V(0,0,30),6,7,Linen,12);
        for(int J=0;J<13;++J){
            auto Bud=P+V(G.FRandRange(-19,19),G.FRandRange(-16,16),G.FRandRange(42,66));
            Frame.Rod(P+V(0,0,25),Bud,.65,.4,Dye(0x51622b),4);
            for(int K=0;K<5;++K)Frame.Egg(Bud+FRotator(0,K*72,0).Vector()*2.5,V(2.1),J%3?Linen:Dye(0xc46038),6,4);
            Frame.Egg(Bud+V(0,0,1.6),V(2.1),Dye(0xe5a432),6,4);
        }
    };
    Jug({84,-3286,202},Blue);
    Jug({-151,-3393,127},Dye(0x8f442e));
    // A narrow double border and small lozenges in the woven runner.
    for(int Side:{-1,1}){
        for(double Y:{55.,64.})Frame.Box({-224,-2988+Side*Y,23.3},{300,3,.25},Dye(0xe2b779));
        for(int I=0;I<13;++I)Frame.Box({-362.+I*23,-2988.+Side*44,23.32},{7,7,.28},Linen,FRotator(0,45,0));
    }
    Frame.Mount(Root,Grain,Land);
    Cloth.Finish(.2f);
    Cloth.Mount(Root,Handwork,Land,true,true);
    Embers.Mount(Root,Glow,Land,false);
}
