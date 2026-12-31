#include "Evening.h"
#include "Woodwork.h"
#include "MedievalExterior.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace KilnWorkshop
{
// Local origin at the middle of the front sill. +Y looks out across the yard.
const V Sill=AWalker::PotterYard()+V(10,-290,0);
const V Kiln(-455,182,0);
const V Up(0,0,1),Across(1,0,0),Front(0,1,0);
const Color Iron=Surface(Dye(0x37302b),.84f);
const Color Soot=Surface(Dye(0x231915),.8f);
const Color Lime=Surface(Dye(0xe2c69b),.4f);
const Color Slip=Surface(Dye(0xf4dcab),.8f);

struct PotteryYard
{
    FRandomStream Rand;
    Clay House,Light;
    explicit PotteryYard(int Seed):Rand(Seed){House.Joinery=true;}

    void Beam(V A,V B,double W=18,double H=18)
    {
        Hew(House,Rand,A,B,W,H,Dye(0x63412b,Rand.FRandRange(.74,1.19)));
    }

    void Roof(V Peak,V Along,V Fall,int Count,int Rows)
    {
        V A=Peak-Along*Count*12,B=Peak+Along*Count*12;
        House.Quad(A,B,B+Fall*Rows,A+Fall*Rows,Lumber(Dye(0x402c22),Along));
        const int First=House.Colors.Num();
        Tiling(House,Rand,A+Along*6+Up*5+Fall*.43,Along,Fall,Count,Rows,24);
        // Blue-green glazed tiles, leaving the red roof as the landmark for home.
        for(int I=First;I<House.Colors.Num();++I){
            Color& C=House.Colors[I];
            C.R*=.21f; C.G*=1.84f; C.B*=3.22f;
        }
    }

    // Overlapping half-round pantiles. The lower half beds into the verge
    // timber. Leave a raised socket on the downhill end of each tile.
    void Coping(V Start,V End,int Count,double Radius)
    {
        const V Step=(End-Start)/Count,Dir=Step.GetSafeNormal();
        for(int I=0;I<Count;++I){
            const V A=Start+Step*I,B=A+Step;
            const uint32 Hue=I%7==2?0x668376:I%3?0x356062:0x477670;
            House.Rod(A-Dir,B,Radius*.91,Radius,Surface(Dye(Hue),.6f),10);
            House.Rod(B-Dir*4,B+Dir,Radius+.7,Radius+1.4,Surface(Dye(0x294948),.6f),10);
        }
    }

    // A thrown, lidded ridge ornament in the same slip and glaze as the ware below.
    void Finial(V P)
    {
        const Color Glaze=Surface(Dye(0x276964),.8f);
        House.Rod(P,P+Up*13,17,13,Glaze,12);
        House.Rod(P+Up*13,P+Up*32,12,20,Glaze,12);
        House.Rod(P+Up*32,P+Up*36,20,19,Slip,12);
        House.Rod(P+Up*36,P+Up*49,19,9,Glaze,12);
        House.Rod(P+Up*49,P+Up*54,11,12,Slip,12);
        House.Rod(P+Up*54,P+Up*65,13,3,Glaze,12);
    }

    void Window(V Center,V Right,V Out)
    {
        // Thick, uneven glass. Light falls off at the top and under the sill.
        for(int I=-3;I<3;++I)for(int J=-2;J<2;++J){
            V A=Center+Right*(18*I)+Up*(27*J),B=A+Right*18;
            Light.Quad(A,B,B+Up*27,A+Up*27,
                Dye(J<0?0xffbc63:0xf6a24f,Rand.FRandRange(.68,1.25)));
        }
        for(int I=-3;I<=3;++I){
            V P=Center+Right*(18*I)+Out*2;
            if(I%3)House.Rod(P-Up*54,P+Up*54,1.1,1.1,Iron,6);
            else Beam(P-Up*54,P+Up*54,9,9);
        }
        for(int J=-1;J<=1;++J){
            V P=Center+Up*(27*J)+Out*2;
            House.Rod(P-Right*54,P+Right*54,1.1,1.1,Iron,6);
        }
        for(double S:{-1.,1.}){
            V P=Center+Up*(S*55)+Out*2;
            Beam(P-Right*67,P+Right*67,16,10);
            for(int I=0;I<3;++I){
                V B=Center+Right*S*(65+11*I);
                EasedBoard(House,B,Up*49,Right*5.5,7,Dye(0x376566,Rand.FRandRange(.76,1.16)));
            }
            for(double Z:{-31.,31.}){
                V B=Center+Right*S*75+Out*4+Up*Z;
                House.Rod(B-Right*17,B+Right*17,2,2,Iron,6);
                House.Egg(B+Right*S*9+Out*2,V(1.7),Slip,7,4);
            }
        }
    }

    void Frame()
    {
        House.Box({0,-341,155},{1170,652,346},Lime);
        for(double S:{-1.,1.}){
            double Y=-341+S*326,X=585*S;
            Rubble(House,Rand,{X,-674,-10},Front,Up,Across*S,667,82,4);
            // Solid plaster gable ends and weathered wall plates.
            House.Tri({X,-667,328},{X,-15,328},{X,-341,553},Lime);
            Beam({X,-677,315},{X,-4,315},24,23);
            Beam({X,-341,313},{X,-341,555});
            for(double T:{-1.,1.}){
                Beam({X,-341,552},{X,-341+T*342,314});
                Beam({X,-341+T*180,321},{X,-341,450},14,14);
                Beam({X,-341+T*320,-8},{X,-341+T*320,320},24,24);
            }
            Window({X+S*5,-341,163},Front,Across*S);
            Beam({-600,Y,67},{600,Y,67},17,14);
            Beam({-620,Y,300},{620,Y,300},27,23);
            for(double Post:{-572.,-255.,-108.,87.,278.,567.}){
                Beam({Post,Y,62},{Post,Y,304},21,22);
                if(Post<540)Beam({Post,Y,211},{Post+85,Y,296},14,14);
            }
            // Exposed rafter tails under a broad sweep of tiled eaves.
            Roof({0,-341,554},Across,{0,S*20,-14},52,20);
            Beam({-626,-341+S*393,266},{626,-341+S*393,266},20,20);
            for(int J=-8;J<=8;++J)
                Beam({75.*J,-341+S*311,324},{75.*J,-341+S*406,257},13,16);
            for(double Edge:{-620.,620.}){
                Beam({Edge,-341,554},{Edge,-341+S*406,270},19,21);
                Coping({Edge,-341,565},{Edge,-341+S*408,279},13,13);
            }
        }
        Coping({-635,-341,563},{635,-341,563},32,17);
        for(double X:{-615.,615.})Finial({X,-341,569});
        Rubble(House,Rand,{-595,-666,-10},Across,Up,-Front,1190,82,4);
        Rubble(House,Rand,{-595,-15,-10},Across,Up,Front,343,82,4);
        Rubble(House,Rand,{-112,-15,-10},Across,Up,Front,707,82,4);
        Window({182,-8,159},Across,Front);
        Window({-365,-672,159},Across,-Front);
        Window({395,-672,159},Across,-Front);

        // A pair of closed, plank workshop doors with riveted strap hinges.
        House.Box({-182,-7,112},{145,10,230},Soot);
        Beam({-268,-5,224},{-96,-5,224},20,18);
        for(double S:{-1.,1.}){
            const double Jamb=-182+S*68;
            Beam({Jamb,-6,-4},{Jamb,-6,226},17,18);
            for(int I=0;I<4;++I)
                EasedBoard(House,{-182+S*(7.5+I*15),-1,109},Up*106,Across*7.4,6,
                           Dye(0x855737,Rand.FRandRange(.7,1.22)));
            for(double Z:{44.,181.})
                MedievalExterior::Strap(House,{Jamb-S*6,2,Z},Front,Across*(-S),55,13);
            House.Box({-182+S*9,3,106},{8,2,18},Iron);
            House.Egg({-182+S*9,6,106},{3,3,4},Surface(Dye(0xc59b55),.8f));
        }
    }

    void Repairs()
    {
        // A firebrick lining on the kiln side, toothed into the lime next
        // to the jamb. Keep both the old frame and its footing visible.
        FRandomStream Wear(712);
        for(int J=0;J<14;++J){
            const double Z=80+J*15;
            const double End=J<7?-269:J<10?-302:-354;
            double X=-561;
            while(X<End){
                double Span=Wear.FRandRange(28,38);
                if(X==-561 && J%2)Span=17;
                if(End-X-Span<16)Span=End-X;
                const double Depth=Wear.FRandRange(6,10);
                const uint32 Hue=J>10?0x804c38:J%4?0xb46748:0x9f5031;
                House.Box({X+Span*.5,-16+Depth*.5,Z},{Span-1.25,Depth,13.7},
                          Surface(Dye(Hue,Wear.FRandRange(.73,1.18)),.4f));
                X+=Span;
            }
        }
        // Dressed replacement stones over the rough lower courses.
        for(double Start:{-586.,-110.}){
            const int Count=Start<-500?6:7;
            for(int I=0;I<Count;++I){
                const V P(Start+27+54*I,-6,68);
                House.Box(P,{52.6,23,15},Surface(Dye(I==2?0xb69874:0x887864,
                          Wear.FRandRange(.71,1.14)),.5f));
            }
        }
        MedievalExterior::Lime(House,{-23,-15,122},Front,139,71,Lime,338);
        MedievalExterior::Lime(House,{-308,-15,252},Front,60,48,Lime,339);
        MedievalExterior::Lime(House,{-585,-163,145},-Across,133,117,Lime,340);
        MedievalExterior::Lime(House,{585,-505,115},Across,102,65,Lime,341);

        // Scalloped drip course below the exposed run of green roof.
        // Omit the drying bay where the cross gable covers this eave.
        for(int I=0;I<32;++I){
            const V P(-603+24.*I,62,278);
            const Color Glaze=Surface(Dye(I%5?0x457374:0x667d6c,Wear.FRandRange(.72,1.12)),.6f);
            House.Box(P,{23.2,14,14},Glaze);
            House.Rod(P-Front*7-Up*5,P+Front*8-Up*5,10,11,Glaze,10);
        }

        // Knee braces carry the eave out over the doors. The rack already
        // has two uprights, so only the exposed bays need a bracket.
        for(double X:{-572.,-255.,-108.,87.}){
            Hew(House,Wear,{X,-9,208},{X,50,265},16,18,Dye(0x593525));
            Hew(House,Wear,{X,-16,265},{X,64,265},19,19,Dye(0x71482f));
            MedievalExterior::Peg(House,{X,64,265},Front,3.1);
        }
    }

    void Loft()
    {
        // Cross gable over the drying bay, with a wheel of amber glass.
        const V Peak(383,0,501);
        House.Tri({174,23,292},{592,23,292},Peak+Front*23,Lime);
        for(double S:{-1.,1.}){
            V Fall(S*21,0,-21);
            Roof(Peak-Front*96,Front,Fall,16,10);
            Beam(Peak+Front*94,Peak+Front*94+Fall*10,21,22);
            Beam(Peak+Front*28,Peak+Front*28+Fall*10,18,20);
            Beam({383+S*66,27,298},{383+S*66,27,433},14,15);
            Beam({383+S*170,28,292},{383+S*74,28,391},13,13);
            Coping(Peak+Front*96+Up*11,Peak+Front*96+Up*11+Fall*10,9,15);
            // Tie the projecting verge back to the wall at both springers.
            const double X=383+S*174;
            EasedBoard(House,{X,57,293},Front*57,Up*13,23,Dye(0x68412b));
            EasedBoard(House,{X,58,315},Front*41,Up*10,19,Dye(0x563420));
            MedievalExterior::Peg(House,{X,114,293},Front,3.4);
            House.Box({383+S*109,39,291},{90,6,12},Iron);
            MedievalExterior::Strap(House,{383+S*66,42,291},Front,Across*S,87,14);
        }
        Beam({155,29,291},{609,29,291},22,24);
        Beam({383,96,509},{383,-268,509},23,21);
        Coping({383,-288,516},{383,113,516},11,17);
        Finial({383,85,524});
        Beam({383,29,419},{383,29,492},17,18);
        V P(383,26,369);
        Light.Rod(P,P+Front*3,48,48,Dye(0xffb555,1.25),32);
        auto Rim=[&](int I){double A=I*UE_PI/16;return P+Front*6+V(FMath::Cos(A),0,FMath::Sin(A))*48;};
        for(int I=0;I<32;++I){
            House.Rod(Rim(I),Rim(I+1),5.6,5.6,Dye(0x60361e),8);
            if(I%4==0)House.Rod(P+Front*6,Rim(I),2,2,Iron);
        }
        House.Rod(P+Front*4,P+Front*11,11,9,Iron,16);
    }

    void Furnace()
    {
        // Draw the bottle kiln in courses. Keep roughly the same brick length
        // as the chamber narrows into the flue, with the joints staggered.
        const double Radii[]={119,121,122,122,122,122,122,122,122,122,
                              121,119,116,111,104,96,87,78,69,61,54,
                              48,44,41,39,38,37,36,35,34,34,34,35,39};
        for(int J=0;J<UE_ARRAY_COUNT(Radii)-1;++J){
            V A=Kiln+Up*(J*15-5),B=A+Up*15;
            double R=Radii[J],T=Radii[J+1];
            int N=FMath::Max(10,FMath::RoundToInt(R*.22));
            House.Rod(A,B,R-3,T-3,Surface(Dye(0x594135),.4f),N*2);
            for(int I=0;I<N;++I){
                double Angle=2*UE_PI*(I+.5*(J%2))/N;
                double Half=UE_PI/N-.6/R;
                V L(FMath::Cos(Angle-Half),FMath::Sin(Angle-Half),0);
                V M(FMath::Cos(Angle+Half),FMath::Sin(Angle+Half),0);
                double Wear=Rand.FRandRange(-.6,1.3);
                V P=A+L*(R+Wear)+Up*.5,Q=A+M*(R+Wear)+Up*.5;
                V U=B+L*(T+Wear)-Up*.5,W=B+M*(T+Wear)-Up*.5;
                // Smoke leaving the firebox fans out up the shoulder. Keep
                // the hot brick dry even where the roof tiles gather moss.
                const double Drift=Angle-UE_PI*.5+.018*(J-8);
                const double Plume=Ease(.79,.99,FMath::Cos(Drift))*Ease(5,8,J)*Ease(19,8,J);
                const double Flue=Ease(22,31,J)*(.74+.16*FMath::Sin(3*Angle));
                Color Fired=Dye(J%6?0xae5e3e:0x9b5434,Rand.FRandRange(.64,1.21));
                Color Brick=Surface(FMath::Lerp(Fired,Soot,float(.81*Plume+Flue)),.4f);
                House.Quad(P,Q,W,U,Brick);
                House.Quad(P,U,U-L*7,P-L*7,Brick);
                House.Quad(Q,Q-M*7,W-M*7,W,Brick);
                House.Quad(U,W,W-M*7,U-L*7,Brick);
                House.Quad(P,P-L*7,Q-M*7,Q,Brick);
            }
        }
        for(int J:{2,8,12,22,31}){
            V A=Kiln+Up*(J*15-5);
            double R=Radii[J]+3;
            House.Rod(A-Up*3,A+Up*3,R+1,R,Iron,40);
            for(int I=0;I<8;++I){
                V Out=FRotator(0,I*45.,0).Vector();
                House.Rod(A+Out*(R-1),A+Out*(R+3),1.8,1.8,Iron,6);
            }
        }
        // Oversailing, smoke-darkened courses protect the flue. Alternate
        // header joints and leave the mouth at its original smoke height.
        for(int J=0;J<3;++J){
            const V Base=Kiln+Up*(448+14*J);
            const double R=40+6*J;
            House.Rod(Base,Base+Up*14,R-4,R-4,Soot,24);
            for(int I=0;I<12;++I){
                const double Yaw=I*30.+(J%2)*15.;
                const FRotator Turn(0,Yaw,0);
                const Color Brick=Surface(Dye(J==2?0x503934:I%3?0x854934:0xa46242),.4f);
                House.Box(Base+Up*7+Turn.Vector()*(R-6),{12,R*.51,12.8},Brick,Turn);
            }
        }
        V Top=Kiln+Up*490;
        House.Rod(Top,Top+Up*11,53,54,Surface(Dye(0x483730),.4f),24);
        House.Rod(Top+Up*11,Top+Up*12,33,33,Soot,24);

        // Projecting stone firebox with a ring of wedge bricks over the coals.
        const V Mouth=Kiln+Front*151+Up*62;
        House.Box(Mouth-V(0,27,9),{128,54,116},Surface(Dye(0x694437),.4f));
        House.Box(Mouth+V(0,1,-20),{75,3,47},Soot);
        House.Rod(Mouth,Mouth+Front*3,37,37,Soot,24);
        for(double S:{-1.,1.})for(int I=0;I<3;++I)
            House.Box(Mouth+V(S*50,0,-10-I*20.),{24,23,19},Surface(Dye(0x8e624e,Rand.FRandRange(.72,1.2)),.4f));
        for(int I=0;I<11;++I){
            double A=(I+.5)*UE_PI/11;
            V Normal(FMath::Cos(A),0,FMath::Sin(A));
            V Tangent(-Normal.Z,0,Normal.X);
            V U=Mouth+Normal*37+Front*11,W=Mouth+Normal*62+Front*11;
            Color Brick=Surface(Dye(I==5?0xd39b62:0xb3754e,Rand.FRandRange(.68,1.08)),.4f);
            // Uneven scorched arris under each wedge, deepest over the grate.
            const double Burn=3.+7.*Normal.Z+(I%3);
            const V Edge=U+Normal*Burn;
            const V Half=Tangent*(5.+.14*Burn);
            const Color Scorch=Surface(FMath::Lerp(Brick,Soot,.83f),.4f);
            House.Quad(U-Tangent*5,U+Tangent*5,Edge+Half,Edge-Half,Scorch);
            House.Quad(Edge-Half,Edge+Half,W+Tangent*8.5,W-Tangent*8.5,Brick);
            House.Quad(U-Tangent*5,U-Front*24-Tangent*5,U-Front*24+Tangent*5,U+Tangent*5,Soot);
            House.Quad(W-Tangent*8.5,W+Tangent*8.5,W+Tangent*8.5-Front*24,W-Tangent*8.5-Front*24,Brick);
        }
        House.Box(Mouth+V(0,4,-51),{143,42,17},Surface(Dye(0x644e45),.4f));
        // Ash gets pulled forwards under the rake. Leave the coals exposed.
        for(int I=-3;I<=3;++I){
            V P=Mouth+V(9.*I,5,-42.35);
            House.Tri(P-Across*3,P+Across*3,P+Front*(14+I%4)+Across*2,
                      Surface(Dye(I%2?0xb29c85:0x8d7866),.4f));
        }
        for(int I=0;I<48;++I){
            V P=Mouth+V(Rand.FRandRange(-30,30),Rand.FRandRange(6,12),Rand.FRandRange(-39,-25));
            if(I%3)Light.Egg(P,{5,3,3},Dye(I%4?0xff6824:0xffac38,2.7),7,4);
            else House.Egg(P+Front*2,{6,4,4},Soot,7,4);
        }
        for(int I=-3;I<=3;++I){
            V P=Mouth+V(10.*I,15,-41);
            House.Rod(P,P+Up*33,1.4,1.4,Iron);
        }
        House.Box(Mouth+V(0,15,-9),{76,4,4},Iron);

        // Cut ends and bark on short billets tucked beside the kiln.
        for(int J=0;J<6;++J)for(int I=0;I<6-J;++I){
            V A(-684+I*16.+J*8,139,7+J*13.7),B=A+Front*Rand.FRandRange(87,109);
            House.Rod(A,B,8.1,7.8,Dye(0x53311e,Rand.FRandRange(.62,1.21)),9);
            House.Rod(B,B+Front,6.9,6.9,Surface(Dye(0xbd834d,Rand.FRandRange(.68,1.24)),.8f),9);
            House.Rod(B+Front,B+Front*1.2,3,3,Surface(Dye(0x966137),.8f),7);
        }
    }

    // Turn the wall, lip and inner surface as one profile. A trailing line
    // of pale slip undulates around the shoulder of each glazed pitcher.
    enum class Form { Pitcher, Bowl, DryingBowl };
    void Ware(V P,double R,double H,uint32 Hue,Form Shape)
    {
        const bool Pitcher=Shape==Form::Pitcher,Raw=Shape==Form::DryingBowl;
        const Point Jug[]={{.54,0},{.6,.05},{.58,.1},{.9,.25},{1,.45},{.98,.52},
                           {.95,.59},{.83,.68},{.44,.8},{.4,.92},{.49,.97},{.49,1},
                           {.34,1},{.29,.91},{.35,.79},{.6,.68}};
        const Point Bowl[]={{.48,0},{.52,.12},{.48,.19},{.81,.55},{1,.95},{1,1},
                            {.89,1},{.87,.93},{.73,.59},{.46,.3}};
        const Point* Profile=Pitcher?Jug:Bowl;
        int N=Pitcher?UE_ARRAY_COUNT(Jug):UE_ARRAY_COUNT(Bowl);
        const Color Glaze=Surface(Dye(Hue),Raw?.4f:.8f);
        const double Phase=P.X*.12;
        auto At=[&](int K,int I){
            double A=2*UE_PI*I/32;
            double Lift=Pitcher&&(K==5||K==6)?.023*FMath::Sin(6*A+Phase):0;
            const double Radius=R*Profile[K].X*(1.+.012*FMath::Cos(3*A+Phase));
            return P+V(FMath::Cos(A)*Radius,FMath::Sin(A)*Radius,H*(Profile[K].Y+Lift));
        };
        for(int K=1;K<N;++K){
            const bool Band=Pitcher?(K==6||K==11):K==5&&!Raw;
            // Leave the foot bare where it rested on the kiln shelf.
            const Color Body=K<=2?Surface(Dye(0x995538),.4f):Band?Slip:Glaze;
            for(int I=0;I<32;++I){
                const float Heat=1.f+.14f*FMath::Sin(float(2*UE_PI*I/32+Phase));
                House.Quad(At(K-1,I),At(K-1,I+1),At(K,I+1),At(K,I),Surface(Body*Heat,Body.A));
            }
        }
        for(int I=0;I<32;++I)
            House.Tri(P+Up*(H*Profile[N-1].Y),At(N-1,I),At(N-1,I+1),Pitcher?Soot:Glaze);
        if(!Pitcher)return;
        // Repeat the borrowed crock's small diamond motif below the slip.
        for(int I=0;I<16;++I){
            double A=I*UE_PI/8;
            V Out(FMath::Cos(A),FMath::Sin(A),0),Side=(Up^Out)*(R*.105);
            V C=P+Out*(R*.973)+Up*(H*.39);
            House.Quad(C-Side,C-Up*(H*.05)-Out*(R*.025),C+Side,C+Up*(H*.05)+Out*(R*.025),Slip);
        }
        V Prev=P+V(R*.4,0,H*.86);
        for(int J=1;J<=12;++J){
            double A=J*UE_PI/12;
            V Next=P+V(R*(.68-.29*FMath::Cos(A)+.66*FMath::Sin(A)),0,H*(.65+.21*FMath::Cos(A)));
            House.Rod(Prev,Next,R*.092,R*.092,Glaze);
            Prev=Next;
        }
    }

    // Nail glaze trials to the lintel over their matching jugs. The bare
    // strip at the top shows the colour of the body after firing.
    void TestTile(V Nail,uint32 Hue,double Dip)
    {
        House.Box(Nail-Up*10,{14,3,29},Surface(Dye(0xb7623e),.4f));
        House.Rod(Nail-Front*6,Nail+Front*2.5,1.3,1.5,Iron,7);
        const V Edge=Nail+Front*1.6-Up*Dip,Bottom=Nail+Front*1.6-Up*24;
        const V Half=Across*6.9;
        const V Left=Bottom-Half+Up,Right=Bottom+Half+Up*3;
        House.Quad(Edge-Half,Edge+Half-Up*2,Right,Left,Surface(Dye(Hue),.8f));
        House.Quad(Left,Right,Bottom+Half,Bottom-Half,Surface(Dye(Hue,.54f),.8f));
    }

    void DryingRack()
    {
        // Open-backed shelves under the loft. A few newly thrown, unglazed
        // bowls wait together on the lowest board.
        constexpr uint32 Teal=0x327a78,Honey=0xd18b35,Blue=0x3d566f,Red=0xbb6541;
        Beam({292,87,276},{577,87,276},17,20);
        TestTile({369,98,276},Teal,4);
        TestTile({434,98,276},Blue,7);
        TestTile({501,98,276},Honey,5);
        for(double X:{315.,557.}){
            Beam({X,87,-4},{X,87,270},14,16);
            Beam({X,87,211},{X,7,287},12,13);
            Beam({X,87,266},{X,-6,266},16,17);
        }
        // A lighter splint pins the split upright to the replacement shelf.
        EasedBoard(House,{315,96,74},Up*43,Across*6,5,Dye(0xae8051));
        for(double Z:{39.,82.,109.})
            MedievalExterior::Peg(House,{315,98.5,Z},Front,1.65);
        for(double Z:{38.,104.,169.}){
            for(int J=0;J<3;++J)
                EasedBoard(House,{436,17+J*24.,Z-3},Across*142,Front*11.9,6,
                           Dye(Z==104&&J==2?0xb18456:0x855d3e));
            for(double X:{315.,557.}){
                Beam({X,83,Z-11},{X,-4,Z-11},11,10);
                House.Rod({X,94,Z-11},{X,97,Z-11},2.1,1.8,Iron);
            }
        }
        for(int I=0;I<5;++I){
            const V Foot(347+I*44.,42+I%3*3.,38);
            const double Radius=18+(I%3-1)*1.25;
            Ware(Foot,Radius,16,Red,Form::DryingBowl);
            if(I!=3)Ware(Foot+Up*7,Radius,16,I%2?0xc47c55:0xac5d3b,Form::DryingBowl);
        }
        Ware({354,44,104},20,49,Honey,Form::Pitcher);
        Ware({412,51,104},17,38,Teal,Form::Pitcher);
        Ware({470,48,104},24,22,Blue,Form::Bowl);
        Ware({521,48,104},15,31,Honey,Form::Pitcher);
        Ware({364,54,169},26,65,Teal,Form::Pitcher);
        Ware({436,46,169},20,42,Blue,Form::Pitcher);
        Ware({501,45,169},24,52,Honey,Form::Pitcher);
        Ware({350,143,0},40,87,Teal,Form::Pitcher);
        Ware({452,153,0},31,68,Honey,Form::Pitcher);
        Ware({530,129,0},23,32,Red,Form::Bowl);
        // A crock of long dipping brushes, with copper ferrules.
        for(int I=0;I<9;++I){
            V A(530,129,15),B=A+V(Rand.FRandRange(-28,28),Rand.FRandRange(-21,21),Rand.FRandRange(44,74));
            V D=(B-A).GetSafeNormal();
            House.Rod(A,B,1.1,1.4,Dye(0x945a2b));
            House.Rod(B-D*4,B,1.8,2,Surface(Dye(0xb47b47),.84f));
            House.Rod(B,B+D*9,2.4,.52,I%2?Slip:Soot);
        }
    }
};
}

void AWalker::KilnHouse()
{
    using namespace KilnWorkshop;
    PotteryYard Yard(Map.Seed+338);
    Yard.Frame();
    Yard.Repairs();
    Yard.Loft();
    Yard.Furnace();
    Yard.DryingRack();
    auto* Root=Land->GetOwner();
    Yard.House.Mount(Root,Grain,Land)->SetRelativeLocation(Sill);
    Yard.Light.Mount(Root,Glow,Land,false)->SetRelativeLocation(Sill);
    auto* Coals=NewObject<UPointLightComponent>(Root);
    Coals->SetupAttachment(Land);
    Coals->SetRelativeLocation(Sill+Kiln+V(0,192,42));
    Coals->SetAttenuationRadius(174);
    Coals->SetLightColor(Dye(0xff903c));
    Coals->SetIntensity(460);
    Coals->SetCastShadows(false);
    Coals->RegisterComponent();

    Map.Block(XY(Sill)+Point(0,-340),1200,680);
    Map.Block(XY(Sill)+Point(436,51),284,102);
    Map.Block(XY(Sill)+Point(417,140),210,86);
    Map.Block(XY(Sill)+Point(530,128),46,46);
    Map.Block(XY(Sill)+Point(-644,193),98,110);
    Map.Block(XY(Sill+Kiln)+Point(0,131),136,88);
    // Fit the curved wall closely enough to walk around the shoulders.
    for(int I=-3;I<=3;++I){
        double Width=2*FMath::Sqrt(Sq(124)-Sq(35.*I));
        Map.Block(XY(Sill+Kiln)+Point(0,35.*I),Width,35);
    }
}
