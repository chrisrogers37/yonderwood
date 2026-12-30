#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const Color StockOak=Dye(0x785038),StockPaint=Dye(0x36766b);
const V StockUp(0,0,1);

// Axis-aligned runs keep the collision strips as narrow as the rails.
// The pale caps and green bands repeat at the turn and at the open gate.
void StockFence(Valley& Map,Clay& Wood,FRandomStream& G,Point A,Point B,bool Mark=false,bool SharedEnds=false)
{
    const int Bays=FMath::CeilToInt((B-A).Size()/215.);
    Map.Block((A+B)*.5,FMath::Abs(B.X-A.X)+20,FMath::Abs(B.Y-A.Y)+20);
    V Previous=Valley::At(A);
    for(int I=0;I<=Bays;++I){
        V Foot=Valley::At(A+(B-A)*(double(I)/Bays));
        const bool Painted=Mark&&(I==0||I==Bays);
        double H=Painted?144.:G.FRandRange(111,122);
        double W=Painted?21.:15.;
        // Longitudinal perimeter runs meet posts already set by the cross rails.
        if(!SharedEnds||(I>0&&I<Bays))
            Hew(Wood,G,Foot-StockUp*8,Foot+StockUp*H,W,W,StockOak);
        if(Painted){
            Wood.Box(Foot+StockUp*127,{24,24,18},StockPaint);
            Wood.Box(Foot+StockUp*144,{26,26,8},Dye(0xe7c899));
            Wood.Rod(Foot+StockUp*148,Foot+StockUp*159,16,2,Dye(0xbf975e),4);
        }
        if(I)for(double Z:{44.,94.})
            Hew(Wood,G,Previous+StockUp*Z,Foot+StockUp*Z,10,13,Dye(0xa07047,G.FRandRange(.78,1.14)));
        Previous=Foot;
    }
}

// A white belt across the ribs, cream socks and broad, upturned horns.
// A smaller polled calf stands turned toward its mother.
void BeltedCow(Clay& Herd,V Base,double Yaw,double Size,bool Calf)
{
    const FRotator R(0,Yaw,0);
    auto At=[&](double X,double Y,double Z){return Base+R.RotateVector(V(X,Y,Z)*Size);};
    auto Lump=[&](V P,V Radius,Color Tint){Herd.Egg(P,Radius*Size,Tint,14,9,R);};
    auto Limb=[&](V A,V B,double W,double T,Color Tint){Herd.Rod(A,B,W*Size,T*Size,Tint,9);};
    Color Hide=Dye(Calf?0xb66534:0x733821),Milk=Dye(0xf5e3c0),Hoof=Dye(0x372923);
    Lump(At(0,0,98),{92,39,43},Hide);
    Lump(At(-9,0,98),{37,41,45},Milk);
    for(double S:{-1.,1.}){
        for(double F:{-1.,1.}){
            double X=F*57+S*6,Y=S*20;
            V Knee=At(X-F*6,Y,39);
            Lump(At(X,Y,89),{27,22,41},Hide);
            Limb(At(X,Y,80),Knee,16,8,Hide);
            Limb(Knee,At(X,Y,7),8,6,Milk);
            Lump(At(X+3,Y,5),{10,8,7},Hoof);
        }
        Lump(At(105,S*23,140),{11,17,6},Hide);
        if(!Calf){
            V Bend=At(99,S*39,155);
            Limb(At(101,S*12,146),Bend,7,4,Milk);
            Limb(Bend,At(104,S*46,167),4,.7,Dye(0xb38b60));
        }
    }
    Limb(At(47,0,105),At(103,0,129),36,22,Hide);
    Lump(At(107,0,128),{24,23,30},Hide);
    Lump(At(125,0,112),{17,18,14},Dye(0xce9073));
    Lump(At(126,0,135),{6,7,15},Milk);
    for(double S:{-1.,1.}){
        Lump(At(119,18*S,132),{4,4,4},Hoof);
        Lump(At(122,19*S,133),V(1),Milk);
        Lump(At(139,8*S,114),{2,3,2},Hoof);
    }
    Limb(At(-77,0,117),At(-95,6,46),4,2,Hide);
    Lump(At(-95,6,39),{6,5,13},Hoof);
}

void StockHouse(Valley& Map,Clay& Wood,Clay& Walls,FRandomStream& G)
{
    // The path ends at the centre of the whitewashed long wall.
    V Door=Valley::At({-9210,-5490});
    V Centre=Door-V(0,260,0);
    Map.Block(XY(Centre),838,556);
    Walls.Box(Centre+V(0,0,139),{800,520,286},Dye(0xedd7ac));
    Rubble(Walls,G,Door-V(400,0,6),{1,0,0},StockUp,{0,1,0},800,68,3);
    Color Trim=Dye(0x563827),Slate=Dye(0x475567);
    for(double S:{-1.,1.}){
        V Gable=Centre+V(400*S,0,280);
        Walls.Tri(Gable-V(0,260*S,0),Gable+V(0,260*S,0),Gable+StockUp*212,Dye(0xe8cea2));
        Wood.Box(Gable,{18,532,16},Trim);
        for(double T:{-1.,1.})
            Wood.Box(Centre+V(397*S,257*T,142),{21,21,286},StockOak);
        // Deep slate eaves with a scalloped edge to each course.
        FRotator Slope(0,0,S*38.);
        Walls.Box(Centre+V(0,S*158,365),{900,406,18},Slate,Slope);
        for(int J=0;J<10;++J)for(int I=0;I<20;++I){
            V Tile=Centre+V((I-9.5)*45+(J%2)*8,S*(J+.5)*31.6,504-(J+.5)*24.7);
            Walls.Box(Tile,{45.3,45,8},Slate*G.FRandRange(.74,1.28),Slope);
        }
        Wood.Box(Centre+V(0,S*316,242),{907,15,25},Trim);
        V Window=Door+V(S*210,7,159);
        Wood.Box(Window,{126,20,132},Trim);
        for(double Side:{-1.,1.}){
            V Shutter=Window+V(94*Side,5,0);
            for(int I=-1;I<=1;++I)
                EasedBoard(Wood,Shutter+V(18.*I,0,0),StockUp*63,{8.9,0,0},9,StockPaint);
            for(double Z:{-1.,1.}){
                Wood.Box(Shutter+V(0,6,Z*43),{55,5,9},Dye(0x265447));
                Walls.Box(Window+V(Side*27,11,Z*29),{48,3,51},Dye(0xffc475));
            }
        }
        Wood.Box(Window-V(0,0,67),{143,47,10},StockOak);
        Wood.Box(Door+V(S*61,11,109),{15,27,222},Trim);
    }
    Wood.Rod(Centre+V(-458,0,502),Centre+V(458,0,502),15,15,Slate,8);
    V Flue=Centre+V(286,-70,0);
    Walls.Box(Flue+StockUp*476,{93,87,248},Dye(0x887567));
    for(double Z:{570.,598.})Walls.Box(Flue+StockUp*Z,{108,99,14},Dye(0x5e5046));
    Wood.Box(Door+V(0,10,219),{157,32,20},Trim);
    for(int I=-3;I<=3;++I)
        EasedBoard(Wood,Door+V(15.5*I,16,106),StockUp*106,{7.7,0,0},12,StockPaint*G.FRandRange(.85,1.08));
    for(double Z:{38.,179.})Wood.Box(Door+V(24,23,Z),{70,5,8},Trim);
    Walls.Egg(Door+V(-40,26,105),V(6),Dye(0xd39b46));
    Walls.Box(Door+V(0,43,5),{164,82,11},Dye(0xa28c72));
}

void HayByre(Clay& Wood,Clay& Yard,FRandomStream& G)
{
    V Back=Valley::At({-10460,-5970});
    for(int I=-12;I<=12;++I)
        EasedBoard(Wood,Back+V(I*32.,0,130),StockUp*134,{15.9,0,0},12,StockOak*G.FRandRange(.69,1.1));
    for(double X:{-400.,0.,400.}){
        V Front=Back+V(X,474,0);
        Hew(Wood,G,Front-StockUp*6,Front+StockUp*340,24,24,StockOak);
        for(double S:{-1.,1.})
            Hew(Wood,G,Front+StockUp*221,Front+V(S*86,0,310),15,14,StockOak);
    }
    Wood.Box(Back+V(0,474,306),{976,26,28},StockOak);
    for(int I=-14;I<=14;++I)
        Wood.Box(Back+V(34.*I,235,291),{34,627,24},Dye(0x684031,G.FRandRange(.74,1.06)),FRotator(0,0,-9));
    for(int I=0;I<5;++I){
        V Stack=Back+V(-322.+I*155.,I%2?141.:247.,0);
        double H=G.FRandRange(142,220);
        Yard.Rod(Stack,Stack+StockUp*(H*.68),91,81,Dye(0xc38f39),13);
        Yard.Rod(Stack+StockUp*(H*.68),Stack+StockUp*H,87,15,Dye(0xe0b24c),13);
        for(int J=0;J<92;++J){
            V Out=FRotator(0,J*137.,0).Vector();
            Yard.Rod(Stack+Out*G.FRandRange(10,23)+StockUp*H,Stack+Out*G.FRandRange(80,100)+StockUp*(H*.58),
                     2,4,Dye(0xe6b85b,G.FRandRange(.65,1.2)),4);
        }
    }
}
}

void AWalker::StockFarm()
{
    FRandomStream G(Map.Seed+613);
    Clay Wood,Yard;
    Wood.Joinery=true;
    for(double X:{-9930.,-9380.})
        StockFence(Map,Wood,G,{X,-840},{X,-1100},true);

    StockFence(Map,Wood,G,{-11030,-3720},{-9605,-3720},true);
    StockFence(Map,Wood,G,{-9195,-3720},{-8170,-3720},true);
    for(double X:{-11030.,-8170.})
        StockFence(Map,Wood,G,{X,-3720},{X,-6080},false,true);
    StockFence(Map,Wood,G,{-11030,-6080},{-8170,-6080});

    // A pair of gates swung inward, leaving a clear view out of the yard.
    for(double X:{-9605.,-9195.}){
        V Hinge=Valley::At({X,-3720});
        Map.Block({X,-3825},24,210);
        for(double Y:{-20.,-196.})
            Wood.Box(Hinge+V(0,Y,65),{14,16,108},StockPaint);
        for(double Z:{24.,64.,104.}){
            Wood.Box(Hinge+V(0,-108,Z),{10,194,14},Dye(0xad7644));
            Wood.Box(Hinge+V(0,-14,Z),{18,23,6},Dye(0x423932));
        }
        Hew(Wood,G,Hinge+V(0,-20,24),Hinge+V(0,-196,104),11,11,StockPaint);
    }

    // The stock enclosure is closed. No animal actors or interaction targets.
    StockFence(Map,Wood,G,{-9880,-3720},{-9880,-6080});
    Map.Block({-10455,-4900},1150,2360);
    HayByre(Wood,Yard,G);
    BeltedCow(Yard,Valley::At({-10160,-4800}),57,1.,false);
    BeltedCow(Yard,Valley::At({-10332,-4490}),-46,.64,true);
    V Trough=Valley::At({-9990,-5110});
    Yard.Box(Trough+StockUp*23,{87,224,48},Dye(0x756957));
    Yard.Box(Trough+StockUp*48,{80,210,4},Dye(0x729da4));
    for(double S:{-1.,1.}){
        Yard.Box(Trough+V(43*S,0,50),{9,231,15},Dye(0xa18b72));
        Yard.Box(Trough+V(0,111*S,50),{89,9,15},Dye(0x918470));
    }
    for(int I=0;I<2900;++I){
        V Foot=Valley::At({G.FRandRange(-11020,-9890),G.FRandRange(-5470,-3730)});
        Color Fodder=Dye(I%3?0x889541:0xb5a64c,G.FRandRange(.61,1.13));
        for(int Blade=-1;Blade<=1;++Blade){
            V Tip=Foot+V(G.FRandRange(-8,8),Blade*10.,G.FRandRange(13,34));
            V Edge=FRotator(0,Blade*65.+112.,0).Vector()*4;
            Yard.Tri(Foot-Edge,Foot+Edge,Tip,Fodder);
        }
    }

    StockHouse(Map,Wood,Yard,G);
    // The worn end of the lane gives way to flags and a few winter squash.
    for(int I=0;I<6;++I){
        V Step=Valley::At({-9210.-I*36,-5364.+I*77});
        Yard.Egg(Step,{G.FRandRange(81,105),43,5},Dye(0xa49374,G.FRandRange(.78,1.07)),9,4,FRotator(0,24,0));
    }
    Map.Block({-8600,-5090},420,530);
    for(int Row=-1;Row<=1;++Row){
        V Bed=Valley::At({-8600.+Row*140,-5090});
        Yard.Egg(Bed,{71,269,18},Dye(0x62472f),14,5);
        for(int J=-2;J<=2;++J){
            V Vine=Bed+V(G.FRandRange(-16,16),J*95.,14);
            for(int K=0;K<8;++K){
                FRotator Turn(G.FRandRange(9,28),K*45.,0);
                Yard.Egg(Vine+Turn.Vector()*35,{31,19,6},Dye(0x597733,G.FRandRange(.7,1.25)),7,4,Turn);
            }
            V Fruit=Vine+StockUp*17;
            for(int K=0;K<7;++K)
                Yard.Egg(Fruit+FRotator(0,K*360./7,0).Vector()*11,{13,13,18},Dye(0xd87728,G.FRandRange(.78,1.14)),7,5);
            Yard.Rod(Fruit+StockUp*12,Fruit+V(5,0,26),4,2,Dye(0x5c5a29));
        }
    }
    Wood.Mount(Land->GetOwner(),Grain,Land);
    Yard.Mount(Land->GetOwner(),Lit,Land);
}
