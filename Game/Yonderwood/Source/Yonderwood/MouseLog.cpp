#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
const FName MouseBody(TEXT("RoadMouse")),MouseHead(TEXT("RoadMouseHead"));
const V LogUp(0,0,1),LogFront(0,1,0);

// X runs down the slope. Angle starts at the crown and increases toward the road.
void HollowTimber(Clay& M,V Spot)
{
    const Color Bark=Dye(0x584436),Wood=Dye(0xa5794d),Dark=Dye(0x301d18);
    const double Slope=(Valley::Height(XY(Spot)+Point(94,0))-Valley::Height(XY(Spot)-Point(94,0)))/188;
    auto Axis=[&](double X){return V(X,0,Slope*X-40);};
    auto Shell=[&](double X,double Degrees,double R=40.){
        double A=Degrees*UE_PI/180.;
        double Wear=Ease(14,56,FMath::Abs(X));
        R+=Wear*(1.6*FMath::Sin(9*A+X*.04)+1.2*FMath::Sin(15*A-X*.02));
        if(FMath::Abs(X)==94)X+=4*FMath::Sin(7*A)+2*FMath::Cos(13*A);
        return Axis(X)+V(0,FMath::Sin(A),FMath::Cos(A))*R;
    };
    FRandomStream G(972);
    const double Sections[]={-94,-74,-51,-31,-16,-8,0,8,16,31,51,74,94};
    for(int I=0;I<36;++I){
        double A=10*I-5,B=A+10;
        Color Strip=Bark*G.FRandRange(.7f,1.36f);
        for(int J=1;J<UE_ARRAY_COUNT(Sections);++J){
            double X=Sections[J-1],Y=Sections[J];
            if(I<4&&X>=-16&&Y<=16)continue;
            V Start=Shell(X,A),End=Shell(Y,A);
            M.Quad(Start,End,Shell(Y,B),Shell(X,B),Lumber(Strip*G.FRandRange(.81f,1.16f),End-Start));
            if(I<13&&(X>=16||Y<=-16)){
                M.Rod(Start,End,.62,.78,Dye(0x43291f),5);
                if(G.FRand()<.48)M.Rod(Shell(X,A+2),Shell(Y,A+3),1.45,.36,Strip*1.4f,6);
            }
        }
        // Broken ends with a dark, recessed core and bands of exposed sapwood.
        for(double S:{-1.,1.}){
            double L=S>0?A:B,R=S>0?B:A;
            auto Band=[&](double Inner,double Outer,Color Hue){
                M.Quad(Shell(S*94,L,Inner),Shell(S*94,R,Inner),Shell(S*94,R,Outer),Shell(S*94,L,Outer),Hue);
            };
            Band(36,40,Bark);
            Band(34,36,Dye(0xd5a972));
            Band(28,34,Wood);
            Band(27,28,Dye(0x77432a));
            Band(19,27,Wood*.74f);
            V P=Shell(S*94,L,19),Q=Shell(S*94,R,19),Depth(S*25,0,0);
            M.Quad(P,P-Depth,Q-Depth,Q,Dark);
            M.Tri(Axis(S*69),Q-Depth,P-Depth,Dye(0x1f1411));
            // Drying cracks taper out from the hollow into the end grain.
            if((I+(S<0?3:0))%7==1){
                const V Offset(S*.28,0,0);
                const V Tip=Shell(S*94,L,31+I%5)+Offset;
                M.Tri(P+Offset,FMath::Lerp(P,Q,.43)+Offset,Tip,Dark);
            }
        }
    }

    // Bridge the rectangular break in the bark to an oval knot. Line the well
    // all the way down so there is no view of the ground through the opening.
    auto Lip=[&](Point P,Point Q){
        auto Rim=[&](Point E,double Scale){
            Point D=E.GetSafeNormal()*Scale;
            return Shell(13*D.X,15+14*D.Y,41);
        };
        V A=Rim(P,1),B=Rim(Q,1),C=Rim(P,1.16),D=Rim(Q,1.16);
        M.Quad(Shell(P.X*16,15+P.Y*20),Shell(Q.X*16,15+Q.Y*20),D,C,Lumber(Bark,B-A));
        M.Quad(C,D,B,A,Wood*G.FRandRange(.84f,1.25f));
        V Drop(0,8,32);
        M.Quad(A,B,B-Drop,A-Drop,Dark);
        M.Tri(V(0,2,-34),A-Drop,B-Drop,Dye(0x190f0c));
    };
    for(int I=0;I<4;++I){
        double U=I*.5-1,W=U+.5;
        Lip({U,-1},{W,-1});
        Lip({1,U},{1,W});
        Lip({-U,1},{-W,1});
        Lip({-1,-U},{-1,-W});
    }

    // Irregular islands of moss follow the bark down to the damp side.
    for(Point Patch:{Point(-51,12),Point(65,-6),Point(74,62),Point(-34,96),Point(28,111)}){
        for(int I=0;I<36;++I){
            V P=Shell(Patch.X+G.FRandRange(-21,21),Patch.Y+G.FRandRange(-14,14));
            double R=G.FRandRange(3,8);
            // Low, damp cushions with a paler edge on the exposed crown.
            const uint32 Moss=Patch.Y>48?0x48532b:I%3?0x687437:0x889052;
            M.Egg(P,{R*1.4,R,R*.56},Surface(Dye(Moss,G.FRandRange(.61f,1.29f)),.5f),7,4);
        }
    }
    for(double S:{-1.,1.})for(int I=0;I<20;++I){
        Point P=XY(Spot)+Point(I*10-95,S*G.FRandRange(17,36));
        double R=G.FRandRange(10,19);
        Color Moss=Surface(Dye(I%3?0x647831:0x89913c,G.FRandRange(.65f,1.14f)),.5f);
        M.Egg(Valley::At(P,-2)-Spot,{R*1.4,R,R*.73},Moss,10,5);
    }
    V Stub=Shell(-67,-16,56);
    M.Rod(Shell(-60,-11,31),Stub,12,7,Bark,12);
    M.Rod(Stub,Stub+LogUp*1.2,6,5.7,Wood,12);
    for(int I=0;I<4;++I){
        V P=Shell(-80+I*10,52+I*13,42);
        double R=7+I%2*3;
        M.Egg(P,{R,R,2.1},Dye(0xf6d998),12,5);
        M.Egg(P+LogUp*1.1,{R*.93,R*.94,2.6},Dye(I%2?0x984726:0xb46731),12,6);
        M.Egg(P+LogUp*2.6,{R*.64,R*.68,1.5},Dye(0x70351e),10,4);
    }
    for(Point Nut:{Point(-22,8),Point(24,16),Point(32,7),Point(31,20)}){
        V P=Shell(Nut.X,Nut.Y,43);
        V Stem=FRotator(37,Nut.X*8,0).Vector();
        M.Egg(P,{3.1,3.2,3.4},Dye(0xcf772c),12,7);
        M.Rod(P+Stem*1.8,P+Stem*3.7,3.25,2.2,Dye(0x784426),12);
        M.Rod(P+Stem*3,P+Stem*5.3,.69,.35,Dye(0x5c3920));
    }
}

void Dormouse(Clay& Body,Clay& Head)
{
    const Color Coat=Dye(0xc87730),Cream=Dye(0xffdfa0),Rose=Dye(0xd87f67),Eye=Dye(0x241413);
    Body.Egg({0,-1,-2},{6.3,5.8,10},Coat,16,10);
    Body.Egg({0,3,-1},{5.1,3.3,7.3},Cream,14,8);
    Head.Egg({0,0,0},{6.8,6.4,6},Coat,20,12);
    for(double S:{-1.,1.}){
        V Paw(4*S,9,-2.4);
        Body.Rod({4*S,1,1},Paw,2.1,1.15,Coat,10);
        Body.Egg(Paw,{1.8,1.9,1.3},Dye(0xf0ae80));
        for(int I=-1;I<=1;++I)
            Body.Egg(Paw+V(I*.84,1.25,-.23),{.5,1.13,.63},Dye(0xfac29b),8,5);
        V Ear(5.4*S,-1,4.6);
        Head.Egg(Ear,{3.2,1.47,3.45},Dye(0x965124),14,9);
        Head.Egg(Ear+LogFront*.68,{2.46,.98,2.74},Rose,14,8);
        Head.Egg({S*2.45,3.7,-2.05},{3.6,3.15,2.73},Cream,13,8);
        V Pupil(S*3.7,4.92,1.2);
        Head.Egg(Pupil,{1.48,1.42,1.58},Dye(0x643519),14,8);
        Head.Egg(Pupil+LogFront*.4,{1.38,1.32,1.41},Eye,14,8);
        Head.Egg(Pupil+V(-.25,1.54,.53),{.36,.29,.36},Dye(0xfffce7),8,5);
        for(int I=-1;I<=1;++I){
            V Root(3.37*S,6.36,-1.55+I*.41);
            Head.Rod(Root,{S*(11.8-I*I),7.4,-1+I*2.37},.155,.055,Dye(0xffedc6),5);
        }
    }
    Head.Egg({0,5.17,-.48},{2.52,2.43,1.84},Dye(0xe9ac60),12,7);
    Head.Egg({0,7.42,-.93},{1.15,.91,.85},Dye(0x723631),12,7);
}
}

void AWalker::MouseLog()
{
    Clay Log,Body,Head;
    Log.Joinery=true;
    HollowTimber(Log,MouseSpot());
    Log.Mount(Land->GetOwner(),Grain,Land)->SetRelativeLocation(MouseSpot());
    Map.Block(XY(MouseSpot()),184,72);
    Dormouse(Body,Head);
    auto* Mouse=Body.Mount(Land->GetOwner(),Lit,Land);
    Parts.Add(MouseBody,Mouse);
    Parts.Add(MouseHead,Head.Mount(Land->GetOwner(),Lit,Mouse));
    ShowMouseLog();
}

void AWalker::ShowMouseLog()
{
    double T=Day.Road.MouseAge;
    auto* Mouse=Parts.FindChecked(MouseBody).Get();
    double Rise=Ease(.42,1.05,T)*(1-Ease(2.5,3.2,T));
    Mouse->SetRelativeLocation(MouseSpot()+V(0,3+7*Rise,-28+27*Rise));
    Mouse->SetVisibility(Rise>0,true);
    if(Rise<=0)return;
    // Rest the paws on the lip while the nose follows a scent, then duck.
    double Turn=-18+34*Ease(1.12,1.73,T)-19*Ease(2.05,2.49,T);
    double Sniff=FMath::Sin((T-1.05)*22)*Ease(.94,1.2,T)*(1-Ease(2.25,2.52,T));
    Parts.FindChecked(MouseHead)->SetRelativeLocationAndRotation(
        {0,2+Sniff*.34,8+Sniff*.26},FRotator(4*Sniff,Turn,-29-4*Sniff));
}
