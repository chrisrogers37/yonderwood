#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
const V SewingUp(0,0,1);
const Color Gilt=Dye(0xe6b863),Enamel=Dye(0x84343a),Wool=Dye(0xffe5bd);

void SewingStand(Clay& M,V Top)
{
    M.Joinery=true;
    const auto Oak=Dye(0x895536),Dark=Dye(0x5a3726),Knob=Surface(Gilt,.8f);
    for(int I=-1;I<=1;++I)
        EasedBoard(M,Top+V(0,I*13.33,-2),{28,0,0},{0,6.62,0},4,I?Oak:Dye(0x9b6541));
    // Turned legs, tied below the drawer with a low H stretcher.
    for(double Side:{-1.,1.}){
        V End=Top+V(22*Side,0,-60);
        M.Box(End,{3,30,4},Dark);
        M.Box(Top+V(22*Side,0,-11),{5,30,14},Oak);
        for(double S:{-1.,1.}){
            V P=Top+V(22*Side,14*S,-76);
            M.Rod(P,P+SewingUp*5,3.4,2.3,Dark,12);
            M.Rod(P+SewingUp*5,P+SewingUp*58,2.3,3.1,Oak,12);
            M.Egg(P+SewingUp*48,{4,4,6},Lumber(Oak,SewingUp),12,8);
            for(double H:{7.,41.,55.})
                M.Rod(P+SewingUp*H,P+SewingUp*(H+2),3.9,3.3,Dark,12);
            M.Box(P+SewingUp*65,{6,6,14},Oak);
            M.Rod(P+V(0,S*2.9,65),P+V(0,S*3.12,65),.88,.82,Dark,10);
        }
    }
    M.Box(Top+V(0,0,-60),{44,3.5,4},Oak);
    M.Box(Top+V(0,0,-11),{40,30,14},Dark);
    EasedBoard(M,Top+V(0,15.8,-11),{18.5,0,0},{0,0,5.5},2,Dye(0xa5683e));
    V Pull=Top+V(0,17,-11);
    M.Rod(Pull,Pull+V(0,2,0),2.6,1,Knob,14);
    M.Egg(Pull+V(0,2.6,0),{2,1.4,2},Knob,14,8);
}

// Sweep the same rounded rectangle around the lip, tray and lid.
// The angle advances a quarter turn over six points at each corner.
void TinBand(Clay& M,V Center,double From,double To,double R,double End,Color Hue,bool Caps=false)
{
    auto Rim=[](int I,double Radius){
        double A=(I/6+(I%6)*.2)*UE_PI*.5;
        return V(I/6==0||I/6==3?16:-16,I/6<2?10:-10,0)+
               V(FMath::Cos(A),FMath::Sin(A),0)*Radius;
    };
    V A=Center+SewingUp*From,B=Center+SewingUp*To;
    for(int I=0;I<24;++I){
        int J=(I+1)%24;
        V P=A+Rim(I,R),Q=A+Rim(J,R),S=B+Rim(I,End),T=B+Rim(J,End);
        M.Quad(P,Q,T,S,Hue);
        if(Caps){
            M.Tri(A,Q,P,Hue);
            M.Tri(B,S,T,Hue);
        }
    }
}

void Haberdashery(Clay& M,V P)
{
    // A bare pearwood bobbin except for the last turns of the two
    // blue-green dyes from the selvedge of the player's sleeve.
    V Spool=P+V(-7,-4,-4.75),Along(1,0,0);
    const Color Thread=Dye(0x4c6870),Pear=Dye(0xc68145);
    M.Rod(Spool-Along*7,Spool+Along*7,1.53,1.53,Pear,20);
    for(double S:{-1.,1.}){
        V Cap=Spool+Along*(6.4*S);
        M.Rod(Cap,Cap+Along*S,3.45,3.2,Pear,22);
        M.Rod(Cap+Along*S,Cap+Along*S*1.05,1.8,1.8,Wool,16);
        M.Rod(Cap+Along*S*1.05,Cap+Along*S*1.1,.72,.7,Dye(0x512c1e),12);
    }
    for(int I=0;I<11;++I){
        V Start=Spool+Along*(-6.4+.52*I);
        M.Rod(Start,Start+Along*.52,2.18,2.05,I%3?Thread:Dye(0x3e595c),20);
    }
    const V Tail[]={{-9.2,-4,-2.7},{-9.2,-1.8,-4},{-8.6,.6,-7.94},
                    {-6.1,2,-7.94},{-2.4,1.4,-7.94},{.8,2.2,-7.94},{1.7,4,-7.94}};
    for(int I=1;I<int(UE_ARRAY_COUNT(Tail));++I)
        M.Rod(P+Tail[I-1],P+Tail[I],.21,.21,Thread,6);

    // A folded swatch brings the button holes above the front rim's sightline.
    V Fold=P+V(8.6,-1,-6.4);
    M.Box(Fold,{13,14,3.6},Dye(0x446367));
    M.Rod(Fold+V(-6.5,7,0),Fold+V(6.5,7,0),1.8,1.8,Dye(0x527476),16);
    auto Button=[&](V At,Color C,double Angle){
        M.Rod(At,At+SewingUp*.76,2.55,2.39,C,18);
        At+=SewingUp*.76;
        M.Rod(At,At+SewingUp*.15,1.96,1.85,C*.77f,18);
        for(int I=0;I<4;++I){
            V Hole=At+FRotator(0,Angle+90*I,0).Vector()*.87;
            M.Rod(Hole,Hole+SewingUp*.19,.32,.32,Dye(0x352122),7);
        }
    };
    Button(Fold+V(-3,-3,1.8),Wool,18);
    Button(Fold+V(3,-2,1.8),Gilt,44);
    Button(Fold+V(-.2,2.8,1.8),Dye(0xe26745),72);
}

void TinLid(Clay& M)
{
    const V Mid(0,14,0);
    TinBand(M,Mid,0,.54,3.9,3.9,Gilt,true);
    TinBand(M,Mid,.54,1.26,3.9,3,Enamel,true);
    TinBand(M,Mid,1.26,1.34,1.95,1.95,Gilt,true);
    TinBand(M,Mid,1.34,1.42,1.54,1.54,Enamel,true);
    M.Egg(Mid+V(0,13.8,.5),{4.4,1.5,.68},Gilt,16,8);
    // Rolled brass thumb catch, carried by the moving leaf.
    M.Box(Mid+V(0,14.38,-.83),{5.4,.52,2.6},Gilt);
    M.Rod(Mid+V(-2.7,14.68,-2.1),Mid+V(2.7,14.68,-2.1),.5,.5,Gilt,12);
    for(double S:{-1.,1.})
        M.Egg(Mid+V(S*1.48,14.68,-.76),{.32,.23,.32},Dye(0x90602b));

    // Painted oxeye daisy between sprays of leaves on the outer face.
    V Heart=Mid+SewingUp*1.45;
    for(double Side:{-1.,1.}){
        M.Rod(Heart,Heart+V(Side*13,0,0),.2,.12,Gilt);
        for(int I=0;I<3;++I)for(double S:{-1.,1.}){
            V Leaf=Heart+V(Side*(7+3*I),S*1.45,0);
            M.Egg(Leaf,{2.4,.89,.16},Dye(0xaab77a),10,5,FRotator(0,Side*S*46,0));
        }
    }
    for(int I=0;I<10;++I){
        FRotator R(0,I*36,0);
        M.Egg(Heart+R.Vector()*3.6,{2.42,.85,.24},Wool,12,6,R);
    }
    M.Egg(Heart,{2.1,2.1,.45},Gilt,14,6);

    // Under the lid, a tiny woolly stray with a red thread around its neck.
    TinBand(M,Mid,-.16,0,2.68,2.68,Dye(0x33545b),true);
    for(int I=-7;I<=7;++I)for(double S:{-1.,1.}){
        V A=Mid+V(I*2.14,S*10.6,-.19);
        M.Rod(A-V(.64,0,0),A+V(.64,0,0),.14,.14,Gilt,5);
    }
    const auto Ink=Dye(0x312729);
    for(double X:{-5.,-3.,1.2,3.2})
        M.Rod(Mid+V(X,-2,-.24),Mid+V(X-.5,-6,-.24),.63,.48,Ink);
    M.Egg(Mid+V(-1,0,-.24),{6,4,.2},Wool,18,8);
    for(int I=0;I<11;++I){
        double A=2*UE_PI*I/11;
        M.Egg(Mid+V(-1+5*FMath::Cos(A),3*FMath::Sin(A),-.26),{1.9,1.8,.18},Wool,10,5);
    }
    M.Egg(Mid+V(4.2,1,-.46),{1.1,3.7,.18},Dye(0xe64636),12,6,FRotator(0,-28,0));
    M.Egg(Mid+V(6.3,2,-.58),{2.75,2.8,.22},Ink,16,8);
    M.Egg(Mid+V(3.6,3.3,-.6),{2,.88,.2},Ink);
    M.Egg(Mid+V(7,2.5,-.8),V(.36),Wool);
}
}

void AWalker::PrepareWorkbox()
{
    const V P=WorkboxSpot(),Top=P-SewingUp*9,Hinge=P-V(0,14,0);
    Clay Stand,Tray,Lid;
    SewingStand(Stand,Top);
    Map.Block(XY(Top),54,38);
    Stand.Mount(Land->GetOwner(),Grain,Land);

    TinBand(Tray,P,-9,-8.2,3,3.8,Wool,true);
    TinBand(Tray,P,-8.2,-7.55,3.8,3.94,Gilt);
    TinBand(Tray,P,-7.55,-.55,3.94,3.8,Enamel);
    TinBand(Tray,P,-.55,-8.2,3.2,3.2,Gilt);
    TinBand(Tray,P,-.55,-.04,4,3.65,Gilt);
    TinBand(Tray,P,-.04,-.55,3.65,3.2,Gilt);
    for(double S:{-1.,1.})
        Tray.Rod(Hinge+V(8*S,0,0),Hinge+V(14*S,0,0),.96,.96,Gilt,12);
    Haberdashery(Tray,P);
    Tray.Mount(Land->GetOwner(),Grain,Land);

    TinLid(Lid);
    auto* Part=Lid.Mount(Land->GetOwner(),Grain,Land);
    Part->SetRelativeLocation(Hinge);
    Parts.Add(TEXT("WorkboxLid"),Part);
}

void AWalker::ShowWorkbox()
{
    Parts.FindChecked(TEXT("WorkboxLid"))->SetRelativeRotation(FRotator(0,0,-109*Ease(0,1,Day.Home.Lid)));
}
