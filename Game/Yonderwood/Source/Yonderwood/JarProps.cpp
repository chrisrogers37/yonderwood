#include "Evening.h"
#include "Woodwork.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;
namespace
{
const V Up(0,0,1);
V Radial(double Angle){return {FMath::Cos(Angle),FMath::Sin(Angle),0};}

// Slip decoration is repeated around the belly so the same crock is
// recognizable on the porch, in his hands and beside the wheel.
void BorrowedCrock(Clay& M)
{
    constexpr double Rings[][2]={{0,8},{1.5,8.5},{2.3,7.8},{5,9.2},{9,11.5},{14,12.1},
        {17,12.1},{20,11.5},{21,11.2},{24,8.2},{25.2,7.2},{26,7.1},{26.6,8},{28,8},{28.4,7.5}};
    const Color ClayRed=Dye(0xa55934),Cream=Dye(0xffda8b),Ink=Dye(0x143c46);
    for(int I=1;I<UE_ARRAY_COUNT(Rings);++I){
        Color C=I<3?ClayRed:I==4||I==8||I==13?Cream:I==10||I==12?Ink:Dye(0x187576,.95+.06*(I%3));
        M.Rod(Up*Rings[I-1][0],Up*Rings[I][0],Rings[I-1][1],Rings[I][1],C,36);
    }
    for(int I=0;I<14;++I){
        const double A=2*UE_PI*I/14;
        const V R=Radial(A),T=Up^R,P=R*12.14+Up*15.5;
        M.Quad(P-T*2.45,P-Up*3.1,P+T*2.45,P+Up*3.1,Cream);
        M.Egg(P+R*.12,V(.73),Dye(0xac4820),8,4);
        M.Egg(Radial(A+.224)*12.12+Up*15.48,V(.53),Cream,6,4);
    }
    for(int S:{-1,1}){
        V Last(0,10.3*S,21);
        for(int I=1;I<=14;++I){
            double A=I*UE_PI/14;
            V P(0,S*(10.6+5.2*FMath::Sin(A)),16+5*FMath::Cos(A));
            M.Rod(Last,P,1.26,1.26,Ink,9);
            M.Egg(P,V(1.26),Ink,9,5);
            Last=P;
        }
    }
    // A cork and a cotton cover tied just below the rim.
    M.Rod(Up*28.2,Up*29.4,7.3,7.,Dye(0xbd8651),32);
    for(int I=0;I<64;++I){
        auto Fold=[](int J,bool Edge){
            double A=J*UE_PI/32;
            return Radial(A)*(Edge?8.9+.66*FMath::Sin(11*A):7.5)+Up*(Edge?24.25+.86*FMath::Cos(7*A):29.6);
        };
        Color C=Dye(I%8<2?0xbd4b33:0xffe0ad);
        M.Tri(Up*29.9,Fold(I,false),Fold(I+1,false),C);
        M.Quad(Fold(I,true),Fold(I+1,true),Fold(I+1,false),Fold(I,false),C);
    }
    M.Rod(Up*26,Up*26.9,8.92,8.92,Dye(0x85512d),36);
}

void Posy(Clay& M)
{
    FRandomStream G(7820);
    for(int I=0;I<19;++I){
        const double A=I*2.4,S=I<11?1.:I<17?.56:.18;
        const V R=Radial(A),Side=Up^R;
        const V Stem=R*G.FRandRange(.1,1.45),Root=Stem-Up*13;
        const V P=R*(S*12)+Up*(29-S*6+G.FRandRange(-2.,1.9));
        M.Rod(Root,Stem,.27,.31,Dye(0x446632),6);
        M.Rod(Stem,P,.31,.19,Dye(0x688339),6);
        V Leaf=Stem+(P-Stem)*.61;
        M.Quad(Leaf,Leaf+R*4+Side*2+Up*3,Leaf+R*9+Up*6,Leaf+R*4-Side*2+Up*3,Dye(I%2?0x527538:0x789547));
        const V Normal=(Up+R*S*1.7).GetSafeNormal(),Across=Side^Normal;
        Color Tint=Dye(I%5==1?0xec5432:I%3?0xfff2ce:0x687cde);
        for(int K=0;K<8;++K){
            double B=K*UE_PI/4;
            V D=Side*FMath::Cos(B)+Across*FMath::Sin(B);
            M.Egg(P+D*1.71+Normal*.26,{1.83,.82,.48},Tint,7,4,(D+Normal*.22).Rotation());
        }
        M.Egg(P+Normal*.54,V(1.14),Dye(0xffb22d),8,6);
    }
    M.Rod(-Up*1.8,Up*1.8,2.1,2.15,Dye(0xb54f2d),18);
}

void Stand(Clay& M,V P)
{
    M.Joinery=true;
    for(int I:{-1,1})for(int J:{-1,1})
        M.Rod(P+V(I*18.,J*17.,-82),P+V(I*14.,J*14.,-4),3.,3.65,Dye(0x714023),8);
    for(int I:{-1,1}){
        M.Box(P+V(I*14.,0,-10),{4,35,12},Dye(0x825039));
        M.Box(P+V(0,I*14.,-10),{36,4,12},Dye(0x854828));
        M.Box(P+V(0,I*16.,-51),{37,3,4},Dye(0x573022));
    }
    for(int I:{-1,0,1})M.Box(P+V(0,I*15.,-2.5),{46,14.82,5},Dye(0xba7844,1.+.09*I));
}
}

void AWalker::PrepareErrand()
{
    const V Porch=CrockSpot()-Up*15, Yard=PotterYard()+V(134,15,77);
    Clay Stools,Jar,Bunch,Bottle;
    Stand(Stools,Porch); Stand(Stools,Yard);
    Stools.Mount(Land->GetOwner(),Grain,Land);
    Map.Block(XY(Porch),46,45); Map.Block(XY(Yard),46,45);
    BorrowedCrock(Jar);
    Posy(Bunch);
    Bottle.Rod(V::ZeroVector,Up*13,6.1,8.4,Dye(0x1b4758),24);
    Bottle.Rod(Up*13,Up*19,8.4,4.2,Dye(0x32718a),24);
    Bottle.Rod(Up*19,Up*23,4.2,4.5,Dye(0x225d64),24);
    Bottle.Rod(Up*23,Up*24,5.,5.,Dye(0xffc867),24);
    Bottle.Rod(Up*24,Up*24.1,4,4,Dye(0x122a2c),24);
    auto Part=[&](FName Key,Clay& Mesh,V P,bool Carry=false){
        auto* Comp=Mesh.Mount(Land->GetOwner(),Lit,Carry?static_cast<USceneComponent*>(Eye.Get()):Land.Get(),!Carry);
        Comp->SetRelativeLocation(P);
        Parts.Add(Key,Comp);
    };
    Part(TEXT("LoanPorch"),Jar,Porch);
    Part(TEXT("LoanWheel"),Jar,Yard);
    Part(TEXT("Vase"),Bottle,Porch);
    Part(TEXT("HomeFlowers"),Bunch,Porch+Up*24);
    Part(TEXT("CarryCrock"),Jar,V::ZeroVector,true);
    Part(TEXT("CarryPosy"),Bunch,V::ZeroVector,true);
}

bool AWalker::InspectGift() const
{
    const auto& D=Day;
    const bool Selected=(D.Trip.HasJar()&&D.Showing(Pocket::Jar))||
        (D.Trip.Flowers()&&D.Showing(Pocket::Flowers));
    return Selected&&(D.Preview!=Pocket::None||(!D.Jam.Holding()&&!D.Plot.Bunches))&&
        D.ParcelLift<=0&&D.Touch<=0&&
        D.Doing==Aim::None&&!D.Meal.InHands()&&!D.Dinner.Seated&&D.Dinner.Blend==0&&
        D.Find(1)<0&&D.Ewe.Holding==Supply::None&&D.Pour<=0;
}

void AWalker::ShowErrand()
{
    const auto& D=Day;
    const auto& Trip=D.Trip;
    Parts.FindChecked(TEXT("LoanPorch"))->SetVisibility(Trip.Available());
    Parts.FindChecked(TEXT("LoanWheel"))->SetVisibility(Trip.Returned());
    Parts.FindChecked(TEXT("Vase"))->SetVisibility(!Trip.Available());
    Parts.FindChecked(TEXT("HomeFlowers"))->SetVisibility(Trip.Home());
    const bool Lift=InspectGift();
    auto* Crock=Parts.FindChecked(TEXT("CarryCrock")).Get();
    auto* Flowers=Parts.FindChecked(TEXT("CarryPosy")).Get();
    Crock->SetVisibility(Lift&&Trip.HasJar());
    Flowers->SetVisibility(Lift&&Trip.Flowers());
    if(!Lift)return;
    const double Rise=Ease(0,.3,D.Inspect);
    const V Palm(55,-9,-19-22*(1.-Rise));
    if(Trip.HasJar()){
        Crock->SetRelativeLocation(Palm-Up*11);
        for(int I:{0,1}){
            const double S=I==0?-1.:1.;
            Poses[I]={Grip::Bowl,Palm+V(-4.9,S*13.6,2.2),FRotator(0,0,0)};
        }
    }else{
        const V Stems=Palm+V(3,-14,-6);
        Flowers->SetRelativeLocationAndRotation(Stems,FRotator(12,0,-4));
        Poses[0]={Grip::Hay,Stems+V(-4.,-3.8,-1.),FRotator(0,-8,0)};
        Poses[1]={};
    }
}
