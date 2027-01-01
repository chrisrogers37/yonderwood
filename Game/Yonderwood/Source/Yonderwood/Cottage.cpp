#include "LoftWindow.h"
#include "Evening.h"
#include "Woodwork.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace Farm
{
    // Shared with the drying shelves in HerbWorkshop.cpp.
    void StoredHerbs(Clay& M,V Hook,V Front,int Bundle,double Scale);
    void FoldedLinen(Clay& M,V Bottom,Color Linen,Color Stripe);
}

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
        Frame.Box({-430,-2984+S*79.0,152},{36,15,270},Oak);
        Frame.Box({-429,-2984+S*259.0,297},{42,378,18},Wood());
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

        V Across=Side?V(1,0,0):V(0,1,0);
        V Inward=Side?V(0,Mid.Y<-2984?1:-1,0):V(Mid.X<0?1:-1,0,0);
        V Rod=Mid+Inward*22+V(0,0,254);
        Frame.Rod(Rod-Across*120,Rod+Across*120,2.5,2.5,Wood(),12);
        for(int S:{-1,1}){
            Frame.Egg(Rod+Across*S*120,{4.4,4.4,4.4},Oak);
            Frame.Box(Rod+Across*S*108-Inward*5,{11,11,11},Oak);
            WindowLinen(Cloth,Rod,(Side&&Mid.Y>-2984?.68:1.)*Across*S,Inward);
        }
    };
    for(double Y:{-3243.,-2725.})Window({-430,Y,0},false);
    Solid({267,-3248,183},{27,352,392},Pale);
    Solid({267,-2925,183},{27,301,392},Pale);
    Solid({267,-2565,183},{27,69,392},Pale);
    // Rear kitchen doorway with a propped-open oak leaf and timber transom.
    Frame.Box({267,-2683,315},{27,185,120},Pale);
    for(double Jamb:{-2767.,-2600.})Solid({267,Jamb,138},{35,16,242},Oak);
    Frame.Box({267,-2683,254},{37,182,19},Oak);
    for(int Pane=-2;Pane<=2;++Pane)Frame.Box({267,-2683+Pane*31.,233},{14,4,26},Oak);
    Frame.Box({267,-2683,220},{23,174,8},Oak);
    // The rear leaf rests open along the patio side, clear of the passage.
    // Keep its own joinery independent of the existing room random stream.
    FRandomStream RearDoor(Map.Seed+4421);
    const V RearHinge(280,-2758,22);
    for(int J=0;J<8;++J){
        const double X=9.25+18.5*J;
        Frame.Box(RearHinge+V(X,0,96),{18.25,7,192},Dye(0x765236,RearDoor.FRandRange(.83,1.14)));
    }
    for(double H:{22.,163.}){
        Hew(Frame,RearDoor,RearHinge+V(5,5,H),RearHinge+V(143,5,H),12,6,Oak);
        Frame.Box(RearHinge+V(12,-4,H),{24,3,8},Iron);
        Frame.Egg(RearHinge+V(14,-6,H),V(2),Iron,8,4);
    }
    Frame.Rod(RearHinge+V(6,5,26),RearHinge+V(141,5,159),5,5,Oak,6);
    Frame.Rod(RearHinge+V(132,-5,94),RearHinge+V(132,-5,105),2.8,2.8,Iron,9);
    Map.Block(XY(RearHinge+V(74,0,0)),148,9);
    for(double Y:{-3424.,-2544.})
    {
        Solid({-345,Y,180},{170,27,392},Pale);
        if(Y < -3000){
            // Keep the hearth and its chimney. Door opens to its right.
            Solid({14,Y,180},{193,27,392},Pale);
            Solid({252,Y,180},{30,27,392},Pale);
            Frame.Box({174,Y,306},{132,28,149},Pale);
            for(double DX:{110.,238.})Frame.Box({DX,Y,132},{12,40,220},Oak);
            Frame.Box({174,Y,235},{150,41,17},Oak);
        }else Solid({93,Y,180},{351,27,392},Pale);
        Window({-171,Y,0},true);
        Map.Block({-171,Y},182,25);
        if(Y<-3000)Frame.Tri({-430,Y,368},{267,Y,368},{-82,Y,624},Pale);
        else{
            Frame.Quad({-430,Y,368},{-132,Y,368},{-132,Y,536},{-202,Y,536},Pale);
            Frame.Quad({-32,Y,368},{267,Y,368},{38,Y,536},{-32,Y,536},Pale);
            Frame.Box({-82,Y,402},{102,9,68},Pale);
            Frame.Tri({-202,Y,536},{38,Y,536},{-82,Y,624},Pale);
            for(double H:{435.,535.})Frame.Box({-82,Y,H},{119,32,10},Oak);
            Frame.Rod({-150,Y-21,547},{-14,Y-21,547},2,2,Oak);
            for(int S:{-1,1}){
                Frame.Box({-82.+50*S,Y,485},{8,24,96},Oak);

            }
            auto* Drapes=LoftWindow::LinenPanels(0,1).Mount(Root,Grain,Land);
            Drapes->SetRelativeLocation({-82,Y-21,547});
            Drapes->SetRelativeRotation(FRotator(0,180,0));
            Parts.Add(TEXT("LoftLinen"),Drapes);
        }
        for(int I=0;I<6;++I)if(Y>-3000||I!=4)Frame.Box({-421.+I*136,Y,184},{19,48,387},Wood());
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
        // Stop the little dormer roof at the junction with the main roof.
        // Its original inner courses extended under the loft's roof lining.
        Tiling(Frame,G,{-394,Loft+Side*6,652},{1,0,0},{0,Side*16,-16},8,7,22.);
        // Retain the random draws for discarded courses to preserve the room tint sequence.
        for(int Tile=0;Tile<35;++Tile){(void)G.FRandRange(-1.2,1.3);(void)G.FRandRange(.56,.67);(void)G.RandRange(0,6);(void)G.FRandRange(.74,1.24);}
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
    // The hearth's stone flue continues through the south gable loft and
    // stands above the roof. The usable loft window is on the opposite gable.
    Solid({-12,-3392,188},{171,77,376},Charcoal);
    FRandomStream Flue(Map.Seed+1977);
    for(int Course=0;Course<4;++Course){
        const double Width=171.-Course*24.;
        Frame.Box({-12,-3392,382.+Course*12.},{Width,77,12.2},
                  Surface(Dye(Course%2?0x615046:0x746150),.5f));
    }
    Frame.Box({-12,-3392,554},{96,77,255},Charcoal);
    Rubble(Frame,Flue,{-60,-3353,425},East,Up,Out,96,250,14);
    Rubble(Frame,Flue,{36,-3431,425},-East,Up,-Out,96,250,14);
    Rubble(Frame,Flue,{-61,-3430,425},Out,Up,-East,76,250,14);
    Rubble(Frame,Flue,{37,-3354,425},-Out,Up,East,76,250,14);
    Frame.Box({-12,-3392,686},{116,96,12},Surface(Dye(0x857666),.5f));
    const Color FlueRim=Surface(Dye(0x62574e),.5f);
    for(double S:{-1.,1.}){
        Frame.Box({-12,-3392+39*S,705},{116,18,26},FlueRim);
        Frame.Box({-12+49*S,-3392,705},{18,62,26},FlueRim);
    }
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
                    V Fold=P+V(.4*K-2.1,-4.+.5*K,5.94*K);
                    FoldedLinen(Cloth,Fold,K==1?Blue:Linen,K==1?Linen:Blue);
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
    // No freestanding barricade above the pantry. Keep the support below the
    // floor and spend the old rail's tint draw so later objects stay stable.
    (void)Wood();
    // Pantry crockery shelf and hanging herbs.
    Solid({-211,-2575,63},{192,61,90},Wood());
    Frame.Box({-211,-2574,Map.ShelfZ-4},{182,64,8},Oak);
    for(int S:{-1,1})Frame.Box({-211.+S*76,-2564,173},{8,8,113},Oak);
    Frame.Box({-211,-2574,229},{182,54,8},Wood());
    for(int J=0;J<5;++J){
        V P(-275+J*32,-2590,226);
        Frame.Rod(P+Up,P-Up*2,.68,.93,CastIron,6);
        // Match the old 37 cm of clearance for lifting a blue bowl.
        StoredHerbs(Cloth,P-Up,-Out,J+9,.63);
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
    // The second drying rail rests on two brackets off the curtain pole.
    Frame.Rod({-285,-3376,250},{-151,-3376,250},1.7,1.9,Oak,9);
    for(double X:{-281.,-155.})
        Frame.Rod({X,-3402,254},{X,-3376,250},1.2,1.2,CastIron,7);
    for(int J=0;J<4;++J)StoredHerbs(Cloth,{-275.+J*38,-3376,250},Out,J+4,1.);
    // Preserve the former five draws per stalk for the flowers and mantel.
    for(int I=0;I<4*17*5;++I)G.FRand();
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
    // Domestic joinery uses an independent stream so the original room stays stable.
    FRandomStream HouseRand(Map.Seed+9053);
    const Color Cedar=Dye(0x845739), Sage=Dye(0x576c51), Rose=Dye(0x994e41);
    auto BoardHue=[&](){return Dye(0x825536,HouseRand.FRandRange(.78,1.17));};
    auto Plank=[&](V P,V Size){Frame.Box(P,Size,BoardHue());};
    auto ChestAt=[&](V P){
        for(int J=0;J<4;++J)Plank(P+Up*(6.+11*J),{91,47,10.8});
        Frame.Box(P+Up*46,{95,51,6},Cedar);
        for(double X:{-33.,33.}){
            Frame.Box(P+V(X,0,49),{6,50,2},Iron);
            for(double Y:{-1.,1.})Frame.Box(P+V(X,24*Y,24),{6,2,45},Iron);
        }
        Frame.Box(P+V(0,25,37),{11,3,14},Iron);
        Frame.Egg(P+V(0,28,37),V(3),Dye(0xc39850));
    };
    auto QuiltBed=[&](V P,Color Quilt,int Tiles=6){
        const double Half=Tiles*9.;
        for(double S:{-1.,1.})for(double J:{-1.,1.})
            Frame.Box(P+V((Half-3)*S,94*J,31),{9,9,62},Oak);
        Plank(P+Up*32,{2*Half+2,197,16});
        Frame.Box(P+Up*46,{2*Half-3,195,16},Linen);
        if(Tiles==8){for(double S:{-1.,1.})Frame.Egg(P+V(34*S,-69,57),{32,24,10},Linen,18,9);}
        else Frame.Egg(P+V(0,-69,57),{43,24,10},Linen,18,9);
        for(int I=0;I<Tiles;++I)for(int J=0;J<8;++J){
            Color Patch=(I+J)%2?Quilt:Dye((I+J)%4?0xcda775:0xaeb697);
            Frame.Box(P+V(9-Half+18.*I,-35+17.*J,56),{18,17,5},Patch);
            if(I==0||I==Tiles-1)Frame.Box(P+V(I?Half:-Half,-35+17.*J,44),{3,17,25},Patch);
        }
        for(int J=0;J<4;++J)Plank(P+V(0,-98,47+J*13.),{2*Half+1,6,12.8});
    };
    auto LinenBasket=[&](V P,double Scale){
        for(int J=0;J<7;++J)Frame.Rod(P+Up*(3*J*Scale),P+Up*((3*J+3)*Scale),
            (17+J*.75)*Scale,(17.75+J*.75)*Scale,Dye(J%2?0x976139:0xc69254),22);
        for(int J=0;J<18;++J){
            V Rad=FRotator(0,J*20.,0).Vector();
            Frame.Rod(P+Rad*17*Scale,P+(Rad*23+Up*22)*Scale,Scale,Scale,Cedar,5);
        }
        for(int J=-1;J<=1;++J)Frame.Egg(P+V(J*10.,0,22)*Scale,V(8,14,5)*Scale,J?Linen:Sage);
    };
    // Etta's room, one step through the open oak doorway beside the hearth.
    // Keep the removable floorboard separate from the static floor.
    for(int I=0;I<18;++I){
        double PX=-91+20.4*I;
        if(I!=10){Plank({PX,-3657,13},{20.3,466,18});continue;}
        Plank({PX,-3797,13},{20.3,186,18});
        Plank({PX,-3517,13},{20.3,186,18});
        Clay LooseBoard;
        LooseBoard.Joinery=true;
        LooseBoard.Box({0,0,0},{19.9,93,18},BoardHue());
        auto* Cover=LooseBoard.Mount(Root,Grain,Land);
        Cover->SetRelativeLocation({PX,-3657,13});
        Parts.Add(TEXT("BedroomFloorboard"),Cover);
        Frame.Box({PX,-3657,-2},{21,94,2},Oak);
        for(double DY:{-3685.,-3658.}){
            Frame.Box({PX,DY,1},{15,22,3},Linen);
            for(double H:{-.6,2.6})Frame.Box({PX,DY,H},{16,23,.6},DY<-3670?Sage:Oak);
            Frame.Box({PX-7.6,DY,1},{1,23,4},Cedar);
        }
        Frame.Rod({PX,-3632,0},{PX,-3632,2},6,6,Dye(0xb39255),16);
        Frame.Egg({PX,-3632,2},{3,4,1},Sage);
        Frame.Egg({PX,-3620,1},{4,5,2},Iron);
    }
    Solid({-100,-3657,140},{18,466,326},Pale);
    Solid({267,-3657,140},{18,466,326},Pale);
    for(double DX:{-49.,216.})Solid({DX,-3890,140},{112,18,326},Pale);
    Frame.Box({83,-3890,52},{158,18,119},Pale);
    Frame.Box({83,-3890,258},{158,18,90},Pale);
    Map.Block({83,-3890},158,20);
    for(int J=-2;J<=2;++J)Frame.Box({83+J*36.,-3890,160},{5,24,109},Oak);
    Plank({83,-3890,111},{163,36,9});
    for(double DX:{-99.,267.})for(double DY:{-3890.,-3445.})Frame.Box({DX,DY,140},{20,24,324},Oak);
    Frame.Box({83,-3655,281},{375,466,19},Oak);
    for(int J=0;J<6;++J)Frame.Box({83,-3892+J*86.,263},{372,13,16},Cedar);
    Tiling(Frame,HouseRand,{-123,-3430,351},East,{0,-22,-3},21,23,20);
    for(int J=0;J<23;++J)Plank({83,-3430.-22*J,344.-3*J},{402,23,11});
    // Door leaf resting against the return wall.
    for(int J=0;J<7;++J)Plank({242,-3450-J*15.,124},{7,14.9,202});
    for(double H:{59.,183.})Frame.Box({237,-3495,H},{5,98,9},Iron);
    Frame.Egg({231,-3533,121},V(5),Dye(0xb99043));
    QuiltBed({-12,-3660,22},Rose,8);
    Map.Block({-12,-3660},148,202);
    // Low drawer chests with a pair of shelves above each.
    auto Dresser=[&](V Origin,double Yaw){
        auto At=[&](double X,double Y,double Z){return Origin+FRotator(0,Yaw,0).RotateVector({X,Y,Z});};
        auto Board=[&](V P,V Dim,Color Tint){Frame.Box(P,Dim,Tint,FRotator(0,Yaw,0));};
        Board(At(0,0,41),{102,44,80},Oak);
        Board(At(0,0,83),{108,50,5},Cedar);
        for(int J=0;J<3;++J){
            Board(At(0,22,17+25*J),{95,5,22},Cedar);
            for(double S:{-26.,26.})Frame.Egg(At(S,27,17+25*J),V(3),Iron);
        }
        for(double S:{-50.,50.})Board(At(S,-9,116),{4,24,64},Oak);
        for(double H:{87.,117.,147.})Board(At(0,-9,H),{104,24,4},Cedar);
        for(int J=0;J<2;++J)for(int K=0;K<9-J*3;++K){
            double H=17+(K*7+J)%9;
            double X=-43+K*8.;
            Board(At(X,-8,89+J*30+H*.5),{7.6,18,H},K%3==0?Rose:K%3==1?Sage:Oak);
            for(double Band:{4.,H-4})Board(At(X,1,89+J*30+Band),{7,.7,1},Dye(0xb49660));
        }
    };
    Dresser({-17,-3466,22},180);
    Map.Block({-17,-3466},108,51);
    Dresser({76,-3040,344},90);
    // Keep the wardrobe approach open. Preserve the random draws used by
    // later bedroom furnishings even though the obstructing chest is gone.
    for(int J=0;J<4;++J)(void)BoardHue();
    // An open keepsake box tucked beside the herbals.
    Frame.Box({-50,-3458,142},{30,18,2},Oak);
    for(double S:{-1.,1.}){
        Frame.Box({-50+14*S,-3458,146},{2,18,8},Cedar);
        Frame.Box({-50,-3458+8*S,146},{30,2,8},Cedar);
    }
    Frame.Box({-50,-3449,157},{30,2,16},Oak);
    Frame.Egg({-57,-3458,151},{4,6,2},Linen);
    Frame.Egg({-53,-3458,151},{2,3,1.6},Linen);
    Frame.Box({-57,-3462,153},{7,1,1},Rose);
    Frame.Rod({-47,-3462,151},{-40,-3455,151},.7,.7,Iron);
    Frame.Egg({-40,-3455,151},{2,2,1},Iron);
    Frame.Box({-49,-3464,150},{3,12,1},Dye(0xd5b5a3),FRotator(0,30,0));

    // Oak wardrobe, paired doors with forged straps and brass pulls.
    Solid({220,-3817,118},{66,102,178},Oak);
    for(int J=0;J<6;++J)Plank({185,-3859.5+17.*J,116},{5,16.5,161});
    for(double H:{29.,203.})Frame.Box({218,-3817,H},{74,110,14},Cedar);
    for(double S:{-1.,1.}){
        for(double DY:{5.,46.})Frame.Box({181,-3817+DY*S,116},{4,8,160},Cedar);
        for(double H:{42.,117.,190.})Frame.Box({181,-3817+25*S,H},{4,48,10},Cedar);
        for(double H:{55.,177.}){
            Frame.Box({178,-3817+39*S,H},{3,25,4},Iron);
            Frame.Egg({176,-3817+29*S,H},V(2),Iron);
        }
        Frame.Box({178,-3817+9*S,111},{3,6,16},Iron);
        Frame.Egg({174,-3817+9*S,111},V(3.5),Dye(0xb99043));
    }
    // Dressing table, with a small polished metal looking glass.
    Map.Block({222,-3691},63,113);
    for(double DX:{198.,245.})for(double DY:{-3738.,-3644.})
        Frame.Box({DX,DY,61},{7,7,78},Oak);
    Frame.Box({222,-3691,91},{54,103,17},Oak);
    for(double DY:{-3716.,-3666.}){
        Plank({194,DY,91},{4,48,14});
        Frame.Egg({190,DY,91},V(2.8),Dye(0xb98a50));
    }
    for(int J=0;J<3;++J)Plank({200.+21*J,-3691,102},{20.9,113,6});
    Frame.Egg({249,-3691,145},{5,25,34},Oak,28,16);
    Frame.Egg({246,-3691,145},{4,22,31},Dye(0xb89b68),28,16);
    Frame.Egg({244,-3691,145},{3,20,29},Dye(0x98a39a),28,16);
    Frame.Box({248,-3691,113},{7,8,16},Oak);
    // Lavender in a clay pot and corked herbal oils.
    const V HerbPot(228,-3732,105);
    Frame.Rod(HerbPot,HerbPot+Up*16,8,10,Dye(0x97583e),14);
    Frame.Rod(HerbPot+Up*15,HerbPot+Up*18,11,11,Dye(0x794632),14);
    for(int J=0;J<13;++J){
        V Tip=HerbPot+V(12*FMath::Cos(J*2.4),13*FMath::Sin(J*2.4),33.+J%5*3);
        Frame.Rod(HerbPot+Up*16,Tip,.5,.25,Sage,5);
        Frame.Egg((HerbPot+Up*16+Tip)*.5,{1,2,6},Sage,7,4,FRotator(0,0,J%2?36:-36));
        for(int K=0;K<4;++K)Frame.Egg(Tip+Up*(K*1.6),{1.3,1.3,1.6},Dye(J%2?0x91759e:0x765888),6,4);
    }
    for(int J=0;J<3;++J){
        V Bottle(235.-J*12,-3650.-(J%2)*7,105);
        Color Glaze=Dye(J==0?0x52634a:J==1?0x8a5029:0xaba17b);
        double Neck=20.-J*3;
        Frame.Rod(Bottle,Bottle+Up*(Neck-6),5,5,Glaze,12);
        Frame.Rod(Bottle+Up*(Neck-6),Bottle+Up*(Neck-2),5,2,Glaze,12);
        Frame.Rod(Bottle+Up*(Neck-2),Bottle+Up*Neck,2.5,2.5,Glaze,12);
        Frame.Rod(Bottle+Up*Neck,Bottle+Up*(Neck+2),1.8,2,Dye(0xb18754));
    }
    const V Brush(202,-3704,107);
    Frame.Egg(Brush,{5,8,2},Cedar,16,8);
    Frame.Rod(Brush+V(0,5,0),Brush+V(0,21,0),1.6,2.1,Cedar);
    for(int J=-3;J<=3;++J)for(int K=-5;K<=5;++K)if(J*J*3+K*K<34){
        V Tuft=Brush+V(J*1.2,K*1.2,1);
        Frame.Rod(Tuft,Tuft+Up*3,.43,.55,Dye(0x493126),5);
    }
    Jug({49,-3882,116},Sage);
    LinenBasket({222,-3596,22},.94);
    // Fleece with an uneven edge, kept flat through the walking lane.
    Clay Sheepskin;
    FRandomStream WoolRand(201);
    for(int J=-10;J<=10;++J){
        double Span=32+7*FMath::Cos(J*.68)-.13*J*J;
        for(int K=-5;K<=5;++K){
            double DX=K*Span*.2+WoolRand.FRandRange(-2,2);
            Sheepskin.Egg({121+DX,-3670.+J*8+WoolRand.FRandRange(-3,3),23},
                {10,12,WoolRand.FRandRange(2.5,4.2)},Dye(0xe4d5b6,WoolRand.FRandRange(.84,1.06)),8,4);
        }
    }
    Parts.Add(TEXT("EttaSheepskin"),Sheepskin.Mount(Root,Grain,Land));
    // A framed, unsigned study of the valley in evening light.
    const V Scene(-88,-3660,166);
    Frame.Box(Scene,{4,103,70},Oak);
    Frame.Box(Scene+V(2,0,0),{1,94,61},Dye(0xe0b47c));
    Frame.Egg(Scene+V(2.7,22,11),{.4,8,8},Dye(0xffda8e),18,10);
    for(int J=0;J<94;++J){
        double U=J-46.5;
        for(int K=0;K<3;++K){
            double Ridge=32.-K*11+6*FMath::Sin(.084*U+K*3)+2*FMath::Cos(.25*U+K);
            Frame.Box(Scene+V(3.2+K*.35,U,-30+Ridge*.5),{.45,1.02,Ridge},
                Dye(K==0?0x797781:K==1?0x536258:0x73713c));
        }
    }
    for(double U:{-39.,-29.,-24.,34.,40.}){
        double H=25+9*FMath::Cos(U);
        Frame.Box(Scene+V(4.3,U,-25+H*.5),{.5,1.5,H},Oak);
        for(int K=0;K<10;++K)
            Frame.Box(Scene+V(4.6,U,-25+H-K*2),{.5,1.+K*1.2,2.2},Dye(0x303f34));
    }
    for(double S:{-1.,1.}){
        Frame.Box(Scene+V(4,49*S,0),{6,5,71},Cedar);
        Frame.Box(Scene+V(4,0,33*S),{6,96,5},Cedar);
    }
    Light({90,-3675,192},339,Dye(0xffdfad),2700);

    // Loft hatch above the ladder beside the crockery shelf.
    for(int J=0;J<43;++J){
        double DY=-3404+J*20.;
        bool Hatch=DY>-2700;
        Plank({Hatch?20.:-81.,DY,339},{Hatch?484.:686.,19.95,10});
    }
    for(double DX:{-388.,-322.})Frame.Rod({DX,-2630,22},{DX,-2573,368},4,4,Oak);
    // The ends remain thick at the mortises. Two worn handholds
    // have the same diameter as the grip around the pail handle.
    for(int J=0;J<12;++J){
        const V Centre(-355,-2627.+J*4.75,41.+J*28);
        constexpr double Offset[]={-33.,-27.,-24.,-12.,-9.,9.,12.,24.,27.,33.};
        constexpr double Radius[]={3.,3.,1.5,1.5,2.5,2.5,1.5,1.5,3.,3.};
        for(int I=1;I<10;++I)Frame.Rod(Centre+East*Offset[I-1],Centre+East*Offset[I],
            Radius[I-1],Radius[I],Radius[I]+Radius[I-1]<3.5?Dye(0xb07b46):Cedar);
    }
    Map.Block({-355,-2598},69,65);
    QuiltBed({-234,-3076,344},Blue);
    // Low fitted storage below the eaves explains the edge of the walkable
    // loft. Its face follows the existing movement boundary; no new fence.
    auto EaveChest=[&](double Y,double Length){
        Frame.Box({83,Y,367},{91,Length,46},Oak);
        Frame.Box({83,Y,393},{96,Length+3,6},Cedar);
        for(double End:{-1.,1.}){
            Frame.Box({83,Y+End*(Length*.5-5),371},{92,7,49},Cedar);
            Frame.Box({35,Y+End*(Length*.5-12),371},{3,11,23},Iron);
        }
        Frame.Box({33,Y,384},{4,11,12},Iron);
        Frame.Egg({30,Y,380},{2.4,3.5,3.5},Iron,9,5);
    };
    EaveChest(-3225,142);
    EaveChest(-3108,83);
    EaveChest(-2929,80);
    // A plain writing table: one closed journal, three books and a quill.
    for(double DX:{18.,66.})for(double DY:{-2886.,-2710.})Frame.Box({DX,DY,381},{7,7,74},Oak);
    Plank({42,-2798,420},{65,194,7});
    const V Journal(34,-2820,425);
    Frame.Box(Journal,{35,50,4},Dye(0xd8c39a),FRotator(0,-8,0));
    for(double H:{-2.5,2.5})Frame.Box(Journal+V(0,0,H),{37,52,1.8},Dye(0x684832),FRotator(0,-8,0));
    Frame.Box(Journal+V(-16,2,0),{4,48,6},Dye(0x503b2c),FRotator(0,-8,0));
    for(int J=0;J<3;++J){
        V Book(44+J*1.6,-2743+J*2.3,427.+6*J);
        const auto R=FRotator(0,J*6.-7,0);
        Frame.Box(Book,{32,37,4.2},Dye(0xd9c299),R);
        for(double S:{-1.,1.})Frame.Box(Book+Up*S*2.8,{33,38,1.5},J==1?Rose:Sage,R);
    }
    Frame.Rod({35,-2881,424},{35,-2881,435},5,5,Iron,12);
    const V QuillStart(35,-2881,432),QuillEnd(47,-2878,466);
    Frame.Rod(QuillStart,QuillEnd,.7,.35,Linen,9);
    for(int J=1;J<10;++J){
        double T=J/10.; V Mid=FMath::Lerp(QuillStart,QuillEnd,T);
        double W=5.*FMath::Sin(UE_PI*T);
        for(double S:{-1.,1.})Frame.Tri(Mid,Mid+V(0,S*W,3),Mid+V(1,0,5),Linen);
    }
    ChestAt({-232,-2866,344});
    // Soft, dark leather boots with shaped shafts, insteps, soles and cuffs.
    const Color Leather=Dye(0x4b3429),Sole=Dye(0x2e261f);
    for(double DY:{-2822.,-2798.}){
        V Foot(-224,DY,344);
        Frame.Egg(Foot+V(12,0,3),{22,10,3},Sole,18,9);
        Frame.Egg(Foot+V(9,0,10),{20,10,8},Leather,18,12);
        Frame.Egg(Foot+V(-3,0,14),{10,9,12},Leather,16,10);
        Frame.Rod(Foot+V(-5,0,10),Foot+V(-5,0,37),10,10,Leather,18);
        Frame.Rod(Foot+V(-5,0,35),Foot+V(-5,0,39),11,11,Dye(0x624634),18);
        Frame.Rod(Foot+V(-5,0,39),Foot+V(-5,0,39.5),8,8,Sole,18);
        for(int J=0;J<3;++J)Frame.Rod(Foot+V(4,-5,20+J*3),Foot+V(4,5,20+J*3),.85,.85,Cedar,7);
    }
    // Childhood practice sword: long tapered blade, short guard and pommel.
    const V SwordBase(-283,-2865,347),BladeTop(-279,-2865,435);
    const V BladeMid=FMath::Lerp(SwordBase,BladeTop,.77);
    Frame.Box(SwordBase+V(0,0,35),{7,3,61},Dye(0xb78c58),FRotator(3,0,0));
    Frame.Tri(BladeMid+V(-3.4,-1.5,0),BladeMid+V(3.4,-1.5,0),BladeTop+V(0,-1.5,0),Cedar);
    Frame.Tri(BladeTop+V(0,1.5,0),BladeMid+V(3.4,1.5,0),BladeMid+V(-3.4,1.5,0),Cedar);
    Frame.Box(SwordBase+V(0,0,10),{6,5,19},Oak);
    Frame.Box(SwordBase+V(0,0,21),{20,5,5},Oak);
    Frame.Egg(SwordBase+V(0,0,1),{5,4,4},Dye(0x7d5132),12,8);
    Frame.Box({-240,-3191,413},{55,5,137},Cedar);
    Frame.Box({-240,-3187,439},{36,2,32},Linen);
    Frame.Rod({-255,-3185,436},{-240,-3185,449},1,1,Rose);
    Frame.Rod({-240,-3185,449},{-225,-3185,436},1,1,Rose);
    Frame.Box({-240,-3185,430},{20,1,12},Sage);
    Frame.Box({-95,-2950,345},{106,516,1},Rose);
    for(double DX:{-138.,-52.})Frame.Box({DX,-2950,346},{3,512,1},Linen);
    Light({-98,-2990,501},432,Dye(0xffdb9d),3500);
    Light({-120,-2670,473},275,Dye(0xffc584),1600);
    // Narrow upright loom between the sewing kit and the front window.
    for(double DX:{-409.,-329.})Frame.Box({DX,-3382,106},{8,14,171},Cedar);
    for(double H:{48.,104.,181.})Frame.Rod({-414,-3379,H},{-324,-3379,H},5,5,Oak);
    for(int J=0;J<23;++J){
        double DX=-402+J*3.;
        Frame.Rod({DX,-3373,51},{DX,-3373,181},.46,.46,Linen,5);
    }
    for(int J=0;J<21;++J)Frame.Box({-369,-3371,53.+J*2.3},{64,2,2.5},J%8<2?Rose:J%8==4?Linen:Sage);
    Map.Block({-369,-3382},84,16);
    // A board at the hearth end of the pantry, clear of the cooking position.
    Solid({196,-3112,70},{96,47,95},Cedar);
    Plank({196,-3112,119},{99,51,6});
    Frame.Box({180,-3113,124},{54,33,4},Dye(0xb88951));
    for(int J=0;J<4;++J){
        V RootVeg(163.+J*11,-3113,129);
        Frame.Rod(RootVeg-Out*9,RootVeg+Out*7,.7,3.2,Dye(0xce7533),7);
        Frame.Rod(RootVeg+Out*7,RootVeg+Out*12+Up*5,1,.4,Sage);
    }
    LinenBasket({227,-3112,122},.68);
    LinenBasket({-271,-2571,110},.7);
    LinenBasket({-160,-2575,233},.78);
    for(int J=0;J<4;++J){
        V PotBase(-275+J*21.,-2573,233);
        Frame.Rod(PotBase,PotBase+Up*18,8,10,J%2?Sage:Rose,15);
        Frame.Rod(PotBase+Up*18,PotBase+Up*19,11,11,Linen,15);
        Frame.Rod(PotBase+Up*19,PotBase+Up*23,9,6,Cedar,15);
    }

    // Fieldstones laid into earth. Irregular cells share a bed, while the
    // walkable plane stays level so a chipped edge never catches a foot.
    FRandomStream Cobbles(Map.Seed+803);
    const V Hub(499,-2778,0);
    const uint32 StoneTones[]={0x716a5f,0x857660,0x938674,0x69665b,0x978669,0x7c786d,0x756354};
    auto Runout=[](double A){
        return 265.+7*FMath::Sin(5*A)+5*FMath::Cos(9*A)+3*FMath::Sin(17*A);
    };
    auto Rim=[&](double A,double Radius,double H){
        V P=Hub+V(Radius*FMath::Cos(A),Radius*FMath::Sin(A),H);
        P.X=FMath::Max(P.X,267.);
        return P;
    };
    for(int I=0;I<120;++I){
        double A=I*UE_PI/60.,B=(I+1)*UE_PI/60.;
        V P=Rim(A,Runout(A),6.8),Q=Rim(B,Runout(B),6.8);
        Color Dirt=Surface(Dye(0x574832),.56f);
        Frame.Tri(Hub+Up*6.8,P,Q,Dirt);
        Frame.Quad(Q,P,Rim(A,Runout(A)+19,-2),Rim(B,Runout(B)+19,-2),Dirt);
    }
    TArray<V> Sites;
    for(int I=0;I<1150;++I){
        V Site=Hub+V(Cobbles.FRandRange(-310,310),Cobbles.FRandRange(-310,310),0);
        if((Site-Hub).Size()>317)continue;
        double Gap=Cobbles.FRandRange(19,43);
        bool Free=true;
        for(V Other:Sites)if((Other-Site).SizeSquared()<Gap*Gap){Free=false;break;}
        if(Free)Sites.Add(Site);
    }
    for(V Site:Sites){
        V Offset=Site-Hub;
        double Range=Offset.Size();
        if(Site.X<267 || Range>Runout(FMath::Atan2(Offset.Y,Offset.X)))continue;
        TArray<V> Cell={Site+V(-55,-55,0),Site+V(55,-55,0),Site+V(55,55,0),Site+V(-55,55,0)};
        for(V Other:Sites){
            V Axis=Other-Site;
            if(Axis.SizeSquared()<1 || Axis.SizeSquared()>12544)continue;
            TArray<V> Cut;
            for(int J=0;J<Cell.Num();++J){
                V A=Cell[J],B=Cell[(J+1)%Cell.Num()];
                double DA=(A-(Site+Other)*.5)|Axis,DB=(B-(Site+Other)*.5)|Axis;
                if(DA<=0)Cut.Add(A);
                if((DA<0&&DB>0)||(DA>0&&DB<0))Cut.Add(FMath::Lerp(A,B,DA/(DA-DB)));
            }
            Cell=MoveTemp(Cut);
        }
        if(Cell.Num()<3)continue;
        const bool Worn=FMath::Abs(Site.Y+2690)<58;
        double H=Cobbles.FRandRange(9.5,12.3);
        Color Tint=Surface(Dye(StoneTones[Cobbles.RandRange(0,6)],Cobbles.FRandRange(.81,1.12)),.55f);
        TArray<V> Corners;
        for(int J=0;J<Cell.Num();++J){
            V A=Cell[J],B=Cell[(J+1)%Cell.Num()];
            for(double T:{.13,.85}){
                V Edge=FMath::Lerp(FMath::Lerp(A,B,T),Site,Cobbles.FRandRange(.044,.128));
                Edge.X=FMath::Max(267.,Edge.X);
                Edge.Z=Range>248?-3:5.8;
                Corners.Add(Edge);
            }
        }
        for(int J=0;J<Corners.Num();++J){
            V A=Corners[J],B=Corners[(J+1)%Corners.Num()];
            V L=FMath::Lerp(A,Site,.15),R=FMath::Lerp(B,Site,.15);
            L.Z=H-.7+.5*FMath::Sin(L.X*.16);
            R.Z=H-.7+.5*FMath::Sin(R.X*.16);
            Frame.Quad(A,B,R,L,Tint);
            Frame.Tri(L,R,Site+Up*H,Tint);
        }
        if(!Worn && Range>145 && Cobbles.FRand()<.36){
            V Moss=Corners[0];Moss.Z=8.1;
            Frame.Egg(Moss,{4.3,3.2,1.75},Dye(0x556032,Cobbles.FRandRange(.65,1.1)),7,4);
        }
    }
    // A broken edge of loose stones where the paving meets the meadow.
    for(int I=0;I<86;++I){
        double A=Cobbles.FRandRange(-2.23,2.23);
        V P=Rim(A,Runout(A)+Cobbles.FRandRange(12,37),1);
        if(P.Y>-2770 && P.Y< -2620)continue;
        Frame.Egg(P,{Cobbles.FRandRange(3,9),Cobbles.FRandRange(3,7),Cobbles.FRandRange(2,5)},
                  Surface(Dye(StoneTones[I%7]),.56f),7,4);
    }
    for(int I=0;I<3;++I){
        V BoxAt(380.+119*I,I==1?-2974.:-2918.,11);
        Frame.Box(BoxAt+Up*16,{103,110,32},Dye(0x463421));
        for(double S:{-1.,1.}){
            Plank(BoxAt+V(S*52,0,18),{5,115,36});
            Plank(BoxAt+V(0,S*56,18),{108,5,36});
        }
        Map.Block(XY(BoxAt),109,118);
        for(int J=0;J<36;++J){
            V Stem=BoxAt+V(HouseRand.FRandRange(-43,43),HouseRand.FRandRange(-46,46),31);
            V Tip=Stem+V(HouseRand.FRandRange(-10,10),HouseRand.FRandRange(-9,9),HouseRand.FRandRange(20,45));
            Frame.Rod(Stem,Tip,.66,.32,Sage,5);
            for(int K=1;K<6;++K){
                V Dir=FRotator(0,137.*K+J*64.,0).Vector();
                V Leaf=FMath::Lerp(Stem,Tip,.14*K);
                Frame.Egg(Leaf+Dir*3,{5,1.9,.75},Dye(I==0?0x638260:0x668047,HouseRand.FRandRange(.72,1.25)),6,4,Dir.Rotation());
            }
            if(I==1)Frame.Egg(Tip,{1.35,1.35,4.6},Dye(0x9169a2),6,5);
            if(I==2)Frame.Egg(Tip,{2.5,2.5,1.5},Linen,6,4);
        }
    }
    for(int I=-1;I<=1;++I)Frame.Box({499.+I*3,-2550.+I*13,52},{152.-I*4,12.5,8},Dye(0x644d38,1+I*.09),FRotator(0,I*.36,0));
    for(double X:{442.,556.})for(int I=-1;I<=1;++I)Frame.Egg({X,-2550.+I*13,56},{1.2,1.2,.46},Iron,6,3);
    for(double X:{442.,556.})Plank({X,-2550,30},{10,37,42});
    Map.Block({499,-2550},155,41);
    for(int I=0;I<11;++I){
        Point Stone(765.+I*14,-2730.-I*70);
        Frame.Box(Valley::At(Stone,-2),{58,58,10},Dye(0x847b67),FRotator(0,I%2?8:-7,0));
    }
    // Screened privy beyond the garden. Closed door, latch and louvred vent.
    V Hut=Valley::At({915,-3590});
    Map.Block(XY(Hut),167,162);
    for(double S:{-1.,1.}){
        for(int I=0;I<10;++I){
            Plank(Hut+V(S*81,-72+16.*I,105),{7,16,248.-I*3});
            Plank(Hut+V(-72+16.*I,S*78,105),{16,7,222});
        }
        Plank(Hut+V(S*55,84,106),{9,9,216});
    }
    for(int J=0;J<7;++J)Frame.Box(Hut+V(-42+14.*J,85,94),{13.9,7,183},Sage);
    for(double H:{30.,154.})Frame.Box(Hut+V(0,90,H),{95,5,8},Oak);
    Frame.Box(Hut+V(36,95,94),{24,6,5},Iron);
    for(int J=0;J<3;++J)Frame.Box(Hut+V(0,84,192+J*7.),{64,5,4},Iron);
    Tiling(Frame,HouseRand,Hut+V(-94,-94,245),East,{0,22,-3},10,10,20);
    for(int J=0;J<5;++J)Frame.Egg(Hut+V(-133,54.-J*35,38),{47,43,76},Dye(0x4b643c,.8+J*.06),10,7);
    Map.Block(XY(Hut)+Point(-133,-15),71,197);


    for(int W=0;W<UE_ARRAY_COUNT(LoftWindow::Windows);++W){
        const auto& Win=LoftWindow::Windows[W];
        for(int S:{-1,1}){
            Clay Shutter;
            Shutter.Joinery=true;
            double Span=Win.Width;
            for(int J=0;J<6;++J)
                Shutter.Box({-S*(J+.5)*Span/6,0,0},{Span/6-.15,5,Win.Height},J%2?Oak:Cedar);
            for(double H:{-29.,29.}){
                Shutter.Box({-S*Span*.5,3,H},{Span-2,3,7},Oak);
                Shutter.Box({-S*Span*.31,5,H},{Span*.62,2,3},Iron);
            }
            // A rubbed iron pull sits on the inside face of each shutter.
            V Pull(-S*(Span-7.),4.,-5.);
            for(double H:{-6.,6.}){
                Shutter.Rod(Pull+V(0,0,H),Pull+V(0,5,H),1.5,1.,Iron,8);
                Shutter.Egg(Pull+V(0,0,H),V(2.6,1.,2.6),Iron,8,4);
            }
            Shutter.Rod(Pull+V(0,5,-6),Pull+V(0,5,6),1.1,1.1,Dye(0x8b6b44),10);
            auto* Panel=Shutter.Mount(Root,Grain,Land);
            Panel->SetRelativeLocation(Win.Center+FRotator(0,Win.Yaw,0).RotateVector({Span*S,-24,0}));
            Panel->SetRelativeRotation(FRotator(0,Win.Yaw+90.*S,0));
            Parts.Add(LoftWindow::Leaf(W,S),Panel);
        }
    }
    for(int S:{-1,1})WindowLinen(Cloth,{83,-3868,224},{.78*S,0,0},{0,1,0});
    Frame.Rod({-5,-3868,224},{171,-3868,224},2,2,Oak);

    Frame.Mount(Root,Grain,Land);
    Cloth.Finish(.2f);
    Cloth.Mount(Root,Handwork,Land,true,true);
    Embers.Mount(Root,Glow,Land,false);
}
