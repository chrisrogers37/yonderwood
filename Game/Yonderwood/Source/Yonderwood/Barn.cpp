#include "Stock.h"
#include "RigidCarry.h"
#include "Camera/CameraComponent.h"
#include "Evening.h"
#include "Woodwork.h"
#include "YardWear.h"
#include "LandscapeGrid.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const V BellArm(0,-30,0), BellUp(0,0,1);
constexpr double BellDrop=92.;

// Turn the casting back inside the sound bow. From below the player sees
// the dark inner wall, the striker and a narrow, bright edge of bare metal.
void CastBell(Clay& Body)
{
    const Color Bright=Dye(0xedba66),Bronze=Dye(0xb27c40),Inside=Dye(0x513829);
    const Color Green=Dye(0x447f71),Deep=Dye(0x32544d);
    struct Band { double Radius,Drop; Color Tint; };
    const Band Profile[]={
        {2,4,Bronze},{4,6,Bright},{4,7,Green},{9,8,Green},{11,10,Bronze},
        {11.6,11,Bright},{11.4,12,Deep},{11,13,Green},{11.6,21,Green},
        {12.6,26,Green},{13.7,29,Deep},{14.3,29.4,Bright},{14,30,Bronze},
        {15.7,32,Green},{18.5,34,Bronze},{18.5,35,Bright},{16.8,35.5,Bronze},
        {14.2,33,Inside},{11,27,Inside},{9.4,14,Inside},{8,11,Inside},{1,9,Inside}
    };
    constexpr int Sides=40;
    for(int I=0;I<Sides;++I){
        const double A=2*UE_PI*I/Sides,B=2*UE_PI*(I+1)/Sides;
        const V U(FMath::Cos(A),FMath::Sin(A),0),W(FMath::Cos(B),FMath::Sin(B),0);
        for(int J=1;J<int(UE_ARRAY_COUNT(Profile));++J){
            const auto& P=Profile[J-1];
            const auto& Q=Profile[J];
            float Gain=1+.11*FMath::Sin(A*7+J*.32)+.065*FMath::Cos(A*13-J*.58);
            Body.Quad(U*P.Radius-BellUp*P.Drop,U*Q.Radius-BellUp*Q.Drop,
                      W*Q.Radius-BellUp*Q.Drop,W*P.Radius-BellUp*P.Drop,Q.Tint*Gain);
        }
        // Raised diamonds and a bead at each point, rubbed clean on the relief.
        if(I%4==0){
            V Mid=U*11.6-BellUp*20,Side=V(-U.Y,U.X,0)*2.5;
            V Tip=Mid+U*1.25,Top=Mid+BellUp*4-U*.45,Foot=Mid-BellUp*4+U*.45;
            Body.Tri(Mid-Side,Tip,Top,Bronze);
            Body.Tri(Top,Tip,Mid+Side,Bright);
            Body.Tri(Mid+Side,Tip,Foot,Bronze);
            Body.Tri(Foot,Tip,Mid-Side,Bright);
            Body.Egg(Mid-BellUp*6.1+U,{.78,.78,.78},Bright,8,4);
        }
    }
    Body.Rod({0,0,-7},{0,0,0},2.2,3,Bronze,16);
    Body.Rod({0,0,0},BellArm,2.8,1.36,Deep,12);
    Body.Egg(BellArm,V(2.3),Bright,12,7);
    Body.Rod({-6,0,0},{6,0,0},4.5,4.5,Bronze,16);
    Body.Rod({-6,0,0},{-7,0,0},3.6,3,Bright,12);
}

void BellCord(Clay& Rope)
{
    const Color Hemp=Dye(0xd4ac6c),Twine=Dye(0x916337),Red=Dye(0xae3729);
    // Sweep one three-lobed section down the cord. Shared vertices keep
    // the strands continuous without end caps at each turn of the twist.
    const double Radius[]={.96,1.31,1.44,1.31};
    constexpr int Sides=12,Steps=Sides*12;
    for(int I=0;I<=Steps;++I){
        int Row=Rope.Points.Num();
        for(int J=0;J<Sides;++J){
            double A=2*UE_PI*(I+J)/Sides;
            V Normal(FMath::Cos(A),FMath::Sin(A),0);
            Rope.Add(Normal*Radius[J%4]-BellUp*((BellDrop-8)*I/Steps),Normal,J%4?Hemp:Twine);
        }
        if(I==0)continue;
        for(int J=0;J<Sides;++J){
            int A=Row+J,B=Row+(J+1)%Sides;
            Rope.Face(A-Sides,A,B-Sides);
            Rope.Face(B-Sides,A,B);
        }
    }
    V End=-BellUp*BellDrop;
    Rope.Rod(End+BellUp*11,End-BellUp*9,1.93,2.35,Dye(0x8d502c),14);
    for(int I=-8;I<=8;++I){
        V Wrap=End+BellUp*I;
        Rope.Rod(Wrap,Wrap+BellUp,2.57,2.39,FMath::Abs(I)==6?Hemp:Red,14);
    }
    Rope.Egg(End-BellUp*9,{3.6,3.6,3.1},Twine,14,8);
    for(int I=-5;I<=5;++I)
        Rope.Rod(End-BellUp*11,End+V(FMath::Cos(I*3.),I*.68,-18+FMath::Sin(I*5.)*2),
                 .64,.25,I%2?Twine:Hemp,5);
}

void HayTools(Clay& Wood,Clay& Straw,V Base,FRandomStream& Wear)
{
    const V X(1,0,0),Y(0,1,0),Up(0,0,1);
    const Color Ash=Dye(0xae7645),Oak=Dye(0x764732),Binding=Surface(Dye(0x443b30),.82f);
    V Rail=Base+V(-332,-230,168);
    EasedBoard(Wood,Rail,Y*59,Up*9,12,Oak);
    for(double S:{-1.,1.}){
        V Pin=Rail+Y*(S*51)-X*6;
        Wood.Rod(Pin,Pin-X*1.4,1.6,1.2,Binding);
        V Head=Rail+Y*(S*25)-X*13;
        for(double Side:{-1.,1.}){
            V Peg=Head+Y*(Side*6);
            Wood.Rod(Peg+X*9,Peg-X*6+Up,1.7,1.45,Ash);
            Wood.Egg(Peg-X*6+Up,V(2),Ash);
        }
        V Foot=Head+V(-3,-S*5,S<0?-146:-139);
        Wood.Rod(Head,Foot,2.23,1.73,Ash,12);
        Wood.Egg(Foot,V(1.75),Ash);
        for(int I=0;I<6;++I)
            Wood.Rod(Head-Up*(5+I),Head-Up*(6+I),2.36,2.26,I==0||I==5?Binding:Oak,10);
        if(S<0){
            // A split ash fork with steam-bent tines, still holding a wisp of hay.
            for(int I=-1;I<=1;++I){
                V Knee=Head+V(0,9*I,4.5),Bend=Knee+V(-3,3*I,14);
                Wood.Rod(Head,Knee,2.35,1.92,Ash);
                Wood.Rod(Knee,Bend,1.92,1.49,Ash);
                Wood.Rod(Bend,Bend+V(2,1.3*I,18),1.5,.31,Dye(0xc48a50));
            }
            for(int K=0;K<12;++K){
                V Stem=Head+V(-1.5,Wear.FRandRange(-8,5),Wear.FRandRange(4,10));
                Straw.Rod(Stem,Stem+V(-6,13,Wear.FRandRange(-12,8)),.34,.16,Dye(0xe4b664),4);
            }
        }else{
            V Teeth=Head+Up*5;
            EasedBoard(Wood,Teeth,Y*26,Up*3.4,5,Ash);
            Wood.Rod(Head-Up*4,Teeth,2.25,2.3,Oak);
            for(int I=-5;I<=5;++I){
                V Tooth=Teeth+Y*(I*4.74);
                Wood.Rod(Tooth,Tooth+V(-3,0,I==-3?5:14),1.3,.62,Oak);
            }
        }
    }

    // An old shelf under the eaves became a nest. The rim hides the eggs
    // from the path, but they come into view when you lean over the shelf.
    V Nest=Base+V(-345,-306,132);
    EasedBoard(Wood,Nest-Up*2,Y*22,X*20,4,Oak);
    for(double S:{-1.,1.}){
        V Foot=Nest+Y*(S*15);
        Wood.Rod(Foot+V(20,0,-30),Foot+V(-13,0,-5),3,2.5,Oak);
    }
    Straw.Egg(Nest+Up*2.2,{12,11,2.7},Dye(0x513321),16,7);
    for(int I=0;I<130;++I){
        double A=I*2.4,Radius=Wear.FRandRange(9.8,12.6);
        V P=Nest+V(Radius*FMath::Cos(A),Radius*FMath::Sin(A),Wear.FRandRange(1.1,7));
        V Twig=V(-FMath::Sin(A),FMath::Cos(A),0)*Wear.FRandRange(4,8);
        Straw.Rod(P-Twig,P+Twig+Up*Wear.FRandRange(-1.,1.8),.77,.31,
                  Dye(I%4?0x946036:0xcf9a53,Wear.FRandRange(.58,1.24)),5);
    }
    for(int I=0;I<3;++I){
        V Egg=Nest+V(3.5*FMath::Cos(I*2.1),3.5*FMath::Sin(I*2.1),7.6);
        Straw.Egg(Egg,{2.48,2.48,3.33},Dye(0x95cfc6),14,9);
        for(int K=0;K<12;++K){
            double A=K*2.4,T=.29+.073*K;
            V Fleck(2.48*FMath::Cos(A)*FMath::Sin(T),2.48*FMath::Sin(A)*FMath::Sin(T),3.33*FMath::Cos(T));
            Straw.Egg(Egg+Fleck,V(Wear.FRandRange(.13,.29)),Dye(0x664335),6,3);
        }
    }
}

// Evidence of the short turn around the herb shed. Follow the existing
// walk, thinning the compacted soil out into the verge at both edges.
void BarnTrack(Clay& Earth,FRandomStream& G)
{
    struct Station { Point Center,HalfWidth; };
    const Station Turns[]={
        {{-541,-1927},{0,23}},{{-289,-1920},{0,52}},{{-64,-1906},{-6,43}},
        {{80,-1856},{-48,51}},{{145,-1764},{-51,12}},{{148,-1510},{-39,2}},
        {{165,-1348},{-52,16}},{{222,-1256},{-48,47}},{{318,-1217},{-8,55}},
        {{480,-1210},{2,76}},{{584,-1210},{0,108}}
    };
    const Color Dry=Dye(0xa88b62),Damp=Dye(0x735740),Grass=Dye(0x788048);
    int Last=-1;
    for(int I=1;I<int(UE_ARRAY_COUNT(Turns));++I){
        const Station A=Turns[I-1],B=Turns[I];
        const int Count=FMath::CeilToInt((B.Center-A.Center).Size()/25.);
        for(int K=I==1?0:1;K<=Count;++K){
            const double T=double(K)/Count;
            Point Center=FMath::Lerp(A.Center,B.Center,T);
            Point Side=FMath::Lerp(A.HalfWidth,B.HalfWidth,T);
            int Row=Earth.Points.Num();
            for(int J=-4;J<=4;++J){
                const bool Rim=FMath::Abs(J)==4;
                double Shift=J*.25+G.FRandRange(-.09,.09);
                Point P=Center+Side*Shift;
                auto Soil=LandscapeGrid::Soil(P);
                const double Wet=Ease(-.3,.68,Wave(5*P.X,6*P.Y)+.35*Wave(16*P.X,11*P.Y));
                Color Tint=FMath::Lerp(Dry,Damp,float(Wet));
                if(Rim)Tint=Grass;
                else if(FMath::Abs(J)==3)Tint=FMath::Lerp(Tint,Grass,.43f);
                // Feather the join to the existing trail by the garden.
                if(I==1)Tint=FMath::Lerp(Dye(0xae9066),Tint,float(Ease(0,.47,T)));
                int N=Earth.Add(Soil.Foot+V(0,0,Rim||K==0?-.09:.25),Soil.Normal,
                                Surface(Tint*G.FRandRange(.83,1.13),.7f));
                if(Last>=0 && J>-4){
                    const int Prev=Last+J+4;
                    Earth.Face(Prev-1,N-1,N);
                    Earth.Face(Prev-1,N,Prev);
                }
            }
            Last=Row;
        }
    }
}

// A damp fan of trampled soil under the lip of the barn trough.
void TroughMud(Clay& Earth,V Center)
{
    V Up(0,0,1);
    int Mid=Earth.Add(Center,Up,Surface(Dye(0x48372b),.7f));
    for(int I=0;I<30;++I){
        double A=2*UE_PI*I/30.;
        V Edge=V(95*FMath::Cos(A),38*FMath::Sin(A),0)*(1.+.13*FMath::Sin(5*A)+.11*FMath::Cos(9*A));
        Earth.Add(Center+Edge-Up*.38,Up,Surface(Dye(0x806445),.7f));
    }
    for(int I=0;I<30;++I)
        Earth.Face(Mid,Mid+1+I,Mid+1+(I+1)%30);
}

// Two pointed toes press into the dark centre of a raised muddy rim.
void Hoof(Clay& Earth,V At,double Angle)
{
    V Front(FMath::Cos(Angle),FMath::Sin(Angle),0),Side(-Front.Y,Front.X,0),Up(0,0,1);
    for(double S:{-1.,1.}){
        V P=At+Side*(S*1.75);
        int Center=Earth.Add(P,Up,Surface(Dye(0x382b20),.7f));
        for(int I=0;I<9;++I){
            double A=2*UE_PI*I/9,X=FMath::Cos(A);
            V Toe=Front*(X*4.3)+Side*(FMath::Sin(A)*(1.26-.39*X)-S*.39*X);
            Earth.Add(P+Toe+Up*.24,Up,Surface(Dye(0x583f2d),.7f));
            Earth.Add(P+Toe*1.42-Up*.22,Up,Surface(Dye(0x8d714f),.7f));
        }
        for(int I=0;I<9;++I){
            int A=Center+1+2*I,B=Center+1+2*((I+1)%9);
            Earth.Face(Center,A,B);
            Earth.Face(A,A+1,B+1);
            Earth.Face(A,B+1,B);
        }
    }
}

void BarnWear(Clay& Wood,Clay& Straw,V Base,FRandomStream& Wear)
{
    // The loose chaff follows the grade. Most of it collects at the two jambs.
    for(int I=0;I<230;++I){
        double Offset=I%3?Wear.FRandRange(110,177):Wear.FRandRange(0,205);
        Point P=XY(Base)+Point(-360-Wear.FRandRange(0,I%3?27:78),I%2?Offset:-Offset);
        Point Tip=P+Point(Wear.FRandRange(-17,9),Wear.FRandRange(-15,15));
        Straw.Rod(Valley::At(P,.6),Valley::At(Tip,Wear.FRandRange(.4,2.5)),.38,.14,
                  Dye(0xc5964c,Wear.FRandRange(.6,1.35)),4);
    }
}
}

void AWalker::Barn()
{
    // Clear center aisle, with collision only on the walls and furnishings.
    Point Center(942,-1210);
    for(double S:{-1.,1.}){
        Map.Block(Center+Point(0,S*355),647,24);
        Map.Block(Center+Point(-328,S*249),46,211);
    }
    Map.Block(Center+Point(320,0),24,715);
    const V Base=Valley::At(Center);
    const V Up(0,0,1), X(1,0,0), Y(0,1,0);
    FRandomStream G(Map.Seed+486);
    Clay Boards,Roof,Hay;
    Boards.Joinery=true;
    auto Beam=[&](V A,V B,double W,double H){
        Hew(Boards,G,Base+A,Base+B,W,H,Dye(0x553926,G.FRandRange(.79,1.36)));
    };
    auto Plank=[&](){
        return Dye(G.FRand()>.55?0x8e583a:0x805036,G.FRandRange(.75,1.22));
    };
    const Color Iron=Surface(Dye(0x302f29),.83f);
    const Color Shadow=Surface(Dye(0x291e17),.85f);
    Boards.Box(Base+V(0,0,-6),{633,709,13},Surface(Dye(0x786049),.7f));
    for(int S:{-1,1}){
        const double Sign=S;
        Rubble(Boards,G,Base+V(-324,354*Sign,-56),X,Up,Y*Sign,648,126,6);
        for(int I=0;I<27;++I){
            V B=Base+V(-312+24.*I,Sign*357,215);
            Boards.Box(B,{23.1,G.FRandRange(9,16),302},Plank());
            // Short split battens interrupt the vertical seams.
            Boards.Box(B+V(11.5,Sign*7,4),{4,5,296},Plank());
        }
        Beam({-334,Sign*364,68},{334,Sign*364,68},17,16);
        Beam({-382,Sign*362,369},{382,Sign*362,369},24,27);
        for(double Offset:{-315.,-103.,103.,315.}){
            Beam({Offset,Sign*365,59},{Offset,Sign*365,371},19,20);
            for(int Side:{-1,1})if(FMath::Abs(Offset+88*Side)<316)
                Beam({Offset,Sign*366,271},{Offset+88*Side,Sign*366,360},13,14);
        }

        // Dark split shingles leave the cottage's red ridge distinctive.
        const V Top=Base+V(-373,0,623),Fall(0,Sign*22,-15);
        const V Edge=Fall*19;
        Roof.Quad(Top-X*16,Top+X*772,Top+X*772+Edge,Top-X*16+Edge,Surface(Dye(0x392e29),.6f));
        Tiling(Roof,G,Top+Fall*.4+Up*5,X,Fall,32,19,24);
        Beam({-387,0,621},{-387,Sign*422,335},18,20);
        Beam({387,0,621},{387,Sign*422,335},18,20);
        Beam({-390,Sign*414,333},{391,Sign*414,333},18,21);
        for(int K=-4;K<=4;++K)
            Beam({K*84.,Sign*342,378},{K*84.,Sign*414,331},13,14);

        const double EndX=Sign*321;
        for(int I=-14;I<=14;++I){
            double YY=24.4*I;
            double H=613-FMath::Abs(YY)*.68;
            double Low=Sign<0&&FMath::Abs(YY)<146?287.:Sign>0?-12.:46.;
            Boards.Box(Base+V(EndX,YY,(H+Low)*.5),{G.FRandRange(9,14),23.5,H-Low},Plank());
        }
        for(int Side:{-1,1}){
            double B=Side>0?148:-357;
            Rubble(Boards,G,Base+V(EndX,B,-55),Y,Up,X*Sign,209,117,5);
            Beam({EndX,Side*350.,49},{EndX,Side*350.,377},24,23);
            Beam({EndX+Sign*13,Side*350.,239},{EndX+Sign*13,Side*221.,368},19,17);
            Beam({EndX+Sign*11,Side*358.,363},{EndX+Sign*11,0,609},20,18);
            Beam({EndX+Sign*12,Side*133.,374},{EndX+Sign*12,Side*133.,522},15,16);
        }
        Beam({EndX+Sign*12,-362,370},{EndX+Sign*12,362,370},25,27);
        Beam({EndX+Sign*12,0,505},{EndX+Sign*12,0,614},16,16);
    }
    for(auto& ColorValue:Roof.Colors){
        ColorValue.R*=.39f;
        ColorValue.G*=.93f;
        ColorValue.B*=1.44f;
    }
    Beam({-396,0,630},{394,0,630},26,25);

    // A high hayloft with a dark recess, a pulley and loose straw on the sill.
    Boards.Box(Base+V(-335,0,444),{9,163,123},Shadow);
    Beam({-349,-91,508},{-349,91,508},17,15);
    Beam({-356,-105,383},{-356,105,383},43,13);
    for(double Side:{-1.,1.}){
        Beam({-345,Side*83,379},{-345,Side*83,509},18,16);
        for(int I=0;I<4;++I)
            Boards.Box(Base+V(-351,Side*(98+I*16),439),{8,15,99},Plank());
        Beam({-357,Side*91,403},{-357,Side*154,473},8,10);
    }
    Beam({-325,0,544},{-452,0,544},17,17);
    Boards.Rod(Base+V(-440,-6,524),Base+V(-440,6,524),12,12,Iron,16);
    for(double DX:{-452.,-428.})
        Boards.Rod(Base+V(DX,0,524),Base+V(DX,0,DX<-440?303:393),1.6,1.6,Dye(0xb59054));
    for(int I=0;I<450;++I){
        V P=Base+V(-342,G.FRandRange(-73,73),G.FRandRange(384,420));
        Hay.Rod(P,P+V(G.FRandRange(-25,-6),G.FRandRange(-23,23),G.FRandRange(-17,7)),
                .88,.28,Dye(0xd8aa5b,G.FRandRange(.58,1.12)),4);
    }

    const Color Timber=Dye(0x745239),WaterTint=Dye(0x537779);
    for(double S:{-1.,1.}){
        Beam({-346,S*152,-12},{-346,S*152,291},24,22);
        for(int I=0;I<7;++I)Boards.Box(Base+V(-343,S*(164+I*20),138),{10,19.7,276},Plank());
        Beam({-351,161*S,30},{-351,284*S,243},11,12);
        for(double H:{34.,241.})Boards.Box(Base+V(-355,213*S,H),{6,119,8},Iron);
        for(double DX:{-210.,210.})Beam({DX,327*S,0},{DX,327*S,378},22,22);
        Beam({210*S,-342,351},{210*S,342,351},17,18);
    }
    Beam({-346,-189,288},{-346,189,288},26,25);
    for(int J=0;J<28;++J)Boards.Box(Base+V(203,-324+J*24.,361),{216,23.6,10},Plank());
    for(int I=0;I<35;++I){
        V M=Base+V(G.FRandRange(155,265),G.FRandRange(-280,280),G.FRandRange(380,415));
        Hay.Egg(M,{48,38,27},Dye(0xa58046,G.FRandRange(.63,1.2)),8,5);
    }
    for(double DX:{-292.,0.,292.}){
        for(double DY:{115.,327.})Beam({DX,DY,-5},{DX,DY,128},14,14);
        for(double H:{30.,67.,104.})Beam({DX,115,H},{DX,327,H},9,14);
    }
    for(double S:{-1.,1.}){
        Beam({S*144,115,0},{S*144,115,123},14,14);
        for(double H:{30.,67.,104.})Beam({S*144,115,H},{S*292,115,H},9,14);
        Map.Block(Center+Point(S*218,115),160,16);
        for(int J=0;J<410;++J){
            V A=Base+V(S*G.FRandRange(14,278),G.FRandRange(131,316),G.FRandRange(1,5));
            Hay.Rod(A,A+V(G.FRandRange(-18,18),G.FRandRange(-20,20),G.FRandRange(0,6)),.9,.35,Dye(0xb79358),4);
        }
    }
    Map.Block(Center+Point(0,221),18,222);
    V ShelfBase=Valley::At(BlanketShelf());
    Map.Block(BlanketShelf(),184,64);
    for(double S:{-1.,1.})for(double K:{-1.,1.})Boards.Box(ShelfBase+V(S*85,K*26,91),{9,9,182},Timber);
    for(double H:{16.,72.,126.,179.})Boards.Box(ShelfBase+Up*H,{184,62,8},Timber);
    for(double DX:{-56.,0.,56.}){
        Hay.Egg(ShelfBase+V(DX,0,42),{24,23,23},Dye(0xa58a62));
        Hay.Rod(ShelfBase+V(DX,0,61),ShelfBase+V(DX,0,68),5,10,Dye(0x8b7955));
    }
    for(double S:{-1.,1.})for(int J=0;J<3;++J)
        Hay.Box(ShelfBase+V(55*S,0,81.+J*9),{40,39,8},Dye(J==1?0x665846:0x938266));
    // Spring shears on the upper shelf.
    V Loop=ShelfBase+V(-27,18,132);
    for(int J=0;J<14;++J){
        auto Arc=[&](int N){double A=N*UE_PI/14;return Loop+V(-7*FMath::Sin(A),7*FMath::Cos(A),0);};
        Boards.Rod(Arc(J),Arc(J+1),1,1,Iron);
    }
    for(double S:{-1.,1.}){
        Boards.Rod(Loop+Y*S*7,Loop+V(20,4*S,0),1.2,1.5,Iron);
        V A=Loop+V(19,4*S,0);
        Boards.Rod(A,A+V(19,-3*S,0),3,.3,Dye(0x99928a),6);
    }
    for(double DX:{-62.,48.,69.}){
        V A=ShelfBase+V(DX,0,130);
        Boards.Rod(A,A+Up*25,9,10,Timber,14);
        Boards.Rod(A+Up*25,A+Up*28,11,11,Iron,14);
    }

    auto* FarmRoot=Land->GetOwner();
    // Separate the bail at its two rivets so the left hand can tip the
    // staves while the right hand keeps its purchase. Leave the mouth open.
    Clay Pail,Bail,SurfaceWater,Stream;
    Pail.Rod({0,0,0},{0,0,2},14,14,Dye(0x402819),20);
    for(int J=0;J<20;++J){
        auto Radial=[](int K){double A=K*UE_PI/10.;return V(FMath::Cos(A),FMath::Sin(A),0);};
        V A=Radial(J),B=Radial(J+1);
        // Either bail end can lead on landing. Match opposite staves.
        const int Shade=(J%10)%3;
        const Color Wood=Dye(Shade==0?0x965f38:Shade==1?0x875331:0x754425);
        Pail.Quad(A*14,B*14,B*18+Up*30,A*18+Up*30,Wood);
        Pail.Quad(A*13,A*16.6+Up*30,B*16.6+Up*30,B*13,Dye(0x56301d));
        Pail.Quad(A*18+Up*30,B*18+Up*30,B*16.6+Up*30,A*16.6+Up*30,Dye(0xc28e57));
        for(double H:{4.,26.}){
            double R=14.45+H*4./30.;
            Pail.Quad(A*R+Up*H,B*R+Up*H,B*(R+.4)+Up*(H+3),A*(R+.4)+Up*(H+3),Iron);
            Pail.Quad(A*(R+.4)+Up*(H+3),B*(R+.4)+Up*(H+3),B*(R-.1)+Up*(H+3),A*(R-.1)+Up*(H+3),Iron);
        }
    }
    for(double S:{-1.,1.}){
        Pail.Rod({0,16*S,25},{0,19*S,25},2.3,1.6,Iron,12);
        Bail.Rod({0,18.5*S,25},{0,9*S,48},.83,.83,Iron);
        Bail.Rod({0,9*S,48},{0,7*S,48},1.,1.,Iron);
        Bail.Rod({0,7*S,48},{0,8*S,48},2.15,2.15,Dye(0xbc9252),16);
    }
    Bail.Rod({0,-7,48},{0,7,48},2,2,Timber,16);
    SurfaceWater.Rod({0,0,-.2},{0,0,0},16.4,16.4,WaterTint,20);
    for(double Y0:{-7.,4.,8.})
        SurfaceWater.Rod({-7,Y0,.04},{-2,Y0,.04},.21,.06,Dye(0xa5ccca));
    auto* HeldPail=Bail.Mount(FarmRoot,Lit,Eye,false);
    HeldPail->SetRelativeScale3D(V(.75)); // 2 cm grip matches the hand's 1.5 cm radius.
    Parts.Add(TEXT("HeldPail"),HeldPail);
    auto* Staves=Pail.Mount(FarmRoot,Lit,HeldPail,false);
    Parts.Add(TEXT("PailStaves"),Staves);
    Parts.Add(TEXT("PailWater"),SurfaceWater.Mount(FarmRoot,Lit,Staves,false));
    // A unit arc. Stretch the run and fall to the moving lip and trough.
    for(int J=0;J<14;++J){
        auto Edge=[](int K,int Side){
            const double T=K/14.,A=Side*UE_PI/4.,Scale=1.-.58*T;
            return V(T,FMath::Cos(A)*Scale,-T*(.21+.79*T)+.018*FMath::Sin(A)*Scale);
        };
        for(int S=0;S<8;++S)
            Stream.Quad(Edge(J,S),Edge(J,S+1),Edge(J+1,S+1),Edge(J+1,S),S==2?Dye(0xb9dcdf):WaterTint);
    }
    Parts.Add(TEXT("PailStream"),Stream.Mount(FarmRoot,Lit,Land,false));
    for(int I=0;I<2;++I){
        const V T=Valley::At(TroughSpot(I));
        Map.Block(TroughSpot(I),162,65);
        Boards.Box(T+Up*12,{160,62,9},Timber);
        for(double S:{-1.,1.}){
            Boards.Box(T+V(76*S,0,31),{9,62,40},Timber);
            Boards.Box(T+V(50*S,0,1),{18,72,19},Timber);
            // Water-darkened lower staves give way to a rubbed ash rim.
            for(int J=0;J<3;++J){
                Color Tint=FMath::Lerp(Plank(),Dye(J==2?0xae8656:0x503a28),J==1?.2f:.53f);
                EasedBoard(Boards,T+V(0,28*S,19.+J*12),X*80,Up*5.95,7,Tint);
            }
            for(double K:{-1.,1.})Boards.Box(T+V(62*K,32*S,31),{6,2,38},Iron);
        }
        Clay Water;
        Water.Box({0,0,0},{144,50,2},WaterTint);
        auto* Level=Water.Mount(FarmRoot,Lit,Land);
        Level->SetRelativeLocation(T+Up*28);
        Parts.Add(StockPart(TEXT("TroughWater"),I),Level);
        auto* Bucket=Pail.Mount(FarmRoot,Lit,Land);
        Bucket->SetRelativeLocation(Valley::At(PailSpot({I})));
        Bail.Mount(FarmRoot,Lit,Bucket);
        auto* RestWater=SurfaceWater.Mount(FarmRoot,Lit,Bucket,false);
        // Match the full moving disk through the change of support.
        const auto FullDisk=RigidCarry{}.Surface(0.,0.,1.,1.);
        RestWater->SetRelativeLocation({0,0,FullDisk.Level});
        RestWater->SetRelativeScale3D({FullDisk.Radius,FullDisk.Radius,1.});
        Parts.Add(StockPart(TEXT("RestWater"),I),RestWater);
        Parts.Add(StockPart(TEXT("YardPail"),I),Bucket);
    }
    FRandomStream Wear(Map.Seed+8719);
    BarnWear(Boards,Hay,Base,Wear);
    HayTools(Boards,Hay,Base,Wear);
    BarnTrack(Boards,Wear);
    TroughMud(Boards,Valley::At(TroughSpot(0))+V(-7,34,.82));
    YardWear::Sill(Boards,Base+V(-339,0,1.72),151,23);
    for(double S:{-1.,1.}){
        YardWear::Chaff(Hay,Wear,Base+V(-416,S*64,.26),31,27,45);
        YardWear::Chaff(Hay,Wear,Base+V(-347,S*99,1.49),9,35,26);
        YardWear::Chaff(Hay,Wear,Base+V(-260,S*97,.5),45,26,81);
    }
    YardWear::Chaff(Hay,Wear,Base+V(-117,84,.5),103,21,117);
    YardWear::Chaff(Hay,Wear,Base+V(-96,-146,.5),84,22,53);
    YardWear::Chaff(Hay,Wear,Base+V(-188,4,.5),106,51,49);
    for(int I=0;I<9;++I){
        double Y0=(I%2?12.:-9.)+Wear.FRandRange(-4,4)-19*FMath::Sin(.47*I);
        V Print=Base+V(-608.+I*29+Wear.FRandRange(-4,4),Y0,.41);
        Hoof(Boards,Print,Wear.FRandRange(-.2,.23)-.25*FMath::Cos(.47*I));
    }
    for(int I=0;I<4;++I)
        Hoof(Boards,Base+V(-283.+I*28,I%2?6.:-15.,.63),Wear.FRandRange(-.36,-.06));

    // The hand target sits directly below the eye of the short lever.
    V Pivot=BellSpot()-BellArm+Up*BellDrop;
    EasedBoard(Boards,Pivot+V(58,0,-14),Up*29,Y*13,13,Dye(0x6e4227));
    Boards.Box(Pivot+V(51,0,-13),{3,8,45},Iron);
    for(double Z:{5.,-31.})
        Boards.Rod(Pivot+V(51,0,Z),Pivot+V(47,0,Z),2.5,2,Iron,8);
    Boards.Rod(Pivot+V(49,0,-29),Pivot+V(23,0,0),2.2,2.9,Iron);
    Boards.Rod(Pivot+X*52,Pivot+X*4,3.8,2.8,Iron,12);

    Clay Body,Rope,Striker;
    CastBell(Body);
    BellCord(Rope);
    Striker.Rod({0,0,0},{0,0,-29},1.2,.94,Dye(0x453126),10);
    Striker.Egg({0,0,-24},{4,4,4.8},Dye(0xab753e),14,9);
    Striker.Egg({0,0,-29},V(1.5),Dye(0xd5a059));
    auto* Bell=Body.Mount(Land->GetOwner(),Lit,Land);
    auto* Pull=Rope.Mount(Land->GetOwner(),Lit,Bell);
    auto* Clapper=Striker.Mount(Land->GetOwner(),Lit,Bell);
    Bell->SetRelativeLocation(Pivot);
    Pull->SetRelativeLocation(BellArm);
    Clapper->SetRelativeLocation(-Up*9);
    Parts.Add(TEXT("YardBell"),Bell);
    Parts.Add(TEXT("BellCord"),Pull);
    Parts.Add(TEXT("BellClapper"),Clapper);

    Boards.Mount(Land->GetOwner(),Grain,Land);
    Roof.Mount(Land->GetOwner(),Grain,Land);
    Hay.Mount(Land->GetOwner(),Lit,Land);
}

void AWalker::ShowBell()
{
    // Pull the lever down, then let the casting swing free. The clapper
    // trails it to the opposite lip at the strike and rebounds faster.
    const double Age=Day.Yard.BellAge,T=FMath::Max(0.,Age-.39);
    const double Stroke=Ease(.18,.39,Age)*(1-Ease(2.3,2.8,Age));
    const double Swing=-28*Stroke*FMath::Exp(-2*T)*FMath::Cos(9*T);
    const double Strike=23*Stroke*FMath::Exp(-3*T)*FMath::Cos(15*T);
    const double Sway=4*Stroke*FMath::Exp(-1.6*T)*FMath::Sin(6*T);
    Parts.FindChecked(TEXT("YardBell"))->SetRelativeRotation(FRotator(0,0,Swing));
    Parts.FindChecked(TEXT("BellCord"))->SetRelativeRotation(FRotator(0,0,Sway-Swing));
    Parts.FindChecked(TEXT("BellClapper"))->SetRelativeRotation(FRotator(0,0,Strike));
}
