#include "KitchenMenu.h"
#include "Garden.h"
#include "Clay.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"

namespace Farm
{
namespace
{
struct KitchenRect
{
    int X,Y,W,H;
    constexpr bool Contains(double U,double V0)const{
        return U>=X && U<X+W && V0>=Y && V0<Y+H;
    }
};
constexpr KitchenRect KitchenClose{320,116,128,48};
constexpr KitchenRect KitchenRow(int I){return {72,210+80*I,376,I==3?56:72};}
constexpr int KitchenTarget(double X,double Y)
{
    if(KitchenClose.Contains(X,Y))return -2;
    for(int I=0;I<4;++I)if(KitchenRow(I).Contains(X,Y))return I;
    return -1;
}
static_assert(KitchenTarget(384,140)==-2 && KitchenTarget(260,246)==0);
static_assert(KitchenTarget(260,326)==1 && KitchenTarget(260,406)==2 && KitchenTarget(260,478)==3);
static_assert(KitchenTarget(448,246)==-1 && KitchenTarget(260,282)==-1 && KitchenTarget(260,506)==-1);

struct KitchenCard
{
    AHUD& Hud;
    float S,X,Y;
    void Box(float U,float V0,float W,float H,uint32 C)const{
        Hud.DrawRect(Dye(C),X+U*S,Y+V0*S,W*S,H*S);
    }
    void Line(float A,float B,float C,float D,float Width,uint32 Tint)const{
        Hud.DrawLine(X+A*S,Y+B*S,X+C*S,Y+D*S,Dye(Tint),Width*S);
    }
    void Oval(float U,float V0,float W,float H,uint32 C)const{
        int N=FMath::Clamp(FMath::CeilToInt(2*H*S),4,32);
        for(int I=0;I<N;++I){
            float T=(2.f*I+1)/N-1,R=W*FMath::Sqrt(1-T*T);
            Box(U-R,V0-H+2*H*I/N,2*R,2*H/N+.25f,C);
        }
    }
    void Text(const FString& Words,float U,float V0,float Size,float Width,uint32 C)const{
        UFont* Font=GEngine->GetMediumFont();
        float W=0,H=0;
        Hud.GetTextSize(Words,W,H,Font,S*Size);
        float Fit=W>Width*S?Width*S/W:1.f;
        Hud.DrawText(Words,Dye(C),X+U*S-W*Fit/2,Y+V0*S-H*Fit/2,Font,S*Size*Fit);
    }
    void Root(int Type)const{
        // Three scarlet tips, a purple shoulder or a single golden bulb.
        for(int I=-1;I<=1;++I){
            int A=I*15,B=I?-14:-19;
            Line(I*5,0,A,B,4,0x345238);
            Oval(A,B,Type==1?10:7,8,I?0x3d633b:0x698335);
            Line(I*4,-5,A+I*4,B-4,1.6f,Type==2?0xee9a41:0xc1cf6b);
        }
        Line(-10,-6,10,-6,4,0x8a4227);
        Line(-9,-7,9,-7,1.3f,0xffe2a1);
        if(Type==0){
            for(int I:{-1,1,0}){
                int A=I*13,B=I?5:12;
                Line(A,B+9,A+4,B+15,2,0xfff5d5);
                Oval(A,B,10,11,0xfff5d5);
                Oval(A,B-2,10,9,0x8e203e);
                Oval(A-1,B-4,9,7,0xd9324a);
                Oval(A-4,B-6,3,2,0xffb7a1);
            }
        }else{
            bool Gold=Type==2;
            int W=Gold?17:22,H=Gold?16:13;
            Line(0,16,4,24,4,Gold?0xae481d:0xc9996b);
            Line(4,23,0,28,2,Gold?0xae481d:0xfff5d5);
            Oval(0,7,W,H,Gold?0x923c20:0xac7455);
            Oval(-2,6,W-2,H-1,Gold?0xf69013:0xfff5d5);
            Oval(-1,1,W-1,9,Gold?0xffbb25:0x924570);
            Oval(-8,-1,5,3,Gold?0xffeb8a:0xdb94ae);
            Line(7,14,13,12,1.5f,Gold?0xc46520:0xe3be94);
        }
    }
};
}

int KitchenHit(double X,double Y){return KitchenTarget(X,Y);}

void DrawKitchenMenu(AHUD& HUD,float Scale,float X0,float Y0,const Garden& Plot,int Selected,
                     const FString& UseKey,const FString& CloseKey)
{
    if(Scale<=0)return;
    const KitchenCard P{HUD,Scale,X0,Y0};
    constexpr uint32 Ink=0x35251c,Paper=0xffedc5,Brass=0xffc76a,Pine=0x1d403a;
    // Keep the hearth visible beside a hand-stitched leather cover.
    P.Box(48,101,424,506,0x1a100d);
    P.Box(48,94,424,506,0xa56235);
    P.Box(52,98,416,498,0x693922);
    P.Box(62,108,396,478,0x512c20);
    for(int I=0;I<33;++I)for(int Y:{103,591})P.Line(62+I*12,Y,69+I*12,Y+1,1.5f,0xe7ad6c);
    for(int I=0;I<39;++I)for(int X:{57,463})P.Line(X,112+I*12,X+1,119+I*12,1.5f,0xe7ad6c);
    P.Oval(88,141,9,9,Ink);
    P.Oval(88,139,7,7,0xc68a42);
    P.Oval(86,137,3,2,Brass);
    P.Text(TEXT("For the soup"),204,140,1.7f,196,Paper);
    P.Box(KitchenClose.X,KitchenClose.Y,KitchenClose.W,KitchenClose.H,Ink);
    P.Text(CloseKey+TEXT("    Close"),384,140,1.f,116,Paper);
    P.Text(TEXT("Add one bunch"),182,187,1.12f,208,Brass);
    P.Text(TEXT("Packed"),336,187,1.f,72,Paper);
    P.Text(TEXT("Left"),412,187,1.f,60,Paper);

    constexpr const TCHAR* Names[]={TEXT("Radishes"),TEXT("Turnips"),TEXT("Golden beets")};
    for(int I=0;I<4;++I){
        const KitchenRect R=KitchenRow(I);
        const int Count=I==3?Plot.Bunches:Plot.Produce[I];
        const bool Active=I==Selected && Count>0;
        const int Mid=R.Y+R.H/2;
        P.Box(R.X,R.Y+3,R.W,R.H,0x301c17);
        P.Box(R.X,R.Y,R.W,R.H,Active?Brass:Count?0xa56235:0x694532);
        P.Box(R.X+3,R.Y+3,R.W-6,R.H-6,Active?Pine:0x40251c);
        if(I==3){
            P.Text(TEXT("Add all"),182,Mid,1.28f,208,Active?Brass:Paper);
        }else{
            P.Box(78,R.Y+6,66,60,Count?0xf0cf8e:0x977658);
            KitchenCard{HUD,Scale,X0+111*Scale,Y0+Mid*Scale}.Root(I);
            if(!Count)HUD.DrawRect({.06f,.03f,.02f,.62f},X0+78*Scale,Y0+(R.Y+6)*Scale,66*Scale,60*Scale);
            P.Text(Names[I],222,Mid,1.12f,144,Active?Brass:Count?Paper:0xc4a88b);
        }
        P.Text(FString::FromInt(Count),336,Mid,1.18f,56,Count?Paper:0xc4a88b);
        P.Line(369,Mid-14,369,Mid+14,1.5f,0xa56235);
        P.Text(Count?FString::FromInt(I==3?0:Count-1):TEXT("-"),412,Mid,1.18f,56,Count?Brass:0xc4a88b);
    }
    P.Text(TEXT("Click to add or choose with arrows"),260,533,1.f,360,Paper);
    P.Text(UseKey+TEXT(" / Enter    Add to soup"),260,563,1.08f,360,Brass);
}
}
