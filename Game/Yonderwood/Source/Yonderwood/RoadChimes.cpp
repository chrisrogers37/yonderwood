#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const V ChimeUp(0,0,1);
struct Pendant
{
    FName Key;
    double X, Lip;
    uint32 Glaze;
};
const Pendant Bells[]={
    {TEXT("RoadChimeOuter"),-44,5,0x52745d},
    {TEXT("RoadChimeOchre"),-22,-2,0xd18b38},
    {TEXT("RoadChime"),0,-9,0x246f70},
    {TEXT("RoadChimeRed"),22,-3,0xab4d34},
    {TEXT("RoadChimeTip"),44,3,0x6f844e}
};

V Bough(double X){return {X,0,54+.064*X};}

// A cut hazel pole bedded in the fork and lashed at the heel.
void ChimeStand(Clay& M,V Origin,Point Foot)
{
    FRandomStream G(9081);
    const Color Bark=Dye(0x75513b),Heart=Dye(0xc48750),Flax=Dye(0xbb8751);
    const V Base=Valley::At(Foot,-8)-Origin,Knee(-76,4,-52),Fork(-71,1,28);
    auto Limb=[&](V A,V B,double R,double End){
        const V Axis=(B-A).GetSafeNormal();
        V U,W;
        Axis.FindBestAxisVectors(U,W);
        W=Axis^U;
        for(int I=0;I<13;++I){
            auto Edge=[&](int J){
                double T=2*UE_PI*J/13;
                return (U*FMath::Cos(T)+W*FMath::Sin(T))*(1.+.058*FMath::Sin(5*T));
            };
            V P=Edge(I),Q=Edge(I+1);
            Color Tint=Lumber(Bark*G.FRandRange(.73f,1.34f),Axis);
            M.Quad(A+P*R,A+Q*R,B+Q*End,B+P*End,Tint);
            M.Tri(A,A+Q*R,A+P*R,Bark);
            M.Tri(B,B+P*End,B+Q*End,Heart);
            if(I%3){
                V Start=FMath::Lerp(A+P*R,B+P*End,G.FRandRange(.03,.41));
                M.Rod(Start,B+P*End,.47,.12,Tint*.55f,5);
            }
        }
    };
    Limb(Base,Knee+ChimeUp*2,11,7.8);
    Limb(Knee-ChimeUp*2,Fork+ChimeUp*3,7.9,6.8);
    Limb(Fork,V(-79,7,62),5.7,3.9);
    Limb(Fork,V(-67,-8,59),5.3,3.6);
    Limb(Bough(-95),Bough(59),5.9,3.6);
    Limb(Bough(57),V(70,3,65),3.6,2.1);
    Limb(Knee+V(0,0,18),V(-90,-4,-21),4.3,3.2);
    // Two turns of binding at each end of a split hazel splint. Stay
    // below the fork and on the road face of the pole, clear of the bells.
    const V Splint=Knee+V(0,-7.4,11);
    const V Along=(Fork-Knee).GetSafeNormal();
    M.Rod(Splint,Splint+Along*39,2.9,2.3,Lumber(Heart,Along),6);
    for(double Height:{15.,16.5,42.,43.5}){
        V P=Knee+Along*Height-V(0,1.5,0);
        M.Rod(P,P+Along*1.35,9.25,9.1,Flax,14);
    }
    for(int I=0;I<4;++I){
        double X=-78+I*1.8;
        M.Rod(Bough(X),Bough(X+1.7),6.6,6.6,Flax,14);
        V A(-76+I*1.3,0,41+I*1.2);
        V Front=A+V(8,-11,-2),Back=A+V(-3,10,1);
        M.Rod(Back,Front,.81,.81,Flax);
        M.Rod(Front,A+V(13,0,8),.81,.81,Flax);
        M.Rod(Back,A+V(-10,0,8),.81,.81,Flax);
    }
    for(const Pendant& Bell:Bells){
        double R=4.72-.015*Bell.X;
        V P=Bough(Bell.X);
        for(double Side:{-1.,1.}){
            V Mid=P+V(.64*Side,0,0);
            M.Rod(Mid-V(.56,0,0),Mid+V(.56,0,0),R,R+.09,Flax,16);
        }
        V Knot=P-ChimeUp*(R+.71);
        M.Egg(Knot,{1.7,1.5,1.65},Flax);
        M.Rod(Knot,Knot+V(1.78,-.7,-5.5),.52,.31,Flax);
    }
    // Pale crusts on the damp side and a few stones wedged into the turf.
    for(V Patch:{Knee+V(0,-7,5),Fork+V(0,-6,-3),Bough(-39),Bough(31)}){
        for(int I=0;I<18;++I){
            V P=Patch+V(G.FRandRange(-3,3),0,G.FRandRange(-7,7));
            if(Patch.Z>40)P=Patch+V(G.FRandRange(-8,8),G.FRandRange(-2,1),3.95-.012*Patch.X);
            M.Egg(P,{G.FRandRange(1.,2.9),1.3,G.FRandRange(.9,2.4)},
                  Surface(Dye(I%3?0x939951:0xb9b572,G.FRandRange(.6f,1.15f)),.5f),7,4);
        }
    }
    for(int I=0;I<8;++I){
        Point P=Foot+Point(14,0).GetRotated(I*45.);
        M.Egg(Valley::At(P,-2)-Origin,{G.FRandRange(7.,12.),8,G.FRandRange(6.,13.)},
              Surface(Dye(0x837566,G.FRandRange(.64f,1.19f)),.5f));
    }
}

// Throw the outside, roll the lip under and return up the inside of the bell.
// A wandering rim and a patch missed by the dip leave the red body showing.
void SlipBell(Clay& M,int Index,double Length)
{
    const Color Glaze=Dye(Bells[Index].Glaze),Red=Dye(0xb76439),Cream=Dye(0xf1cf95);
    const Color Ink=Dye(0x263c38),Cord=Dye(0xa87d48);
    const V Lip=-ChimeUp*Length;
    struct Ring { double R,H; Color C; };
    const Ring Profile[]={
        {0,19,Glaze},{3,19,Glaze},{5.9,17.6,Ink},{7.4,15.4,Glaze},
        {7.8,13.8,Cream},{7.8,6.3,Glaze},{8.2,5.4,Cream},{8.9,3.1,Glaze},
        {9.65,2.1,Ink},{9.63,1,Cream},{9.25,0,Red},{8.48,.1,Red},
        {6.74,5.6,Red*.64f},{6.29,14,Red*.4f},{0,17,Red*.27f}
    };
    for(int I=0;I<32;++I){
        auto Rim=[&](int J,Ring Band){
            double A=J*UE_PI/16;
            double H=Band.H+Band.R*.036*FMath::Sin(3*A+Index);
            double R=Band.R*(1+.012*FMath::Cos(5*A+Index));
            return Lip+V(R*FMath::Cos(A),R*FMath::Sin(A),H);
        };
        for(int K=1;K<UE_ARRAY_COUNT(Profile);++K){
            Ring A=Profile[K-1],B=Profile[K];
            V P=Rim(I,A),Q=Rim(I+1,A),R=Rim(I+1,B),S=Rim(I,B);
            // A darker pool of glaze sits just above the turned lip.
            const double Angle=I*UE_PI/16;
            const double Run=K==8?.31*Ease(.15,1,FMath::Sin(3*Angle+Index)):0.;
            Color C=B.C*float(1+.15*FMath::Sin(Angle+Index)-Run);
            if(A.R==0)M.Tri(P,S,R,C);
            else if(B.R==0)M.Tri(P,S,Q,C);
            else if(I==21+Index&&K==9){M.Tri(P,S,R,Red);M.Tri(P,R,Q,C);}
            else M.Quad(P,S,R,Q,C);
        }
    }
    // The cream diamonds and iron-red dots repeat the borrowed jar's slip.
    for(int I=0;I<8;++I){
        double A=I*UE_PI/4;
        V N(FMath::Cos(A),FMath::Sin(A),0),T=ChimeUp^N;
        V P=Lip+N*7.96+ChimeUp*(10+.28*FMath::Sin(3*A+Index));
        V Side=P-N*.36;
        M.Tri(Side-T*2.25,P-ChimeUp*3,P+ChimeUp*3,Cream);
        M.Tri(P-ChimeUp*3,Side+T*2.25,P+ChimeUp*3,Cream);
        M.Egg(P,{.71,.71,.82},Index==3?Ink:Red,8,5);
    }
    M.Rod(V::ZeroVector,Lip-ChimeUp*8,.52,.42,Cord);
    M.Egg(Lip+ChimeUp*21,{2.7,2.7,2.55},Ink);
    M.Egg(Lip+ChimeUp*24,{1.65,1.65,1.5},Cream);
    M.Egg(Lip-ChimeUp*2,{3.1,3.1,3.85},Red,12,7);
    if(Index!=2){
        M.Egg(Lip-ChimeUp*8,{1.8,1.8,3},Glaze);
        return;
    }
    // One tiny fish hangs in place of a bead.
    const V Fish=Lip-ChimeUp*11;
    M.Egg(Fish,{7,2.1,3.6},Glaze,16,8);
    M.Rod(Fish+V(-5,0,0),Fish+V(-10,0,0),.88,3.7,Ink,4);
    for(double Sign:{-1.,1.}){
        V Eye=Fish+V(4,Sign*1.71,.61);
        M.Egg(Eye,V(.94),Cream);
        M.Egg(Eye+V(.14,Sign*.55,0),V(.58),Ink);
        for(int I=0;I<3;++I){
            V Scale=Fish+V(-3+I*1.83,Sign*1.97,0);
            M.Rod(Scale+V(0,0,1.4),Scale+V(1,0,0),.32,.29,Cream,6);
            M.Rod(Scale+V(1,0,0),Scale-V(0,0,1.4),.29,.32,Cream,6);
        }
    }
}
}

void AWalker::RoadChimes()
{
    const V Spot=ChimeSpot();
    Point Foot=XY(Spot)+Point(-73,9);
    Map.Block(Foot,24,24);
    Clay Stand;
    ChimeStand(Stand,Spot,Foot);
    auto* Frame=Stand.Mount(Land->GetOwner(),Grain,Land);
    Frame->SetRelativeLocation(Spot);
    for(int I=0;I<UE_ARRAY_COUNT(Bells);++I){
        const Pendant& Bell=Bells[I];
        V Anchor=Bough(Bell.X);
        Clay Drop;
        SlipBell(Drop,I,Anchor.Z-Bell.Lip);
        auto* Piece=Drop.Mount(Land->GetOwner(),Lit,Frame);
        Piece->SetRelativeLocation(Anchor);
        Parts.Add(Bell.Key,Piece);
    }
    ShowChimes();
}

void AWalker::ShowChimes()
{
    // Lateral travel at the mouths in cm. The six knocks pass along the
    // string and back. Rotate at each knot so the cords never stretch.
    struct Swing { double Age, Travel[UE_ARRAY_COUNT(Bells)]; };
    constexpr Swing Motion[]={
        {.13,{0,0,0,0,0}}, {.29,{4,0,0,0,0}}, {.44,{8,8.5,4.5,1.2,0}},
        {.63,{8,10,10,6,4}}, {.81,{4,6,8,9,11}}, {.96,{0,1,3,7,3}},
        {1.22,{-6,-5,-3,-1,1}}, {1.44,{-3,-5,-4,-8,-5}},
        {1.73,{2,1,-1,-3,-4}}, {2.05,{1,3,-1,0,1}},
        {2.38,{-2,-1,2,1,0}}, {2.83,{1,.8,-1,-.5,-.6}},
        {3.32,{-.4,-.3,.4,.25,.3}}, {3.7,{0,0,0,0,0}}
    };
    double Age=Day.Road.ChimeAge;
    int K=1;
    while(K<UE_ARRAY_COUNT(Motion)-1&&Age>Motion[K].Age)++K;
    const Swing& A=Motion[K-1];
    const Swing& B=Motion[K];
    for(int I=0;I<UE_ARRAY_COUNT(Bells);++I){
        const Pendant& Bell=Bells[I];
        double X=FMath::Lerp(A.Travel[I],B.Travel[I],Ease(A.Age,B.Age,Age));
        double Pitch=FMath::RadiansToDegrees(FMath::Asin(X/(Bough(Bell.X).Z-Bell.Lip)));
        Parts.FindChecked(Bell.Key)->SetRelativeRotation(FRotator(Pitch,Pitch*.46,Pitch*.32));
    }
}
