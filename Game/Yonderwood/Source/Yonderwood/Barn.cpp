#include "Evening.h"
#include "Woodwork.h"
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

void BarnWear(Clay& Wood,Clay& Straw,V Base,FRandomStream& Wear)
{
    const V Up(0,0,1),Y(0,1,0);
    const Color Split=Dye(0x492d20),Rub=Dye(0xb37c52);
    for(double S:{-1.,1.})for(int I=1;I<7;++I){
        V Plank=Base+V(-346.16,S*(11.+20*I),0);
        for(int K=0;K<13;++K){
            V Top=Plank+V(0,Wear.FRandRange(-8.,8.),Wear.FRandRange(8,268));
            V End=Top-Up*Wear.FRandRange(4,36);
            End.Z=FMath::Max(Base.Z,End.Z);
            Wood.Tri(Top,Top+Y*Wear.FRandRange(.17,.66),End,K%3?Split:Rub);
        }
        V Knot=Plank+V(0,Wear.FRandRange(-6,6),Wear.FRandRange(54,228));
        Wood.Egg(Knot,{.2,1.93,4.7},Rub,10,5);
        Wood.Egg(Knot-Up*.63,{.27,1.5,3.4},Split,10,5);
        Wood.Tri(Knot,Knot+Y*.64,Knot-Up*17,Split);
        for(double Z:{48.,230.}){
            V Pin=Plank+Up*Z;
            Wood.Rod(Pin,Pin-V(.63,0,0),1.05,.89,Dye(0x533728),8);
        }
    }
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
    // Preserve the original paddock, trail clearances and closed latch.
    Point Center(942,-1210);
    Map.Block(Center,647,720);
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
    Boards.Box(Base+V(0,0,151),{633,709,431},Shadow);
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
            Boards.Box(Base+V(EndX,YY,(H+46)*.5),{G.FRandRange(9,14),23.5,H-46},Plank());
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

    // Twin leaves, strap hinges, treenails, slide bolt and a wrought pull ring.
    Boards.Box(Base+V(-330,0,132),{13,299,312},Shadow);
    Beam({-346,-189,288},{-346,189,288},26,25);
    for(int S:{-1,1}){
        Beam({-346,S*152.,-12},{-346,S*152.,291},24,22);
        for(int I=0;I<7;++I){
            double H=G.FRandRange(269,276);
            Boards.Box(Base+V(-341,S*(11.+I*20),H*.5),{10,19.4,H},Plank());
        }
        Beam({-350,S*126.,34},{-350,S*10.,244},12,16);
        Beam({-350,S*11.,8},{-350,S*11.,267},11,11);
        for(double Z:{36.,241.}){
            Beam({-350,S*136.,Z},{-350,S*9.,Z},14,17);
            Boards.Box(Base+V(-360,S*107.,Z),{4,104,8},Iron);
            Boards.Rod(Base+V(-360,S*149.,Z-13),Base+V(-360,S*149.,Z+13),4,4,Iron);
            for(int K=0;K<4;++K)Boards.Egg(Base+V(-363,S*(65.+27*K),Z),V(1.86),Iron,8,5);
        }
    }
    Boards.Box(Base+V(-361,0,139),{7,82,7},Iron);
    for(double YPos:{-28.,28.})Boards.Box(Base+V(-362,YPos,139),{11,6,21},Iron);
    for(int I=0;I<20;++I){
        auto Ring=[&](int K){double A=K*UE_PI/10;return Base+V(-368,21+8*FMath::Cos(A),129+8*FMath::Sin(A));};
        Boards.Rod(Ring(I),Ring(I+1),1.3,1.3,Iron,6);
    }
    FRandomStream Wear(Map.Seed+8719);
    BarnWear(Boards,Hay,Base,Wear);
    HayTools(Boards,Hay,Base,Wear);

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
