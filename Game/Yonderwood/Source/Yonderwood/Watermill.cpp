#include "Evening.h"
#include "Woodwork.h"
#include "MedievalExterior.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace MillBuildings
{
// Origin at the mill's front left corner. The house shares its west wall.
const V Corner(-4930,1300,-365);
const V East(1,0,0),Front(0,-1,0),Up(0,0,1);
const Color Lime=Surface(Dye(0xe5cea4),.4f);
const Color Iron=Surface(Dye(0x362e28),.82f);
const Color Shadow=Surface(Dye(0x211d19),.8f);
const Color Stone=Surface(Dye(0xb4a084),.5f);
const Color Straw=Surface(Dye(0xe3ac4e),.8f);

struct Mill
{
    FRandomStream Rand;
    Clay Walls,Glass;
    explicit Mill(int Seed):Rand(Seed){Walls.Joinery=true;}

    void Timber(V A,V B,double W=18,double H=18)
    {
        Hew(Walls,Rand,A,B,W,H,Dye(0x67412b,Rand.FRandRange(.77,1.12)));
    }

    // Follow the actual arrises and recessed joints. The spray reaches higher
    // on the race side, falling away to a low tide mark around the house.
    void Watermark(int First)
    {
        for(int I=First;I<Walls.Points.Num();++I){
            const V P=Walls.Points[I];
            const double Exposure=FMath::Clamp((P.X-555.)/430.,0.,1.);
            const double Line=37+71*Exposure+6*FMath::Sin(.049*P.X+.034*P.Y)
                             +4*FMath::Sin(.087*P.X-.076*P.Y);
            const float Wet=FMath::Clamp((Line+13-P.Z)/31.,0.,1.);
            Color& C=Walls.Colors[I];
            C.R*=1-.72f*Wet;
            C.G*=1-.47f*Wet;
            C.B*=1-.39f*Wet;
        }
    }

    // Overhanging slate with dark soffits, overlapping ridge caps and exposed tails.
    void Roof(V Peak,V Along,V Fall,int Tiles,int Courses)
    {
        const V Span=Along*(Tiles*12.);
        Timber(Peak-Span,Peak+Span,22,24);
        for(double Side:{-1.,1.}){
            V Step(Fall.X*Side,Fall.Y*Side,Fall.Z);
            V A=Peak-Span,B=Peak+Span,Eave=Step*Courses;
            Walls.Quad(A,B,B+Eave,A+Eave,Lumber(Dye(0x493324),Along));
            const int First=Walls.Colors.Num();
            Tiling(Walls,Rand,A+Along*6+Up*5+Step*.46,Along,Step,Tiles,Courses,24);
            // Cool grey-blue slates leave the warm red roof as the way home.
            for(int I=First;I<Walls.Colors.Num();++I){
                Color& Slate=Walls.Colors[I];
                Slate.R*=.39f; Slate.G*=1.92f; Slate.B*=4.8f;
            }
            Timber(A,A+Eave,23,22);
            Timber(B,B+Eave,23,22);
            Timber(A+Eave-Up*8,B+Eave-Up*8,22,16);
            // A weathered verge with a narrow drip and pegged end joints.
            const V Down=Step.GetSafeNormal();
            const V Rise=(Up-Down*Down.Z).GetSafeNormal();
            for(double End:{-1.,1.}){
                const V Out=Along*End;
                const V Ridge=Peak+Span*End+Out*13-Up*3;
                const V Mid=Ridge+Eave*.5+Down*5;
                const V Half=Eave*.5-Down*5;
                if(Side>0)
                    EasedBoard(Walls,Ridge-Up*4+Out*5,Up*14,(Up^Along)*16,16,Dye(0x67432c));
                EasedBoard(Walls,Mid,Half,Rise*13,12,Dye(0x805436));
                EasedBoard(Walls,Mid+Out*8-Rise*8,Half,Rise*2.8,6,Dye(0xab8053));
                for(double T:{-.43,0.,.43})
                    MedievalExterior::Peg(Walls,Mid+Eave*T+Out*6+Rise*3,Out,2.7);
            }
            for(int J=1;J<Tiles;J+=3){
                V Tail=A+Along*(J*24)+Eave-Up*11;
                Timber(Tail-Step*4,Tail+Step*.5,12,14);
            }
        }
        for(int I=0;I<Tiles;I+=2){
            V A=Peak-Span+Along*(I*24)+Up*9;
            Walls.Rod(A,A+Along*49,15,12,Surface(Dye(0x536273),.6f),12);
        }
    }

    void Window(V P,V Across,V Out,bool Shutters=false)
    {
        Walls.Box(P-Out*11,Across.GetAbs()*114+Out.GetAbs()*21+Up*114,Shadow);
        for(int I=-3;I<3;++I)for(int J=-2;J<2;++J){
            V A=P+Across*(18*I)+Up*(27*J),B=A+Across*18;
            Glass.Quad(A,B,B+Up*27,A+Up*27,
                Dye(J<0?0xffbd66:0xf29c4c,Rand.FRandRange(.69,1.14)));
        }
        for(int I=-3;I<=3;++I){
            V Bar=P+Across*(I*18)+Out*2;
            if(I%3)Walls.Rod(Bar-Up*54,Bar+Up*54,1.3,1.3,Iron,6);
            else Timber(Bar-Up*55,Bar+Up*55,10,10);
        }
        for(int I=-1;I<=1;++I){
            V Bar=P+Up*(27*I)+Out*2;
            Walls.Rod(Bar-Across*54,Bar+Across*54,1.3,1.3,Iron,6);
        }
        // The bottom of each stile takes the rain. Splice in a short
        // length of bare oak on the exposed casements.
        const bool Repaired=P.X>700 || (Shutters&&P.X<-500);
        for(double S:{-1.,1.}){
            V Edge=P+Up*(S*57);
            Timber(Edge-Across*67,Edge+Across*67,17,12);
            const V Face=P+Across*S*55+Out*8;
            if(Repaired&&S>0){
                EasedBoard(Walls,Face+Up*15,Up*37,Across*5.5,8,Dye(0x71513a));
                EasedBoard(Walls,Face-Up*37.4,Up*14.4,Across*5.5,8,Dye(0xab7850));
            }else EasedBoard(Walls,Face,Up*52,Across*5.5,8,Dye(0x765137));
            for(double H:{-44.,44.})
                MedievalExterior::Peg(Walls,Face+Out*4+Up*H,Out,1.7);
            if(!Shutters)continue;
            for(int I=0;I<4;++I){
                V Board=P+Across*S*(66+12*I);
                const uint32 Paint=(I==2&&S>0&&Repaired)?0x9a8051:0x657b53;
                EasedBoard(Walls,Board,Up*52,Across*5.95,6,Dye(Paint,Rand.FRandRange(.7,1.1)));
            }
            for(double Z:{-34.,34.})
                MedievalExterior::Strap(Walls,P+Across*S*60+Up*Z+Out*3,Out,Across*S,44,7);
        }
        if(P.Z>300||Shutters){
            EasedBoard(Walls,P+Up*63+Out*8,Across*71,Out*15,6,Dye(0x886545));
            EasedBoard(Walls,P-Up*58+Out*12,Across*68,Out*9,8,Dye(0x99724d));
        }
    }

    void Door(V Sill,double H,bool Double)
    {
        double Half=Double?96:48;
        V P=Sill+Up*(H*.5);
        Walls.Box(P-Front*11,{Half*2+8,22,H},Shadow);
        Timber(Sill+Up*H-East*(Half+26),Sill+Up*H+East*(Half+26),22,21);
        for(double S:{-1.,1.}){
            V Foot=Sill+East*S*(Half+7);
            Timber(Foot,Foot+Up*H,18,19);
            for(int I=0;I<(Double?6:3);++I)
                EasedBoard(Walls,P+East*S*(8+16*I),Up*(H*.5-2),East*7.9,7,
                           Dye(Double?0x784932:0x506a51,Rand.FRandRange(.76,1.23)));
            if(!Double&&S>0)continue;
            for(double Z:{.17,.8}){
                V Strap=Sill+East*S*(Half-27)+Front*5+Up*(H*Z);
                Walls.Box(Strap,{66,3,6},Iron);
                Walls.Box(Strap-East*S*32,{9,3,9},Iron,FRotator(45,0,0));
                for(int I=-2;I<=2;++I)Walls.Egg(Strap+East*(I*13)+Front*1.8,V(1.5),Iron,7,4);
            }
            V Latch=Sill+East*(Double?S*12:34)+Front*5+Up*(H*.45);
            Walls.Box(Latch,{9,3,17},Iron);
            Walls.Rod(Latch,Latch+Front*7,2,3,Iron);
            Walls.Egg(Latch+Front*8,V(3.7),Surface(Dye(0xbb874a),.8f));
        }
        Walls.Box(Sill-Up*2,{Half*2+37,39,10},Stone);
    }

    void Granary(V Center,V Out)
    {
        // Bridge the crown of the uneven stone with a continuous oak sill.
        const V Rail=Center+Out*15+Up*293;
        EasedBoard(Walls,Rail,East*517,Up*14,16,Dye(0x73482f));
        for(double S:{-1.,1.}){
            for(double X:{123.,488.})
                MedievalExterior::Peg(Walls,Rail+East*(S*X)+Out*8,Out,3);
            // A pegged brace on either side of the upper doors.
            const V Lean=East*(S*105)+Up*176;
            const V Brace=Center+East*(S*123)+Up*298+Out*10;
            EasedBoard(Walls,Brace+Lean*.5,Lean*.5,(Lean^Out).GetSafeNormal()*9,11,Dye(0x845537));
            for(double T:{.08,.92})
                MedievalExterior::Peg(Walls,Brace+Lean*T+Out*5.5,Out,2.8);
            // Stone corbels flank the loading bay, clear of the lintel.
            const V Seat=Center+East*(S*158)+Up*272;
            Walls.Box(Seat+Out*14,{45,36,16},Stone);
            Walls.Box(Seat+Out*11-Up*15,{32,27,17},Surface(Dye(0x928672),.5f));

            // Slatted air vents in the two bays beside the hoist.
            const V Vent=Center+East*(S*207)+Up*519;
            Walls.Box(Vent,{86,5,45},Shadow);
            for(double H:{-15.,-5.,5.,15.})
                EasedBoard(Walls,Vent+Out*6+Up*H,East*42,Up*5-Out*4,4,Dye(0x91633e));
            for(double Edge:{-1.,1.}){
                const V Stile=Vent+East*(Edge*44)+Out*5;
                EasedBoard(Walls,Stile,Up*27,East*4,12,Dye(0x65412d));
                MedievalExterior::Peg(Walls,Stile+Out*6+Up*18,Out,1.8);
            }
            EasedBoard(Walls,Vent+Up*24+Out*6,East*51,Out*9,7,Dye(0x76472c));
            MedievalExterior::Lime(Walls,Center+East*(S*393)+Up*339,Out,66,39,Lime,S>0?119:51);
        }
    }

    void MillHouse()
    {
        // A solid stone ground floor carries the lighter timber-framed granary.
        Walls.Box({500,390,132},{1000,780,336},Surface(Dye(0x574f45),.5f));
        Walls.Box({500,390,395},{1000,780,190},Lime);
        for(double S:{-1.,1.}){
            const double X=500+500*S,Y=390+390*S;
            const int First=Walls.Points.Num();
            Rubble(Walls,Rand,{X,0,-36},-Front,Up,East*S,780,336,14);
            Rubble(Walls,Rand,{0,Y,-36},East,Up,-Front*S,1000,336,14);
            // Alternate the long faces of the dressed corner blocks.
            for(double T:{-1.,1.})for(int J=0;J<12;++J){
                V Size(J%2?61:42,J%2?42:61,23);
                V Quoin(X-S*(Size.X*.5-17),390+T*(407-Size.Y*.5),J*24.+12);
                Walls.Box(Quoin,Size,Surface(Dye(0xa69781,Rand.FRandRange(.78,1.1)),.5f));
            }
            Watermark(First);
            EasedBoard(Walls,{X+S*15,390,293},-Front*396,Up*13,15,Dye(0x68432d));
            Granary({500,Y,0},-Front*S);
            Timber({X,-22,293},{X,802,293},27,26);
            Timber({X,-22,480},{X,802,480},26,24);
            for(double At:{8.,200.,390.,580.,772.}){
                Timber({X,At,293},{X,At,482});
                if(At<770)Timber({X,At,407},{X,At+55,479},13,14);
            }
            for(double At:{103.,484.,676.})
                if(S>0||At!=484)Window({X+S*9,At,378},-Front,East*S);

            Walls.Tri({0,Y,490},{1000,Y,490},{500,Y,790},Lime);
            for(double Z:{293.,480.})Timber({-18,Y,Z},{1018,Y,Z},26,25);
            for(double T:{-1.,1.}){
                double Outer=500+T*488,Inner=500+T*123;
                Timber({Outer,Y,292},{Outer,Y,492},22,23);
                Timber({Inner,Y,292},{Inner,Y,713},21,21);
                Timber({500,Y,789},{Outer,Y,493},22,24);
                Timber({Outer,Y,482},{Inner,Y,603},17,18);
                Timber({500+T*307,Y,478},{500+T*307,Y,603});
                Timber({Outer,Y,298},{500+T*386,Y,474});
                Timber({Inner,Y,298},{500+T*228,Y,474});
                Window({500+T*306,Y+S*8,386},East,-Front*S);
            }
            Timber({500,Y,551},{500,Y,790},21,22);
            Timber({350,Y,554},{650,Y,554},22,22);
        }
        Roof({500,390,790},-Front,{22,0,-13.2},38,25);
        // Leave quiet stone between the left window and doors behind Fergus.
        Window({130,-18,146},East,Front);
        Window({846,-18,146},East,Front);
        for(double X:{130.,846.}){
            Walls.Box({X,-16,76},{150,31,15},Stone);
            Walls.Box({X,-12,216},{152,29,20},Stone);
        }
        Window({260,798,150},East,-Front);
        Window({740,798,150},East,-Front);
        Window({1018,608,160},-Front,East);
        Door({500,-22,5},235,true);
        Door({500,-21,314},215,true);
    }

    void Hoist()
    {
        // The fall hangs over the loading doors, well above head height.
        Timber({500,14,666},{500,-187,666},27,28);
        for(double S:{-1.,1.}){
            Timber({500+S*120,-6,557},{500+S*8,-118,662},13,15);
            Walls.Box({500+S*11,-160,646},{5,16,47},Iron);
        }
        V Centre(500,-160,628);
        Walls.Rod(Centre-East*8,Centre+East*8,19,19,Dye(0x8e5d39),20);
        Walls.Rod(Centre-East*16,Centre+East*16,4,4,Iron);
        V End=Centre+Front*18-Up*273;
        Walls.Rod(Centre+Front*18,End,2,2,Straw);
        Walls.Rod(Centre+Up*18,{500,0,646},2,2,Straw);
        Walls.Rod(End,End-Up*10,3,3,Iron);
        V Prev=End-Up*10;
        for(int I=1;I<=14;++I){
            double A=I*UE_PI/8;
            V Next=End+V(-11*FMath::Sin(A),0,11*FMath::Cos(A)-21);
            Walls.Rod(Prev,Next,2.7,I==14?.6:2.7,Iron);
            Prev=Next;
        }
    }

    void Cottage()
    {
        Walls.Box({-360,360,119},{720,600,302},Lime);
        Walls.Tri({-720,60,270},{-720,360,450},{-720,660,270},Lime);
        const int Footing=Walls.Points.Num();
        Rubble(Walls,Rand,{-720,60,-29},-Front,Up,-East,600,100,5);
        Watermark(Footing);
        EasedBoard(Walls,{-734,360,71},-Front*308,Up*10,14,Dye(0x6a452d));
        Timber({-720,60,262},{-720,660,262},22,24);
        Timber({-720,360,262},{-720,360,448});
        for(double S:{-1.,1.}){
            double Y=360+S*300;
            const int First=Walls.Points.Num();
            Rubble(Walls,Rand,{-720,Y,-29},East,Up,-Front*S,720,100,5);
            Watermark(First);
            const V Out=-Front*S;
            auto Sill=[&](double A,double B){
                EasedBoard(Walls,{(A+B)*.5,Y+S*14,71},East*((B-A)*.5),Up*10,13,Dye(0x724e35));
            };
            if(S<0){
                Sill(-729,-395);
                Sill(-285,9);
            }else Sill(-729,9);
            // Short knees carry the eave above the green shutters.
            EasedBoard(Walls,{-360,Y+S*37,245},East*365,Up*6,13,Dye(0x62422d));
            for(double X:{-710.,-430.,-251.,-14.}){
                const V Head(X,Y,234);
                EasedBoard(Walls,Head+Out*19,Out*25,Up*10,18,Dye(0x775237));
                EasedBoard(Walls,Head+Out*20-Up*21,Out*17+Up*17,East*7,13,Dye(0x835839));
                MedievalExterior::Peg(Walls,Head+Out*44,Out,2.5);
            }
            Timber({-722,Y,70},{-8,Y,70},17,15);
            Timber({-722,Y,260},{-8,Y,260},22,24);
            Timber({-720,360,447},{-720,Y,263});
            Timber({-721,360,391},{-721,360+S*165,262},14,14);
            for(double X:{-710.,-430.,-251.,-14.})
                Timber({X,Y,68},{X,Y,263});
            Window({-573,Y+S*9,151},East,-Front*S,true);
            Window({-133,Y+S*9,151},East,-Front*S,true);
        }
        Window({-729,360,152},-Front,-East,true);
        Door({-340,39,5},205,false);
        Walls.Box({-340,20,1},{159,76,10},Stone);
        Roof({-380,360,450},East,{0,20,-12},32,18);
        // Twin chimney pots on a fieldstone stack.
        Walls.Box({-573,408,459},{75,64,202},Stone);
        for(double S:{-1.,1.}){
            Rubble(Walls,Rand,{-610,408+S*32,384},East,Up,-Front*S,75,176,9);
            Rubble(Walls,Rand,{-573+S*37,376,384},-Front,Up,East*S,64,176,9);
            V P(-573+S*21,408,564);
            Color ClayPot=Surface(Dye(0xac5836),.6f);
            Walls.Rod(P,P+Up*44,16,13,ClayPot,14);
            Walls.Rod(P+Up*42,P+Up*50,16,16,ClayPot,14);
            Walls.Rod(P+Up*50,P+Up*51,12,12,Shadow,14);
        }
        Walls.Box({-573,408,560},{109,102,14},Stone);

        // A sill box of marigolds beside the green door.
        Walls.Box({-573,39,86},{137,29,23},Dye(0x925435));
        Walls.Box({-573,39,98},{129,25,3},Shadow);
        for(int I=0;I<25;++I){
            V A(-631+I*4.8,Rand.FRandRange(30,46),98);
            V Bud=A+V(Rand.FRandRange(-9,9),Rand.FRandRange(-21,7),Rand.FRandRange(11,34));
            Color Green=Surface(Dye(0x55743e,Rand.FRandRange(.7,1.25)),.8f);
            Walls.Rod(A,Bud,.8,.5,Green,5);
            Walls.Egg((A+Bud)*.5,{9,4,3},Green,6,4,FRotator(I%2?33:-30,I*73.,0));
            for(int J=0;J<5;++J)
                Walls.Egg(Bud+FRotator(0,J*72.,0).Vector()*2.9,V(2.9),
                          I%2?Straw:Surface(Dye(0xc75a24),.8f),6,3);
        }
    }

    void Millstone(V Centre)
    {
        // A spare runner stone. The grooves fan out in repeating groups
        // around a through-hole for the spindle.
        for(double S:{-1.,1.})
            Walls.Box(Centre+V(31*S,10,-53),{13,32,11},Dye(0x795437));
        auto Radial=[](double A){return V(FMath::Cos(A),0,FMath::Sin(A));};
        for(int I=0;I<48;++I){
            V A=Radial(I*UE_PI/24),B=Radial((I+1)*UE_PI/24);
            V Edge=Centre+A*58,Next=Centre+B*58;
            Color Face=Surface(Dye(0xbaab90,Rand.FRandRange(.87,1.03)),.5f);
            Walls.Quad(Centre+A*10,Edge,Next,Centre+B*10,Face);
            Walls.Quad(Edge,Edge-Front*22,Next-Front*22,Next,Stone);
            Walls.Quad(Centre+A*10,Centre+B*10,Centre+B*10-Front*22,Centre+A*10-Front*22,Iron);
            Walls.Quad(Centre+B*10-Front*22,Next-Front*22,Edge-Front*22,Centre+A*10-Front*22,Stone);
            if(I%2)continue;
            V Start=Centre+Radial((I-I%6)*UE_PI/24)*(12+I%6*8)+Front*.3;
            V Finish=Centre+Radial((I+2)*UE_PI/24)*57+Front*.3;
            Walls.Rod(Start,Finish,1.3,.7,Surface(Dye(0x7e7059),.5f),5);
        }
    }

    void Bushel(V Base,bool Full)
    {
        // Oak staves, dark hoops and a short scoop resting in the wheat.
        for(int I=0;I<20;++I){
            V Out=FRotator(0,18.*I,0).Vector();
            EasedBoard(Walls,Base+Out*32+Up*24,Up*25+Out*2,(Up^Out)*5,3.5,
                       Dye(0x99683c,Rand.FRandRange(.68,1.2)));
        }
        for(double H:{7.,39.}){
            V A=Base+Up*H;
            Walls.Rod(A,A+Up*4,33+H*.08,33.4+H*.08,Iron,20);
        }
        if(!Full){
            Walls.Rod(Base+Up*43,Base+Up*43.5,32,32,Shadow,20);
            for(int I=0;I<43;++I){
                V Tip=Base+V(Rand.FRandRange(-31,31),Rand.FRandRange(-24,24),Rand.FRandRange(84,128));
                V Axis=(Tip-Base).GetSafeNormal();
                Walls.Rod(Base+Up*43,Tip,.87,.5,Straw,5);
                for(int J=0;J<6;++J)
                    Walls.Egg(Tip-Axis*(J*2)+East*(J%2?1.4:-1.4),{1.5,1.3,3},
                              Surface(Dye(0xe5b14b,Rand.FRandRange(.68,1.3)),.8f),5,3);
            }
            return;
        }
        const V Lip=Base+Up*49;
        Walls.Rod(Lip-Up*6,Lip,33,33,Straw,24);
        Walls.Rod(Lip,Lip+Up*9,33,2,Straw,24);
        for(int I=0;I<230;++I){
            double R=32*FMath::Sqrt(Rand.FRand());
            V P=Lip+FRotator(0,I*137.5,0).Vector()*R+Up*(9.5-.29*R);
            Walls.Egg(P,{1.8,.97,.85},Surface(Dye(0xe4af56,Rand.FRandRange(.6,1.3)),.8f),
                      5,3,FRotator(10,I*73.,0));
        }
        V Handle=Lip+V(6,4,11);
        Walls.Rod(Lip+V(-6,0,1),Handle,11,6,Dye(0x996031),12);
        Walls.Rod(Handle,Handle+V(21,7,24),2.8,3.4,Dye(0xb77e44));
    }
};
}

void AWalker::Watermill()
{
    using namespace MillBuildings;
    Mill Site(Map.Seed+419);
    Site.MillHouse();
    Site.Hoist();
    Site.Cottage();
    const V Spare(769,-59,58),GrainTub(824,-103,0),Sheaves(902,-60,0);
    Site.Millstone(Spare);
    Site.Bushel(GrainTub,true);
    Site.Bushel(Sheaves,false);

    auto* Root=Land->GetOwner();
    Site.Walls.Mount(Root,Grain,Land)->SetRelativeLocation(Corner);
    Site.Glass.Mount(Root,Glow,Land,false)->SetRelativeLocation(Corner);
    auto* Lamp=NewObject<UPointLightComponent>(Root);
    Lamp->SetupAttachment(Land);
    Lamp->SetRelativeLocation(Corner+V(-573,-12,151));
    Lamp->SetLightColor(Dye(0xffab5f));
    Lamp->SetIntensity(320);
    Lamp->SetAttenuationRadius(209);
    Lamp->SetCastShadows(false);
    Lamp->RegisterComponent();

    Map.Block(XY(Corner)+Point(500,390),1032,816);
    Map.Block(XY(Corner)+Point(-360,360),752,632);
    Map.Block(XY(Corner)+Point(-573,36),137,29);
    Map.Block(XY(Corner+Spare)+Point(0,11),116,24);
    for(V Tub:{GrainTub,Sheaves})Map.Block(XY(Corner+Tub),70,70);
}
