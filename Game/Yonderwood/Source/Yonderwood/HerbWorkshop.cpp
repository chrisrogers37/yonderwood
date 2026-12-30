#include "Evening.h"
#include "Woodwork.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Stored herbs hang blossom down. The sage greens and violet spikes leave
// the fresh white flowers on the bench as the only pale bunch in the bay.
void DryingRack(Clay& Wood,Clay& Herbs,FRandomStream& G,V Rail)
{
    const V Up(0,0,1);
    const Color Flax=Dye(0xc29857);
    Wood.Rod(Rail-V(0,49,0),Rail+V(0,49,0),2,2.3,Dye(0x71482d));
    for(int I=0;I<4;++I){
        V Hook=Rail+V(0,I*25.-37,0);
        V Tie=Hook-Up*(I%2?16:9);
        Herbs.Rod(Hook,Tie,.39,.39,Flax,5);
        Herbs.Rod(Tie-Up*1.7,Tie+Up*1.7,2.2,2,Flax);
        for(int J=0;J<11;++J){
            V Out=FRotator(0,J*137.,0).Vector();
            V Tip=Tie+Out*G.FRandRange(3,10)-Up*G.FRandRange(21,34);
            Herbs.Rod(Tie+Up*5-Out*1.7,Tip,.36,.14,Dye(0x928043),5);
            for(int K=0;K<5;++K){
                V A=FMath::Lerp(Tie,Tip,.24+.14*K);
                V Side=V(-Out.Y,Out.X,0)*(K%2?1.4:-1.4);
                V Mid=A+Out*2-Up*3+Side;
                V End=Mid*2-A-Up;
                Color Leaf=Dye(I%2?0x89935f:0x598068,G.FRandRange(.65,1.22));
                Herbs.Tri(A,Mid+Side,End,Leaf);
                Herbs.Tri(A,End,Mid-Side,Leaf*.82f);
            }
            if(I%2==0)Herbs.Egg(Tip,{1.2,1.2,3.8},Dye(0x9777ac,G.FRandRange(.65,1.3)),6,4);
        }
    }
}

void Crockery(Clay& Pots,V Base,double H,Color Glaze)
{
    const V Z(0,0,H);
    const Color Slip=Dye(0xe1bd83);
    Pots.Rod(Base,Base+Z*.64,H*.24,H*.31,Glaze,14);
    Pots.Rod(Base+Z*.64,Base+Z*.79,H*.31,H*.19,Glaze,14);
    Pots.Rod(Base+Z*.79,Base+Z*.92,H*.19,H*.19,Glaze,14);
    for(double T:{.18,.56,.86}){
        double R=H*(T>.8?.22:.25+.11*T);
        Pots.Rod(Base+Z*T,Base+Z*(T+.04),R,R,Slip,14);
    }
    Pots.Rod(Base+Z*.92,Base+Z,H*.15,H*.17,Dye(0xa06737),12);
}

void BenchTools(Clay& Tools,V Top)
{
    const V Z(0,0,1);
    // A hollow stone mortar, with its pestle leaning over the lip.
    const V Bowl=Top+V(-4,-61,0);
    const Color Stone=Dye(0x918678),Ash=Dye(0xb98047);
    Tools.Rod(Bowl,Bowl+Z*3,8,7,Stone*.77f,16);
    V A(1,0,0);
    for(int I=1;I<=20;++I){
        V B=FRotator(0,18.*I,0).Vector();
        V Rim=Bowl+Z*14,Floor=Bowl+Z*4;
        Tools.Quad(Bowl+Z*3+A*7,Bowl+Z*3+B*7,Rim+B*12,Rim+A*12,Stone);
        Tools.Quad(Rim+A*12,Rim+B*12,Rim+B*10,Rim+A*10,Stone*1.25f);
        Tools.Quad(Rim+A*10,Rim+B*10,Floor+B*5,Floor+A*5,Stone*.69f);
        Tools.Tri(Floor,Floor+A*5,Floor+B*5,Stone*.47f);
        A=B;
    }
    V Handle=Bowl+V(3,-13,28);
    Tools.Rod(Bowl+Z*4,Handle,1.9,2.6,Ash,12);
    Tools.Egg(Handle,V(2.6),Ash);
    // Twine on a turned bobbin and a loose end curling onto the board.
    V Reel=Top+V(5,58,0);
    Tools.Rod(Reel,Reel+Z*14,2,2,Ash,12);
    for(double H:{0.,11.})Tools.Rod(Reel+Z*H,Reel+Z*(H+1),5,5,Ash,14);
    for(int I=0;I<14;++I){
        V Thread=Reel+Z*(1+I*.72);
        Tools.Rod(Thread,Thread+Z*.74,4.3,4.6,Dye(0xd6b472,I%3?.86:1.),14);
    }
    V End=Reel+V(-4,0,3);
    for(V D:{V(-8,-5,.36),V(-8,-12,.36),V(-12,-17,.36),V(-12,-22,.36)}){
        Tools.Rod(End,Reel+D,.31,.31,Dye(0xd6b472),6);
        End=Reel+D;
    }
}
}

FVector AWalker::HerbBenchSpot()
{
    return Valley::At({1000,-2010},90);
}

void AWalker::HerbWorkshop()
{
    FRandomStream G(Map.Seed+8193);
    Clay Wood,Goods,Glass;
    Wood.Joinery=true;
    const V X(1,0,0),Y(0,1,0),Z(0,0,1);
    const V Top=HerbBenchSpot(),Base=Top-Z*90;
    const Color Oak=Dye(0x74472d),Honey=Dye(0xaa7347),Iron=Surface(Dye(0x39332d),.8f);
    // Lean-to on the barn's -Y wall. Local +Y reaches the barn at 440.
    // Span the yard entrance with a lintel, keeping the floor clear of posts.
    const Color Sill=Dye(0x513a29), Pine=Dye(0x825538);
    auto GrainTone=[&](){return Dye(0x79543b,G.FRandRange(.81,1.17));};
    auto HeightAt=[](double D){return 238.+(D+170.)*.11;};
    auto Beam=[&](V A,V B,double Size){
        Hew(Wood,G,Base+A,Base+B,Size,Size,Sill);
    };
    for(int I=0;I<31;++I)
        Wood.Box(Base+V(-165,-160+I*20.,-4),{436,19.85,8},GrainTone());
    Wood.Box(Base+V(-165,140,-25),{431,610,40},Sill);
    Wood.Box(Base+V(-408,130,-20),{49,212,18},Dye(0x847969));
    // Each plank follows the lean-to pitch. Open entrance is 180 cm wide.
    for(double DX:{-380.,50.}){
        for(int I=0;I<31;++I){
            const double D=-160+I*20.;
            const double Bottom=DX<0 && D>40 && D<220 ? 216. : -4.;
            const double H=HeightAt(D);
            Wood.Box(Base+V(DX,D,(H+Bottom)*.5),{10,19.9,H-Bottom},
                     DX<0?GrainTone():Dye(0x586049,G.FRandRange(.72,1.17)));
        }
        Beam({DX,-185,HeightAt(-185)-6},{DX,442,HeightAt(442)-6},15);
        for(double D:{-170.,40.,220.,425.})
            Beam({DX,D,-8},{DX,D,HeightAt(D)},15);
    }
    Map.Block(XY(Base+V(-380,-65,0)),22,215);
    Map.Block(XY(Base+V(-380,330,0)),22,220);
    Map.Block(XY(Base+V(50,135,0)),18,615);
    Beam({-380,25,216},{-380,235,216},18);
    for(double D:{-154.,240.}){
        Beam({-388,D,46},{-388,D+165,46},9);
        Beam({-388,D,198},{-388,D+165,198},9);
        Beam({-388,D,46},{-388,D+165,198},9);
    }
    // Garden-facing window, cill and mullions over the drying shelves.
    for(int I=0;I<22;++I){
        double DX=-375+I*20.;
        Wood.Box(Base+V(DX,-170,47),{19.8,10,110},GrainTone());
        bool Window=I>=4 && I<=11;
        double Low=Window?194.:102.;
        Wood.Box(Base+V(DX,-170,(Low+238)*.5),{19.8,10,238-Low},GrainTone());
    }
    for(double DX:{-305.,-225.,-145.})Beam({DX,-170,100},{DX,-170,198},7);
    for(double H:{100.,195.})Beam({-318,-170,H},{-132,-170,H},12);
    Map.Block(XY(Base+V(-165,-170,0)),434,14);
    // Seat the high edge under the existing barn eaves.
    for(int I=0;I<=7;++I){
        double DX=-380+I*61.;
        Beam({DX,-205,223},{DX,441,294},12);
    }
    V High=Base+V(-170,440,306);
    V Fall(0,-25,-2.75);
    for(int I=0;I<26;++I)
        EasedBoard(Wood,High+Fall*(I+.5),X*254,Fall*.5,5,Oak);
    Tiling(Wood,G,High-X*243+Z*4+Fall*.5,X,Fall,26,26,19.4);
    Beam({-425,-208,230},{86,-208,230},13);

    // Slatted storage for supplies and a hanging rail alongside the window.
    const V Rack=Base+V(-220,-140,0);
    for(double DX:{-90.,90.})for(double DY:{-17.,17.})
        Wood.Box(Rack+V(DX,DY,45),{7,7,92},Sill);
    for(double H:{12.,53.,90.})for(int I=-2;I<=2;++I)
        Wood.Box(Rack+V(0,I*9.,H),{194,8.7,4},Pine);
    for(int I=0;I<3;++I){
        V Bin=Rack+V(-60+I*60.,0,14);
        for(int J=0;J<3;++J)Wood.Box(Bin+Z*(5+J*10.),{53,36,9},GrainTone());
        Wood.Box(Bin+V(0,18,21),{15,2,4},Sill);
        Crockery(Goods,Bin+Z*41,23+I*3,Dye(0x795f45));
    }
    Map.Block(XY(Rack),194,46);
    V RailBracket=Base+V(-80,-141,192);
    Beam({-80,-167,204},{-80,-96,204},6);
    DryingRack(Wood,Goods,G,RailBracket+Y*44);
    Wood.Rod(RailBracket-Y,RailBracket+Z*13,1,1,Iron);
    Wood.Rod(RailBracket+Y*83,RailBracket+Y*83+Z*13,1,1,Iron);
    Wood.Rod(RailBracket+Y*83+Z*13,RailBracket+Y*9+Z*13,2,2,Oak);
    for(double H:{27.,210.})Beam({39,-160,H},{39,420,H},8);

    for(double S:{-1.,1.}){
        for(double DX:{-22.,24.}){
            V Foot=Base+V(DX,S*84,0);
            Wood.Box(Foot+Z*39,{10,10,94},Oak);
        }
        Wood.Box(Base+V(0,S*84,30),{52,7,8},Oak);
        Wood.Box(Base+V(S*23,0,78),{6,177,13},Oak);
    }
    Wood.Box(Base+Z*30,{8,177,8},Oak);
    // Keep the middle plank clear for the fresh bunch.
    EasedBoard(Wood,Top-Z*2.5,Y*96,X*17,5,Honey);
    for(double S:{-1.,1.}){
        EasedBoard(Wood,Top+V(S*24.5,0,-2.5),Y*96,X*7.5,5,Honey*float(1+S*.12));
        for(double T:{-1.,1.})Wood.Egg(Top+V(S*23,T*84,-.3),{1,1,.59},Iron,8,4);
    }
    Map.Block(XY(Base),64,192);
    BenchTools(Goods,Top);
    for(double H:{128.,167.}){
        V Shelf=Base+V(30,51,H);
        EasedBoard(Wood,Shelf,Y*55,X*11,4,Honey);
        for(double S:{-1.,1.}){
            V Bracket=Shelf+Y*(S*44);
            Wood.Rod(Bracket+V(10,0,-19),Bracket+V(-8,0,-2),2,2,Oak);
        }
        const uint32 Glazes[]={0x4a807b,0xa45631,0x456066,0xb78049};
        for(int I=0;I<5;++I)
            Crockery(Goods,Shelf+V(0,I*20.-41,2),G.FRandRange(17,27),Dye(Glazes[G.RandRange(0,3)]));
    }
    V Rail=Base+V(14,-55,197);
    for(double S:{-1.,1.})Wood.Rod(Rail+Y*(S*45),Rail+Y*(S*45)+X*29,1.7,1.7,Iron);
    DryingRack(Wood,Goods,G,Rail);

    // A small caged oil lamp keeps the table readable after sunset.
    V Lamp=Base+V(-9,88,193);
    Wood.Rod(Lamp+Z*14,Lamp+Z*72,.85,.85,Iron);
    Wood.Rod(Lamp-Z*11,Lamp-Z*8,8,9,Iron,12);
    Wood.Rod(Lamp+Z*8,Lamp+Z*14,11,3,Iron,12);
    for(double S:{-1.,1.})for(double T:{-1.,1.}){
        V CageBar=Lamp+V(S*5.4,T*5.4,0);
        Wood.Rod(CageBar-Z*9,CageBar+Z*9,.73,.73,Iron);
    }
    Glass.Rod(Lamp-Z*8,Lamp+Z*8,7,7,Dye(0xffbc61),12);
    // The barn-side bay shares the remedy shed roof. Keep its props out
    // of the chamomile interaction and leave the central aisle clear.
    const V Bench=Base+Y*244;
    FRandomStream Tools(Map.Seed+8194);
    for(double S:{-1.,1.}){
        for(double DX:{-26.,26.})
            Wood.Box(Bench+V(DX,S*81,39),{12,12,98},Oak);
        Wood.Box(Bench+V(S*26,0,69),{8,180,17},Oak);
    }
    Map.Block(XY(Bench),72,190);
    for(int I=-2;I<=2;++I)
        EasedBoard(Wood,Bench+V(I*14.,0,87),Y*95,X*6.95,8,
                   Dye(0x94683e,Tools.FRandRange(.85,1.15)));
    // Timber offcuts, a mallet, and a peg rail for the chisels.
    for(int I=0;I<5;++I)
        Wood.Box(Bench+V(-3,I*2.,7+I*7.),{38,139.-I*6,6},Dye(0xa77c50,1-I*.06));
    Wood.Rod(Bench+V(-25,-45,94),Bench+V(14,-12,94),2,2.7,Honey,9);
    Wood.Box(Bench+V(12,-14,98),{12,24,14},Oak,FRotator(0,40,0));
    Wood.Box(Bench+V(32,0,151),{8,172,11},Oak);
    for(int I=0;I<5;++I){
        V Peg=Bench+V(23,-61+I*21.,151);
        Wood.Rod(Peg-X*4,Peg+X*8,2,2,Oak,8);
        Wood.Rod(Peg+Z*2,Peg+Z*19,3,3.8,Honey,9);
        Goods.Box(Peg-Z*10,{2,4.+I,22},Iron);
        Goods.Box(Peg+Z*3,{7,7,4},Iron);
    }
    for(int I=0;I<3;++I){
        V Board=Bench+V(-26+I*12.,69,94+I*5.);
        Wood.Box(Board,{26,47,5},Dye(0xb58954,1-I*.12));
    }

    auto* Root=Land->GetOwner();
    Wood.Mount(Root,Grain,Land);
    Goods.Mount(Root,Lit,Land);
    Glass.Mount(Root,Glow,Land,false);
    auto* Light=NewObject<UPointLightComponent>(Root);
    Light->SetupAttachment(Land);
    Light->SetRelativeLocation(Lamp);
    Light->SetAttenuationRadius(450);
    Light->SetCastShadows(false);
    Light->SetLightColor(Dye(0xffc176));
    Light->SetIntensity(1250);
    Light->RegisterComponent();
}
