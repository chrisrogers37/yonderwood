#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Draw both reliefs as seen from the lane. Turn the second one over on
// the spindle when the carving is finished, including its surface normals.
V Relief(double Across,double Height,double Depth)
{
    return {-Depth,Across,Height};
}

void TurnedRim(Clay& M,bool Night)
{
    const Color Sky=Dye(Night?0x273557:0x579eaa);
    M.Rod({-2,0,0},{-2.35,0,0},23,23,Sky,64);
    // Lathe profile from the lip of the painted panel over the outer edge.
    const Point Profile[]={{22.8,2.12},{23.4,3.03},{23.9,3.1},{24.3,2.66},
                           {25.8,2.66},{26.25,3.05},{27,2.1},{27,0}};
    const uint32 Stain[]={0x7c4627,0xedbe74,0x94572d,0x963e26,0xc28a4d,0xb5753a,0x674025};
    for(int I=0;I<64;++I){
        double A=I*UE_PI/32,B=(I+1)*UE_PI/32;
        auto Edge=[](double Angle,Point P){
            return Relief(P.X*FMath::Cos(Angle),P.X*FMath::Sin(Angle),P.Y);
        };
        for(int J=0;J<UE_ARRAY_COUNT(Profile)-1;++J){
            Point P=Profile[J],Q=Profile[J+1];
            M.Quad(Edge(A,P),Edge(B,P),Edge(B,Q),Edge(A,Q),Dye(Stain[J],.96+.1*FMath::Sin(19*A+J)));
        }
        if(I%2==0){
            const double T=(A+B)*.5;
            M.Quad(Edge(T,{24.5,2.7}),Edge(T+.055,{25,2.7}),Edge(T,{25.65,2.7}),
                   Edge(T-.055,{25,2.7}),Dye(I%8?0xe2aa61:0xffe0ab));
        }
    }
}

void Meadow(Clay& M,bool Night)
{
    // A rolling horizon and a darker bank, bounded by the turned lip.
    for(int Row=0;Row<2;++Row){
        V LastTop,LastBottom;
        for(int I=0;I<=40;++I){
            const double A=(.04+.92*I/40.)*UE_PI,U=-22.96*FMath::Cos(A);
            const double Extent=22.96*FMath::Sin(A);
            const double H=Row?-6.5+1.8*FMath::Sin(U*.18):-2+2.7*FMath::Cos(U*.21+2);
            const double D=2.46+.12*Row;
            V Top=Relief(U,FMath::Clamp(H,-Extent,Extent),D),Bottom=Relief(U,-Extent,D);
            if(I){
                const Color Paint=Dye(Night?(Row?0x25444a:0x376469):(Row?0x538040:0x9ab654));
                if(LastBottom!=LastTop)M.Tri(LastBottom,LastTop,Top,Paint);
                if(Top!=Bottom)M.Tri(LastBottom,Top,Bottom,Paint);
            }
            LastTop=Top;
            LastBottom=Bottom;
        }
    }
    const Color Gold=Dye(Night?0xffedb0:0xffc244);
    const V Center=Relief(-8,13,2.58);
    if(Night){
        V Outer,Inner;
        for(int I=0;I<=24;++I){
            double A=(.3+1.4*I/24.)*UE_PI;
            V P=Center+Relief(5.4*FMath::Cos(A),5.4*FMath::Sin(A),.27);
            const double T=I*UE_PI/24.;
            V Q=Center+Relief(5.4*FMath::Cos(.3*UE_PI)-4.*FMath::Sin(T),
                              5.4*FMath::Sin(.3*UE_PI)*FMath::Cos(T),.27);
            if(I==1)M.Tri(Outer,Q,P,Gold);
            else if(I==24)M.Tri(Outer,Inner,P,Gold);
            else if(I)M.Quad(Outer,Inner,Q,P,Gold);
            Outer=P;
            Inner=Q;
        }
        for(Point Star:{Point(-17,9),Point(-1,18),Point(3,10),Point(9,15),Point(15,8),Point(18,2)}){
            V P=Relief(Star.X,Star.Y,2.4),Peak=P+V(-.41,0,0);
            for(int S:{-1,1})for(int T:{-1,1}){
                V Corner=P+V(0,S*.36,T*.36);
                V A=P+V(0,S*1.35,0),B=P+V(0,0,T*1.95);
                if(S==T)Swap(A,B);
                M.Tri(Peak,A,Corner,Gold);
                M.Tri(Peak,Corner,B,Gold);
            }
        }
    }else{
        M.Egg(Center,{.59,4.36,4.36},Gold,18,10);
        for(int I=0;I<12;++I){
            double A=I*UE_PI/6;
            V Ray(0,FMath::Cos(A),FMath::Sin(A));
            M.Rod(Center+Ray*5.,Center+Ray*(I%2?6.4:7.35),.49,.07,Gold,5);
        }
    }
    // A field mouse and its long tail disappear into the grass at dusk.
    for(int S:{-1,1})for(int I=0;I<4;++I){
        V P=Relief(S*(11.+2*I),-15.+I,2.79);
        M.Rod(P,P+V(0,S*1.6,3.5),.52,.04,Dye(Night?0x6e9d80:0xbcc75f),5);
        if(!Night)M.Egg(P+V(0,S*1.6,3.5),V(.72),Dye(I%2?0xe75e34:0xffdf84),7,4);
    }
    if(!Night){
        V P=Relief(-6,-17,2.85);
        M.Rod(P,P+V(0,-4.5,1),.27,.07,Dye(0xdf9e70),5);
        M.Egg(P,{.61,2.25,1.2},Dye(0x784a32));
        M.Egg(P+V(0,1,1.15),{.39,.74,.75},Dye(0xd79c6c));
        M.Egg(P+V(-.4,1.3,.25),V(.25),Dye(0x241a18),6,4);
    }
}

void CarvedEwe(Clay& M,bool Night)
{
    const Color Fleece=Dye(0xffedc7),Face=Dye(0x53382c),Ink=Dye(0x261e20);
    const V Body=Relief(-2,Night?-5.1:0,3.18);
    if(!Night)for(double U:{-10.,-6.5,2.5,6.}){
        V Foot=Relief(U,-11.5+.9*FMath::Sin(U),3.17);
        M.Rod(Foot,Foot+V(0,.5,9),.83,1.22,Face,8);
        M.Egg(Foot,{.88,1.18,.84},Ink);
    }
    M.Egg(Body,{1.25,11.4,6.55},Dye(0xe5c799),18,10);
    M.Egg(Body+V(0,-11.6,1),{1.,2.4,2.1},Fleece);
    for(int I=0;I<14;++I){
        double A=I*UE_PI/7;
        V P=Body+V(-.36,9.75*FMath::Cos(A),5.05*FMath::Sin(A));
        M.Egg(P,{1.16,2.77,2.51},Fleece*float(.86+.12*FMath::Sin(A)));
    }
    for(int Row=-1;Row<=1;++Row)for(int I=-2;I<=2;++I){
        V P=Body+V(-.94,I*3.45+Row*.66,Row*3.15);
        M.Egg(P,{1.07,2.54,2.47},Fleece*float(.91+.08*FMath::Cos(I+Row*3.)));
    }
    if(Night){
        // The red blanket has the same ochre and charcoal stripes as the rack.
        for(int I=-5;I<=5;++I){
            double U=I*1.25;
            V P=Body+V(-2.1,U-1,6.54-.034*U*U);
            V End=P-V(0,0,10.+.62*FMath::Cos(double(I)));
            M.Rod(P,P+V(2.2,0,-.4),.85,.79,Dye(0xae4527),8);
            M.Rod(P,End,.85,.81,Dye(I%2?0xa9422c:0xb7492c),8);
            for(int J:{0,1,2}){
                V A=End+V(-.62,0,1.32+.65*J);
                M.Rod(A,A+V(0,0,.7),.7,.69,Dye(J==1?0x4e352c:0xedba69),7);
            }
            M.Rod(End,End+V(0,.3,-1.28),.52,.23,Dye(0xf3d393),6);
        }
    }
    const V Head=Relief(9,Night?-4.9:3.6,5.5);
    M.Egg(Head,{1.48,4.34,4.46},Face,16,10);
    M.Egg(Head+V(-.24,3.14,-1.8),{1.07,3.31,2.34},Dye(0x77533f));
    M.Egg(Head+V(-.58,5.94,-1.75),{.86,1.04,1.15},Ink);
    M.Egg(Head+V(-.85,-4.46,1.27),{.9,3.25,1.52},Face);
    M.Egg(Head+V(-1.53,-4.8,1.22),{.35,1.97,.67},Dye(0xc48368));
    for(int I=-1;I<=1;++I)
        M.Egg(Head+V(-.75,I*2.18,4.-.51*I*I),{1.,1.94,1.72},Fleece);
    V Eye=Head+V(-1.52,1.38,.42);
    if(Night){
        for(int S:{-1,1})M.Rod(Eye,Eye+V(0,S*1.21,.58),.29,.16,Dye(0xefcd9a),6);
    }else{
        M.Egg(Eye,{.31,1.21,1.25},Dye(0xffdb95));
        M.Egg(Eye+V(-.25,.16,0),{.31,.91,1.04},Ink);
        M.Egg(Eye+V(-.55,.43,.44),V(.31),Dye(0xffffed),6,4);
    }
}

// Fit a split rail with a splint and pairs of willow bindings. The two
// spans match the 155 cm post spacing on either side of the opening.
void MendRail(Clay& Wood,Clay& Detail,Point Post,double Span)
{
    const V Start=Valley::At(Post,103*.79),End=Valley::At(Post+Point(0,Span),103*.79);
    const V Along=(End-Start).GetSafeNormal(),Out(-1,0,0),Up=Along^Out;
    const V Mid=FMath::Lerp(Start,End,.37);
    EasedBoard(Wood,Mid+Out*5.4,Along*37,Up*4.1,3.4,Dye(0xb8864e));
    for(int Side:{-1,1}){
        V Tied=Mid+Along*(Side*25.);
        for(int I=-2;I<=2;++I){
            V A=Tied+Along*(I*1.28);
            V Last=A+Out*7.6;
            for(int J=1;J<=12;++J){
                double T=J*UE_PI/6.;
                V P=A+Out*(.95+6.65*FMath::Cos(T))+Up*(6.2*FMath::Sin(T));
                Detail.Rod(Last,P,.71,.71,Dye(I%2?0x866137:0xba8b4b),6);
                Last=P;
            }
        }
        Detail.Rod(Tied+Out*8.15-Along*4.-Up*2,Tied+Out*8.15+Along*4.+Up*2,.91,.61,Dye(0x946739));
    }
    // A snag of pale wool caught where the binding ends.
    V Snag=Mid+Along*27.+Out*7.5;
    for(int I=0;I<8;++I){
        V P=Snag+V(0,FMath::Sin(I*2.)*1.32,-I*1.13);
        Detail.Egg(P,V(2.25-.18*I),Dye(0xe4dbbf,.86+.14*FMath::Cos(4.*I)),7,4);
    }
}

void Clover(Clay& M,FRandomStream& G,Point Base)
{
    for(int I=0;I<15;++I){
        const V Foot=Valley::At(Base+Point(G.FRandRange(-7,7),G.FRandRange(-14,14)),-2);
        const V Tip=Foot+V(G.FRandRange(-6,6),G.FRandRange(-8,8),G.FRandRange(11,28));
        M.Rod(Foot,Tip,.29,.18,Dye(0x608033),5);
        if(I%3==0){
            for(int J=0;J<7;++J){
                V P=Tip+FRotator(0,J*60.,0).Vector()*(J?1.12:0.);
                M.Egg(P,{.97,.97,J?1.6:2.2},Dye(J?0xc16b82:0xf2b9ac),5,4);
            }
        }else for(int J=0;J<3;++J){
            auto R=FRotator(16,I*23.+J*120,0);
            M.Egg(Tip+R.Vector()*2.1,{2.6,1.86,.37},Dye(0x608536,G.FRandRange(.73,1.25)),7,4,R);
        }
    }
}
}

void AWalker::PaddockBadge()
{
    Clay Wood,Detail,Picture;
    const V Pivot=BadgeSpot(),Up(0,0,1);
    const Color Iron=Dye(0x4e4036),Brass=Dye(0xc78b42);
    // A ferrule covers the uneven top of the gate post. The picture
    // turns on the pin between two bronze washers.
    Detail.Box(Pivot-Up*40,{19,18,11},Iron);
    for(int S:{-1,1}){
        Detail.Box(Pivot-Up*(40.+S*4),{19.4,18.4,1.6},Brass);
        Detail.Egg(Pivot+V(S*9.4,0,-40),{1.2,2,2},Brass);
    }
    Detail.Rod(Pivot-Up*36,Pivot-Up*31,5.8,3.86,Iron,12);
    Detail.Rod(Pivot-Up*31,Pivot-Up*27.25,3.86,3.86,Brass,12);
    Detail.Rod(Pivot-Up*30,Pivot+Up*30,1.66,1.66,Iron,12);
    Detail.Rod(Pivot+Up*27.25,Pivot+Up*29,3.61,3.12,Brass,12);
    Detail.Egg(Pivot+Up*30.5,{2.5,2.5,2.9},Iron,12);
    FRandomStream G(Map.Seed+171);
    MendRail(Wood,Detail,XY(Pivot),155);
    MendRail(Wood,Detail,{-665,-355},-155);
    for(Point P:{Point(-676,-65),Point(-681,-34),Point(-654,75),Point(-681,-379)})
        Clover(Detail,G,P);

    Picture.Rod({2.1,0,0},{-2.1,0,0},25.6,25.6,Dye(0x7d492d),64);
    for(bool Night:{false,true}){
        int First=Picture.Points.Num();
        TurnedRim(Picture,Night);
        Meadow(Picture,Night);
        CarvedEwe(Picture,Night);
        if(Night)for(int I=First;I<Picture.Points.Num();++I){
            Picture.Points[I]*=V(-1,-1,1);
            Picture.Normals[I]*=V(-1,-1,1);
        }
    }
    auto* Root=Land->GetOwner();
    Wood.Mount(Root,Grain,Land);
    Detail.Mount(Root,Lit,Land);
    Parts.Add(TEXT("PaddockBadge"),Picture.Mount(Root,Lit,Land));
    Parts[TEXT("PaddockBadge")]->SetWorldLocation(Pivot);
    ShowBadge();
}

void AWalker::ShowBadge()
{
    Parts.FindChecked(TEXT("PaddockBadge"))->SetRelativeRotation(FRotator(0,180.*Ease(0,1,Day.Yard.Badge),0));
}
