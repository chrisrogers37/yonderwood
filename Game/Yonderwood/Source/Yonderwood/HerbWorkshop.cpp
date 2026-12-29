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
    return Valley::At({-1040,-4130},90);
}

void AWalker::HerbWorkshop()
{
    FRandomStream G(Map.Seed+8193);
    Clay Wood,Goods,Glass;
    Wood.Joinery=true;
    const V X(1,0,0),Y(0,1,0),Z(0,0,1);
    const V Top=HerbBenchSpot(),Base=Top-Z*90;
    const Color Oak=Dye(0x74472d),Honey=Dye(0xaa7347),Iron=Surface(Dye(0x39332d),.8f);
    // The fall carries rain away from the open front. Sink each post into
    // the hill independently and keep the worktop horizontal.
    for(double S:{-1.,1.}){
        for(double DX:{-68.,48.}){
            V Foot=Base+V(DX,S*122,0);
            Hew(Wood,G,Valley::At(XY(Foot),-9),Foot+Z*(258-DX*.22),17,17,Oak);
            Map.Block(XY(Foot),20,20);
        }
        V Front=Base+V(-68,S*122,0);
        Hew(Wood,G,Front+Z*219,Front+Z*264-Y*(S*57),11,12,Oak);
        Hew(Wood,G,Front+Z*219,Front+Z*289-X*57,11,12,Oak);
    }
    for(double DX:{-68.,48.}){
        V Beam=Base+V(DX,0,252-DX*.22);
        Hew(Wood,G,Beam-Y*148,Beam+Y*148,14,16,Oak);
    }
    for(int I=-3;I<=3;++I){
        V Rafter=Base+Y*(I*44.)+Z*265;
        Hew(Wood,G,Rafter+V(-164,0,36),Rafter+V(81,0,-18),10,11,Oak);
    }
    V Ridge=Base+V(-167,0,308);
    V Fall(25,0,-5.5);
    for(int I=0;I<10;++I)
        EasedBoard(Wood,Ridge+Fall*(I+.5),Y*158,Fall*.5,4,Oak*G.FRandRange(.81,1.16));
    Tiling(Wood,G,Ridge+Z*4-Y*149+Fall*.5,Y,Fall,16,10,19.4);

    // Weathered, green-stained backboards frame the open shelves.
    for(int I=-7;I<=7;++I)
        EasedBoard(Wood,Base+V(44,I*15.,124),Z*127,Y*7.45,6,Dye(0x57604b,G.FRandRange(.64,1.08)));
    for(double H:{27.,210.})Hew(Wood,G,Base+V(49,-122,H),Base+V(49,122,H),9,11,Oak);
    Map.Block(XY(Base+X*47),16,244);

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
        V Bar=Lamp+V(S*5.4,T*5.4,0);
        Wood.Rod(Bar-Z*9,Bar+Z*9,.73,.73,Iron);
    }
    Glass.Rod(Lamp-Z*8,Lamp+Z*8,7,7,Dye(0xffbc61),12);
    auto* Root=Land->GetOwner();
    Wood.Mount(Root,Grain,Land);
    Goods.Mount(Root,Lit,Land);
    Glass.Mount(Root,Glow,Land,false);
    auto* Light=NewObject<UPointLightComponent>(Root);
    Light->SetupAttachment(Land);
    Light->SetRelativeLocation(Lamp);
    Light->SetAttenuationRadius(238);
    Light->SetCastShadows(false);
    Light->SetLightColor(Dye(0xffc176));
    Light->SetIntensity(550);
    Light->RegisterComponent();
}
