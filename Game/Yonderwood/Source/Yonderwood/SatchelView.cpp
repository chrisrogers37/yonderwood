#include "SatchelView.h"
#include "Satchel.h"
#include "Clay.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"

namespace Farm
{
namespace
{
struct Patch
{
    int X,Y,W,H;
    constexpr bool Contains(double U,double V0)const{return U>=X&&U<X+W&&V0>=Y&&V0<Y+H;}
};
constexpr Patch Slot(int I,int Count){if(Count>12)return {140+156*(I%4),151+105*(I/4),119,101};return {140+156*(I%4),152+136*(I/4),144,124};}
constexpr Patch ClosePatch{936,76,204,44},InspectPatch{820,484,288,52};

constexpr int Hit(double X,double Y,int Count)
{
    if(ClosePatch.Contains(X,Y))return -2;
    if(Count>0&&InspectPatch.Contains(X,Y))return -3;
    for(int I=0;I<Count&&I<PackList::Capacity;++I)if(Slot(I,Count).Contains(X,Y))return I;
    return -1;
}
static_assert(Hit(190,482,13)==12);
static_assert(Hit(212,214,0)==-1&&Hit(212,214,1)==0&&Hit(284,214,2)==-1);
static_assert(Hit(680,350,8)==7&&Hit(212,486,8)==-1&&Hit(212,486,9)==8);
static_assert(Hit(368,486,11)==9&&Hit(524,486,11)==10&&Hit(680,486,11)==-1);
static_assert(Hit(964,510,0)==-1&&Hit(964,510,1)==-3&&Hit(1038,98,0)==-2);

struct Note
{
    const TCHAR *Title,*First,*Second;
};
Note Description(Pocket Item,int SeedType)
{
    switch(Item){
    case Pocket::Marigold:return {TEXT("Marigold"),TEXT("Golden petals from the"),TEXT("sunny meadow edge.")};
    case Pocket::Yarrow:return {TEXT("Yarrow"),TEXT("Flat white clusters over"),TEXT("feathery leaves.")};
    case Pocket::Chamomile:return {TEXT("Chamomile"),TEXT("A little like apples when"),TEXT("I rub the leaves together.")};
    case Pocket::Jar:return {TEXT("Borrowed jar"),TEXT("The potter's blue glaze."),TEXT("Right at the jug in the village.")};
    case Pocket::Flowers:return {TEXT("Flowers for Etta"),TEXT("These will fit the vase"),TEXT("out on the porch.")};
    case Pocket::Harvest:return {TEXT("Radishes"),TEXT("That peppery bite makes"),TEXT("the tip of my nose itch.")};
    case Pocket::Turnips:return {TEXT("Turnips"),TEXT("Cool and smooth where"),TEXT("I brush the soil away.")};
    case Pocket::GoldenBeets:return {TEXT("Golden beets"),TEXT("They smell of rain and leave"),TEXT("gold on my fingertips.")};
    case Pocket::Berries:return {TEXT("Wild berries"),TEXT("My fingers are stained."),TEXT("Granny will know where I've been.")};
    case Pocket::Jam:return {TEXT("Berry jam"),TEXT("Just enough to spread"),TEXT("on the heel of my bread.")};
    case Pocket::Seeds:
        if(SeedType==0)return {TEXT("Radish seeds"),TEXT("Granny drew the radishes"),TEXT("right down to the white tips.")};
        if(SeedType==1)return {TEXT("Turnip seeds"),TEXT("Granny painted the turnip"),TEXT("with a purple crown.")};
        return {TEXT("Golden beet seeds"),TEXT("Granny drew a golden beet"),TEXT("like the one in our soup.")};
    case Pocket::Lunch:return {TEXT("Packed lunch"),TEXT("A good spot outside,"),TEXT("then I'll untie the cloth.")};
    case Pocket::Water:return {TEXT("Watering can"),TEXT("Sections I can still water"),TEXT("14 when the can is full.")};
    default:return {TEXT("Empty satchel"),TEXT("There's room here for"),TEXT("what I gather on my walk.")};
    }
}

// Small gouache shapes in local coordinates, shared by pocket and detail art.
struct Brush
{
    AHUD& Hud;
    float S,X,Y;
    Brush At(float U,float V0,float Zoom=1)const{return {Hud,S*Zoom,X+U*S,Y+V0*S};}
    void Box(float U,float V0,float W,float H,uint32 C)const{
        Hud.DrawRect(Dye(C),X+S*U,Y+S*V0,W*S,H*S);
    }
    void Stroke(float A,float B,float C,float D,float W,uint32 Tint)const{
        Hud.DrawLine(X+S*A,Y+S*B,X+S*C,Y+S*D,Dye(Tint),W*S);
    }
    void Oval(float U,float V0,float W,float H,uint32 C)const{
        // Horizontal bands keep both the tiny seeds and the big crock opaque.
        const int N=FMath::Clamp(FMath::CeilToInt(H*S),3,32);
        for(int I=0;I<N;++I){
            float T=(2.f*I+1)/N-1,R=W*FMath::Sqrt(1-T*T);
            Box(U-R,V0-H+2*H*I/N,2*R,2*H/N+.28f,C);
        }
    }
    void Label(const FString& Words,float U,float V0,float Size,float Width,uint32 C)const{
        UFont* Font=GEngine->GetMediumFont();
        float A=0,B=0;
        Hud.GetTextSize(Words,A,B,Font,S*Size);
        float Fit=A>Width*S?Width*S/A:1.f;
        Hud.DrawText(Words,Dye(C),X+U*S-A*Fit/2,Y+V0*S-B*Fit/2,Font,S*Size*Fit);
    }
    void Bloom(float U,float V0,float Zoom,uint32 C)const{
        Brush P=At(U,V0,Zoom);
        for(int I=0;I<10;++I){
            float A=.62832f*I,DX=FMath::Cos(A),DY=FMath::Sin(A);
            P.Stroke(DX*3,DY*3,DX*11,DY*11,4,C);
        }
        P.Oval(0,0,5,5,0xba561a);
        P.Oval(-.5f,-1,4,4,0xffbb22);
        P.Oval(-2,-2,1.5f,1,0xffeb8a);
    }
    void Art(Pocket Item,int SeedType)const;
};

void Brush::Art(Pocket Item,int SeedType)const
{
    constexpr uint32 Leaf=0x355936,Green=0x779539,Flax=0xffdf98,Thread=0xa4472f;
    switch(Item){
    case Pocket::Chamomile:
    case Pocket::Marigold:
    case Pocket::Yarrow:
    case Pocket::Flowers:{
        const bool Herb=Item==Pocket::Chamomile;
        for(int I=-2;I<=2;++I){
            Stroke(-I*3,30,I*10,-17+I*I*2,2.6f,I%2?Green:Leaf);
            for(int J=0;J<3;++J){
                int A=I*4,B=10-J*5;
                Stroke(A,B,A+(I<0?-10:10),B-8,Herb?1.7f:5.f,J%2?Leaf:Green);
            }
        }
        if(Item==Pocket::Yarrow){
            for(int I=-3;I<=3;++I){
                Stroke(0,7,I*7,-19,1.6f,Green);
                Bloom(I*7,-19+I%2*3,.43f,0xfbf1dc);
            }
        }else if(Item==Pocket::Marigold){
            for(int I=-1;I<=1;++I)Bloom(I*16,-21+I*I*10,1.1f,0xef8118);
        }else{
        Bloom(-18,-10,.9f,Herb?0xfffaea:0x7171d9);
        Bloom(0,-21,1,0xfff8dd);
        Bloom(18,-12,1,Herb?0xffffff:0xe9572c);
        Bloom(4,-4,.84f,Herb?0xfffdf6:0x879aff);
        Bloom(-10,1,.64f,0xffffff);
        }
        Stroke(-8,16,8,14,5,Thread);
        Stroke(-7,15,7,13,1.3f,Flax);
        Stroke(1,15,13,23,2,Thread);
        break;}
    case Pocket::Jar:
    case Pocket::Jam:{
        const bool Jar=Item==Pocket::Jar;
        if(Jar)for(int I:{-1,1}){
            Oval(I*21,-4,10,12,0x173e46);
            Oval(I*21,-4,6,8,0xcda260);
        }
        Box(-14,-20,28,47,Jar?0x104955:0x672f4c);
        Oval(0,4,23,24,Jar?0x124e56:0x56253e);
        Oval(-3,3,19,22,Jar?0x218584:0x9a3356);
        Box(-22,-4,44,2,Flax); Box(-21,12,42,2,Flax);
        for(int I=-1;I<=1;++I){
            Stroke(I*13-3,1,I*13+3,7,8,Flax);
            Oval(I*13,4,2,2,Thread);
        }
        Box(-16,-27,32,8,0xffedc2);
        for(int I=-2;I<=2;++I)Stroke(I*6,-26,I*8,-18,3,Thread);
        Box(-17,-24,34,2,0x85432d);
        Oval(-13,-10,3,4,0xaed8bb);
        break;}
    case Pocket::Harvest:
        // A little bunch of scarlet radishes with ivory tips.
        for(int I=-1;I<=1;++I){
            Stroke(I*13,3,I*22,-21,3,Leaf);
            Oval(I*21,-21,7,9,I?Green:Leaf);
            Oval(I*14,-15,7,6,I?Leaf:Green);
            Stroke(I*13,-8,I*22,-24,1.5f,0xbcc676);
        }
        Stroke(-17,-9,17,-9,4,Thread);
        Stroke(-16,-10,16,-10,1,Flax);
        for(int I:{-1,1,0}){
            int A=I*16,B=I?5:13;
            Stroke(A,B+10,A+5,B+18,2,0xffefc8);
            Oval(A,B,12,13,0xffefc8);
            Oval(A,B-3,12,11,0x8e203e);
            Oval(A-2,B-5,10,9,0xd9324a);
            Oval(A-5,B-8,3,2,0xffad93);
        }
        break;
    case Pocket::Turnips:
        for(int I=-1;I<=1;++I){
            Oval(I*18,I?-19:-23,11,10,I?0x486f45:Green);
            Stroke(0,-3,I*23,-24,2,0xc8c677);
        }
        Stroke(0,20,-4,28,5,0xc9996b);
        Stroke(-4,27,2,32,2,0xfff5d5);
        Oval(0,8,26,17,0xa66248);
        Oval(-1,7,25,17,0xe3be94);
        Oval(-4,7,22,15,0xfff5d5);
        Oval(0,1,25,12,0x643459);
        Oval(-3,-1,21,10,0x995378);
        Oval(-12,-4,6,3,0xdb94ae);
        Stroke(9,16,16,14,1.5f,0xc9996b);
        break;
    case Pocket::GoldenBeets:
        for(int I=-1;I<=1;++I){
            Oval(I*16,I?-20:-23,7,11,I?0x426433:Leaf);
            Stroke(I*4,-4,I*17,-27,2,0xea9a43);
        }
        Stroke(0,19,5,28,5,0xae481d);
        Stroke(5,27,2,33,2,0xae481d);
        Oval(0,7,20,19,0x923c20);
        Oval(-1,6,18,18,0xde7923);
        Oval(-4,4,15,15,0xffb52c);
        Oval(-9,0,5,4,0xffea92);
        Stroke(-4,11,5,10,2,0xe77e20);
        Stroke(4,16,12,13,2,0xbf5518);
        Stroke(-11,16,-5,17,1.5f,Flax);
        break;
    case Pocket::Berries:
        Stroke(-18,14,13,-27,3,Leaf);
        Oval(-9,-16,13,5,Green); Oval(16,-12,10,6,Leaf);
        for(int I=0;I<6;++I){
            int A=(I%3)*17-19+(I/3)*6,B=I/3*16+I%2*3-4;
            Oval(A,B,10,10,0x412744); Oval(A-1,B-2,8,7,I%2?0x714074:0x96355a);
            Oval(A-4,B-5,3,2,0xf0aec2);
        }
        break;
    case Pocket::Lunch:
    case Pocket::Seeds:{
        const bool Bag=Item==Pocket::Seeds;
        int R=Bag?19:30;
        Oval(0,7,R,20,0xbf7940);
        Oval(-2,4,R-2,19,0xffe6ae);
        if(!Bag){
            for(int I=-1;I<=1;++I)Stroke(I*7,-10,I*10,20,2,Thread);
            Stroke(-R+2,5,R-2,5,3,Thread);
        }
        Stroke(-10,-25,4,-11,10,Flax); Stroke(11,-25,-3,-11,10,0xe8bc76);
        Box(-9,-16,18,4,Thread);
        if(Bag){
            const Pocket Crop=SeedType==0?Pocket::Harvest:SeedType==1?Pocket::Turnips:Pocket::GoldenBeets;
            At(-1,6,.46f).Art(Crop,SeedType);
            for(int I=0;I<4;++I)Oval(12+I*5,22-I%2*6,3,2,0x754322);
        }
        break;}
    case Pocket::Water:
        Oval(0,-9,19,19,0x2d5760); Oval(0,-9,15,15,0xb3d2c6);
        Stroke(-11,15,-35,-11,8,0x346872);
        Stroke(-40,-6,-30,-16,5,0x163f4b);
        Box(-17,-6,39,29,0x25525d); Box(-12,-6,24,29,0x548e92);
        Box(-8,-4,5,25,0x91bdb4);
        Box(-19,-7,43,4,0xf8ba59); Box(-18,21,41,4,0xd19742);
        break;
    case Pocket::None:
        Stroke(-20,22,17,-24,2,Leaf);
        for(int I=-1;I<=1;++I){
            Stroke(I*9-2,-I*11,I*9-14,-I*11-12,5,Green);
            Stroke(I*9,-I*11,I*9+16,-I*11+1,5,Leaf);
        }
        break;
    }
}
}

int SatchelHit(double X,double Y,int Count){return Hit(X,Y,Count);}

void DrawSatchel(AHUD& HUD,float Scale,float X0,float Y0,const PackList& List,int Selected,
                 const FString& UseKey,const FString& CloseKey,int SeedType)
{
    if(Scale<=0)return;
    const Brush P{HUD,Scale,X0,Y0};
    constexpr uint32 Ink=0x35251c,Paper=0xffedc5,Brass=0xffc76a,Pine=0x1d403a;
    const int Count=FMath::Clamp(List.Count,0,PackList::Capacity);
    const int Index=Count?FMath::Clamp(Selected,0,Count-1):0;
    const Pocket Current=Count?List.Items[Index]:Pocket::None;
    const Note Detail=Description(Current,SeedType);

    HUD.DrawRect({.005f,.009f,.007f,.62f},0,0,1280*Scale+2*X0,720*Scale+2*Y0);
    // Bound hide, saddle stitching and a pair of brass rivets.
    P.Box(104,51,1072,632,0x1a100d);
    P.Box(105,40,1070,632,0x452319);
    P.Box(111,46,1058,620,0xa56235);
    P.Box(114,50,1052,612,0x693922);
    P.Box(127,63,1026,594,0x512c20);
    P.Box(128,64,1024,69,0x7f4125);
    P.Box(128,132,1024,3,0x301c17);
    for(int I=0;I<86;++I){
        P.Stroke(128+I*12,56,135+I*12,57,1.6f,0xe7ad6c);
        P.Stroke(128+I*12,655,135+I*12,656,1.6f,0xe7ad6c);
    }
    for(int I=0;I<49;++I)for(int X:{120,1160})P.Stroke(X,65+12*I,X+1,72+12*I,1.6f,0xe7ad6c);
    for(int X:{155,908}){
        P.Oval(X,100,10,10,Ink); P.Oval(X,98,8,8,0xc68a42); P.Oval(X-2,95,4,3,Brass);
    }
    P.Label(TEXT("My satchel"),288,97,1.88f,214,Paper);
    P.Box(ClosePatch.X,ClosePatch.Y,ClosePatch.W,ClosePatch.H,Ink);
    P.Label(CloseKey+TEXT("  /  Esc     Close"),1038,98,1.08f,184,Paper);

    for(int I=0;I<(Count>12?16:12);++I){
        const Patch R=Slot(I,Count);
        Brush Cell=P.At(R.X,R.Y,Count>12?.81f:1.f);
        bool Active=I<Count&&I==Index;
        Cell.Box(0,3,144,124,0x301c17);
        Cell.Box(0,0,144,124,Active?Brass:0x965932);
        Cell.Box(3,3,138,118,Active?Pine:0x40251c);
        if(I<Count){
            Cell.Box(6,6,132,85,Active?0xf0cf8e:0xd7ac72);
            Cell.At(72,48,1.14f).Art(List.Items[I],SeedType);
            Cell.Label(Description(List.Items[I],SeedType).Title,72,106,1.f,128,Active?Brass:Paper);
            Cell.Box(108,6,30,23,Ink);
            Cell.Label(FString::FromInt(List.Quantities[I]),123,17,1,26,Paper);
        }else{
            Cell.Box(4,45,136,75,0x6b3925);
            Cell.Box(4,45,136,4,0x8c4d2c);
            for(int J=0;J<11;++J)Cell.Stroke(10+J*11,54,16+J*11,55,1.5f,0xbf7f4c);
        }
    }
    P.Box(784,155,356,396,Ink);
    P.Box(784,152,356,396,0xdcae6c);
    P.Box(789,157,346,386,Paper);
    P.Oval(964,260,98,88,0xefd29b);
    P.At(964,262,2.5f).Art(Current,SeedType);
    P.Label(Detail.Title,964,377,1.62f,314,Ink);
    if(Current==Pocket::Water)
        P.Label(FString::Printf(TEXT("%s  ·  %d"),Detail.First,List.Quantities[Index]),964,416,1.12f,318,Ink);
    else P.Label(Detail.First,964,416,1.12f,318,Ink);
    P.Label(Detail.Second,964,444,1.12f,318,Ink);
    if(Count){
        P.Box(InspectPatch.X,InspectPatch.Y,InspectPatch.W,InspectPatch.H,Pine);
        P.Label(TEXT("Inspect in hand"),964,510,1.26f,264,Paper);
        P.Label(TEXT("Arrow keys or click to select"),444,606,1.14f,570,Paper);
        P.Label(UseKey+TEXT("  /  Enter     Inspect in hand"),964,606,1.1f,354,Brass);
    }else P.Label(TEXT("Nothing packed yet"),640,606,1.18f,660,Paper);
}
}
