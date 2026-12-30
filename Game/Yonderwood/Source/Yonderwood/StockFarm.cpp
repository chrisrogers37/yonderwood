#include "Evening.h"
#include "Woodwork.h"
#include "MedievalExterior.h"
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

// Across runs along the ridge. The exposed edge of each slate stands proud
// of the next course. Keep the staggered cuts inside both verge boards.
void StockSlates(Clay& M,FRandomStream& G,V Top,V Across,V Fall,double Span,int Count,int Rows)
{
    V Normal=(Across^Fall).GetSafeNormal();
    const double Width=Span/Count;
    for(int J=0;J<Rows;++J){
        V Start=Top+Fall*J;
        double Left=0;
        for(int I=0;I<Count;++I){
            double Right=I==Count-1?Span:Width*(I+1+(J%2?.24:-.24)+.09*FMath::Sin(17.*I+3.*J));
            float Gain=G.FRandRange(.74,1.28);
            Color Slate=Dye((I+J*3)%7?0x45546a:0x506166,Gain);
            V Near=Start-Fall*.12-Normal;
            V Lip=Start+Fall*(1.+(Gain-1.)*.24)+Normal*7.;
            V A=Near+Across*(Left+.38),B=Near+Across*(Right-.38);
            V C=Lip+Across*(Right-.38),D=Lip+Across*(Left+.38);
            V Tip=(C+D)*.5+Fall*.066-Normal*.48;
            M.Quad(A,B,C,D,Surface(Slate,.6f));
            M.Tri(D,C,Tip,Surface(Slate,.6f));
            V Drop=Normal*8.;
            Color Edge=Surface(Slate*.46f,.6f);
            M.Quad(D,Tip,Tip-Drop,D-Drop,Edge);
            M.Quad(Tip,C,C-Drop,Tip-Drop,Edge);
            M.Quad(A,D,D-Drop,A-Drop,Edge);
            M.Quad(C,B,B-Drop,C-Drop,Edge);
            if(J==Rows-1){
                M.Quad(B-Drop,A-Drop,D-Drop,C-Drop,Edge);
                M.Tri(D-Drop,Tip-Drop,C-Drop,Edge);
            }
            Left=Right;
        }
    }
}

// The door hood sits on two knee braces, with its back buried in the slope.
void StockHood(Clay& Wood,Clay& Walls,FRandomStream& Detail,V Door)
{
    Color Oak=Dye(0x623b24);
    V Peak=Door+V(0,91,365);
    Walls.Tri(Peak+V(100,0,-120),Peak-V(100,0,120),Peak,Dye(0xd9b984));
    Wood.Box(Door+V(0,95,245),{229,17,19},Oak);
    Wood.Box(Door+V(0,96,298),{14,18,112},StockOak);
    for(double S:{-1.,1.}){
        Wood.Box(Door+V(62*S,50,238),{16,106,17},Oak);
        Hew(Wood,Detail,Door+V(62*S,15,172),Door+V(62*S,87,237),15,15,StockOak);
        Hew(Wood,Detail,Peak+V(0,5,-4),Peak+V(109*S,5,-135),16,16,Oak);
        MedievalExterior::Peg(Wood,Door+V(62*S,103.5,245),{0,1,0},2.6);
        V Fall(108*S,0,-129.6);
        V Across(0,-S,0);
        V Ridge=Door+V(0,20,381);
        Walls.Box(Ridge+Fall*.5-(Across^Fall).GetSafeNormal()*5.,{168.7,190,10},
                  Dye(0x323446),FRotator(-S*50.194,0,0));
        StockSlates(Walls,Detail,Ridge-Across*95,Across,Fall/4.,190,6,4);
    }
    Walls.Rod(Door+V(0,-75,381),Door+V(0,119,381),12,12,Dye(0x4c5665),8);
}

void StockChimney(Clay& Walls,FRandomStream& Detail,V Flue)
{
    Walls.Box(Flue+StockUp*596,{94,88,280},Dye(0x5b5048));
    for(double S:{-1.,1.}){
        Rubble(Walls,Detail,Flue+V(-49*S,43*S,461),{S,0,0},StockUp,{0,S,0},98,273,13);
        Rubble(Walls,Detail,Flue+V(46*S,46*S,461),{0,-S,0},StockUp,{S,0,0},92,273,13);
    }
    for(double S:{-1.,1.})for(double T:{-1.,1.})
        for(int I=-1;I<12;++I)
            Walls.Box(Flue+V(46*S,43*T,492.5+I*21.),I%2?V(25,22,20):V(21,26,20),
                      Dye(0x867565,Detail.FRandRange(.71,1.12)));
    Walls.Box(Flue+StockUp*700,{125,119,13},Dye(0x68544a));
    Walls.Box(Flue+StockUp*732,{131,124,15},Dye(0x907761));
    for(double S:{-1.,1.}){
        Walls.Box(Flue+V(0,43*S,748),{116,24,19},Dye(0x594b43));
        Walls.Box(Flue+V(46*S,0,748),{24,62,19},Dye(0x63534a));
    }
    Walls.Box(Flue+StockUp*740,{70,63,3},Dye(0x241f1d));
}

void StockHouse(Valley& Map,Clay& Wood,Clay& Walls,FRandomStream& G)
{
    // The path ends at the centre of the whitewashed long wall.
    V Door=Valley::At({-9210,-5490});
    V Centre=Door-V(0,260,0);
    Map.Block(XY(Centre),838,556);
    FRandomStream Detail(4923); // Additional joinery must not move the garden.
    Color Lime=Dye(0xe7cc98),Trim=Dye(0x563827);
    Walls.Box(Centre+V(0,0,149),{800,520,306},Lime);
    Rubble(Walls,G,Door-V(400,0,6),{1,0,0},StockUp,{0,1,0},800,68,3);
    Rubble(Walls,Detail,Centre+V(400,-260,-6),{-1,0,0},StockUp,{0,-1,0},800,68,3);
    for(double S:{-1.,1.}){
        V Gable=Centre+V(400*S,0,300);
        Rubble(Walls,Detail,Gable+V(0,260*S,-306),{0,-S,0},StockUp,{S,0,0},520,68,3);
        Walls.Tri(Gable-V(0,260*S,0),Gable+V(0,260*S,0),Gable+StockUp*314,Lime);
        // Stop the tie inside the corner posts. At 258 cm from the ridge
        // the slate bed is at 318.4 cm, above the tie's 307 cm top face.
        Wood.Box(Gable-StockUp*5,{25,516,24},Trim);
        Wood.Box(Gable+V(2*S,0,-127),{19,22,234},StockOak);
        FRandomStream Braces(S>0?212:213);
        Wood.Box(Gable+V(3*S,0,151),{22,21,306},StockOak);
        for(double T:{-1.,1.}){
            Wood.Box(Centre+V(397*S,257*T,148),{23,25,309},StockOak);
            Hew(Wood,Detail,Gable+V(4*S,0,11),Gable+V(4*S,139*T,139),18,16,Trim);
            Hew(Wood,Detail,Gable+V(5*S,0,299),Gable+V(5*S,258*T,-10),20,20,Trim);
            Hew(Wood,Detail,Gable+V(3*S,249*T,-111),Gable+V(3*S,149*T,-6),17,17,Trim);
            MedievalExterior::Lime(Walls,Gable+V(0,135*T,-176),{S,0,0},118,95,Lime,int32(41+S*5+T));
            Hew(Wood,Braces,Gable+V(2*S,0,-109),Gable+V(2*S,116*T,-9),16,16,Trim);
            MedievalExterior::Peg(Wood,Gable+V(12.5*S,250*T,-5),{S,0,0},3);
        }
        // Deck top drops 6 cm per 5 cm of run. Its underside meets the
        // wall at 297 cm and the ridge at 609 cm, inside the gable.
        V Ridge=Centre+V(0,0,628),Across(S,0,0),Fall(0,320*S,-384);
        V Normal=(Across^Fall).GetSafeNormal();
        Walls.Box(Ridge+Fall*.5-Normal*6,{900,Fall.Size(),12},Dye(0x313542),FRotator(0,0,S*50.194));
        StockSlates(Walls,G,Ridge-Across*450,Across,Fall/10.,900,20,10);
        Wood.Box(Centre+V(0,262*S,281),{899,25,24},Trim);
        for(int I=-5;I<=5;++I){
            double X=I*79.;
            Hew(Wood,Detail,Centre+V(X,244*S,304),Centre+V(X,313*S,222),16,17,StockOak);
        }
        Wood.Box(Centre+V(0,S*313,232),{908,15,19},Trim);
        for(double T:{-1.,1.})
            Hew(Wood,Detail,Ridge+V(T*442,0,-25),Ridge+Fall+V(T*442,0,-25),19,19,StockOak);
        Wood.Box(Centre+V(S*139,-260,170),{18,20,213},StockOak);
        Hew(Wood,Detail,Centre+V(S*139,-260,162),Centre+V(S*249,-260,278),17,17,Trim);
        Hew(Wood,Detail,Door+V(395*S,2,162),Door+V(334*S,2,277),17,17,Trim);
        MedievalExterior::Lime(Walls,Door+V(363*S,0,112),{0,1,0},44,82,Lime,int32(19+S));
        MedievalExterior::Lime(Walls,Door+V(147*S,0,72),{0,1,0},119,16,Lime,int32(65+S));
        V Window=Door+V(S*210,7,159);
        Wood.Box(Window,{126,20,132},Trim);
        for(double Side:{-1.,1.}){
            V Shutter=Window+V(94*Side,5,0);
            for(int I=-1;I<=1;++I){
                V Board=Shutter+V(18.*I,0,0);
                EasedBoard(Wood,Board,StockUp*Detail.FRandRange(61,64),{8.85,0,0},9,
                           Dye(I==0&&S*Side<0?0x527d64:0x36766b,Detail.FRandRange(.74,1.1)));
                // Bare wood where the paint has lifted along the grain.
                V Chip=Board+V(-7,4.65,Detail.FRandRange(-34,23));
                Wood.Tri(Chip,Chip+V(.6,0,Detail.FRandRange(8,24)),Chip+V(1.7,0,4),Surface(Dye(0xbc9462),.3f));
            }
            for(double Z:{-1.,1.}){
                Wood.Box(Shutter+V(0,6,Z*43),{55,5,9},Dye(0x265447));
                MedievalExterior::Strap(Wood,Shutter+V(-26*Side,8.5,Z*43),{0,1,0},{Side,0,0},43,4);
                V Pane=Window+V(Side*27,11,Z*29);
                Walls.Box(Pane,{48,3,51},Dye(Z<0?0xffbb61:0xffd48d));
                for(double T:{-1.,1.}){
                    V Edge=Pane+V(0,2,T*25.5);
                    for(double X:{-24.,24.})
                        Walls.Rod(Edge,Pane+V(X,2,0),1,1,Dye(0x674733),5);
                }
            }
            Wood.Box(Window+V(57*Side,9,0),{11,14,134},StockOak);
        }
        Wood.Box(Window+V(0,8,66),{141,23,12},Trim);
        Wood.Box(Window-V(0,0,67),{143,47,10},StockOak);
        Wood.Box(Door+V(S*61,11,109),{15,27,222},Trim);
    }
    for(int I=-7;I<=7;++I){
        V Cap=Centre+V(61.*I,0,628+Detail.FRandRange(-1,1));
        Walls.Rod(Cap-V(31,0,0),Cap+V(31,0,0),17,14,Dye(0x505667,Detail.FRandRange(.8,1.15)),8);
    }
    StockChimney(Walls,Detail,Centre+V(286,-70,0));
    StockHood(Wood,Walls,Detail,Door);
    Wood.Box(Door+V(0,10,219),{157,32,20},Trim);
    for(int I=-3;I<=3;++I)
        EasedBoard(Wood,Door+V(15.5*I,16,106),StockUp*106,{7.7,0,0},12,StockPaint*G.FRandRange(.85,1.08));
    for(double Z:{38.,179.})
        MedievalExterior::Strap(Wood,Door+V(53,22,Z),{0,1,0},{-1,0,0},76,9);
    Walls.Box(Door+V(-40,23,105),{10,3,22},Dye(0x44342c));
    Walls.Egg(Door+V(-40,26,105),V(6),Dye(0xd39b46));
    Walls.Box(Door+V(0,43,5),{164,82,11},Dye(0xa28c72));
}

void HayByre(Clay& Wood,Clay& Yard,FRandomStream& G)
{
    V Back=Valley::At({-10460,-5970});
    for(int I=-12;I<=12;++I)
        EasedBoard(Wood,Back+V(I*32.,0,130),StockUp*134,{15.9,0,0},12,StockOak*G.FRandRange(.69,1.1));
    FRandomStream Detail(881);
    for(double X:{-400.,0.,400.}){
        V Front=Back+V(X,474,0);
        // Both post lengths round to 13 hewing cuts on the yard stream.
        Hew(Wood,G,Front-StockUp*6,Front+StockUp*329,24,24,StockOak);
        Yard.Box(Front+StockUp*14,{36,35,32},Dye(0x6e6353));
        Wood.Box(Front+StockUp*44,{28,28,9},Dye(0x503425));
        Hew(Wood,Detail,Back+V(X,0,-6),Back+V(X,0,256),24,24,StockOak);
        Hew(Wood,Detail,Front+StockUp*187,Front+V(0,-97,299),16,15,StockOak);
        MedievalExterior::Peg(Wood,Front+V(0,13,306),{0,1,0},3.5);
        for(double S:{-1.,1.})
            Hew(Wood,G,Front+StockUp*221,Front+V(S*86,0,310),15,14,StockOak);
    }
    Wood.Box(Back+V(0,474,306),{976,26,28},StockOak);
    Wood.Box(Back+V(0,0,234),{972,27,28},StockOak);
    for(int I=-6;I<=6;++I)
        Hew(Wood,Detail,Back+V(80.*I,-68,224),Back+V(80.*I,539,320),17,17,Dye(0x553829));
    for(int I=-14;I<=14;++I){
        double Length=Detail.FRandRange(620,636);
        Wood.Box(Back+V(34.*I,235,291),{33.8,Length,24},Dye(0x684031,G.FRandRange(.74,1.06)),FRotator(0,0,-9));
        if(I<14)
            Wood.Box(Back+V(34.*I+17,232,304),{6,645,5},Dye(0x815437),FRotator(0,0,-9));
    }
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
