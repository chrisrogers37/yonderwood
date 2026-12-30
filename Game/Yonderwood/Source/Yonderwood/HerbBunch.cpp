#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Model on the bench, cut ends to the left, flowers facing the open side.
void CutBloom(Clay& M,V Heart,double Size,FRotator Tilt,FRandomStream& G)
{
    const V N=Tilt.RotateVector(V(0,0,Size));
    const int Count=G.RandRange(11,15);
    const double Offset=G.FRandRange(0.,30.);
    for(int I=0;I<Count;++I){
        const V Out=Tilt.RotateVector(FRotator(0,Offset+360.*I/Count,0).Vector())*Size;
        const V Side=(N^Out).GetSafeNormal()*(Size*G.FRandRange(1.,1.32));
        const V Base=Heart+Out*1.8,Mid=Heart+Out*4.8-N*.42;
        const V End=Heart+Out*G.FRandRange(6.2,7.5)-N*G.FRandRange(.62,1.93);
        const Color Cream=Dye(I%3?0xfffdf1:0xffefdb,G.FRandRange(.98,1.16));
        // A shallow central crease with a little split at the tip.
        const V Left=Mid-Side+N*.33,Right=Mid+Side+N*.33;
        const V L=End-Side*.64+N*.19,R=End+Side*.64+N*.19;
        M.Tri(Base,Left,Mid,Cream*.82f);
        M.Tri(Base,Mid,Right,Cream*.9f);
        M.Quad(Mid,Left,L,End,Cream*.94f);
        M.Quad(Mid,End,R,Right,Cream);
        M.Tri(End,L,End+Out*.42-Side*.34,Cream*.94f);
        M.Tri(End,End+Out*.42+Side*.34,R,Cream);
    }
    M.Egg(Heart-N*.57,V(2.51,2.51,1.19)*Size,Dye(0x79903b),10,5,Tilt);
    M.Egg(Heart+N*.49,V(2.66,2.66,1.97)*Size,Dye(0xffae12),14,7,Tilt);
    for(int I=0;I<24;++I){
        const double R=FMath::Sqrt(I/24.);
        const V Ray=Tilt.RotateVector(FRotator(0,I*137.5,0).Vector())*Size;
        const V P=Heart+Ray*(2.48*R)+N*(.49+1.94*FMath::Sqrt(1.-.87*R*R));
        M.Egg(P,V(.35*Size),Dye(I%4?0xffda40:0xf99212),5,3);
    }
}

void CutFrond(Clay& M,V Base,double S,double Length,Color Green)
{
    const V Along(S,.63,.3),Side(-.63,S,0);
    const V Tip=Base+Along*Length;
    M.Rod(Base,Tip,.13,.035,Green,5);
    for(int I=1;I<=6;++I)for(double J:{-1.,1.}){
        const double T=I*.13+.025*J;
        const V Root=FMath::Lerp(Base,Tip,T);
        const V End=Root+(Along*.39+Side*(.38*J))*(Length*(1.-T));
        const V Mid=(Root+End)*.5+V(0,0,.31);
        const V Width=(Side-Along*J)*(.32-.21*T);
        M.Quad(Root,Mid-Width,End,Mid+Width,Green*float(.81+.48*T));
    }
}

void TieSprigs(Clay& M)
{
    const Color Flax=Dye(0xd09855);
    auto Wrap=[](double T){
        return V(1.28*FMath::Cos(T),-10.+T*.057,1.5+1.28*FMath::Sin(T));
    };
    V Last=Wrap(0);
    for(int I=1;I<=72;++I){
        const V Next=Wrap(I*UE_PI/12.);
        M.Rod(Last,Next,.185,.185,I%3?Flax:Dye(0xb07941),5);
        Last=Next;
    }
    const V Knot(-.46,-9.5,2.83);
    M.Egg(Knot,{.58,.48,.43},Dye(0xb88044),9,5);
    for(double S:{-1.,1.}){
        V Start=Knot;
        for(int I=1;I<=12;++I){
            const double T=I/12.;
            const V End=Knot+V(-4.3*T,S*(2.7*T+.45*FMath::Sin(7*T)),-2.61*T*T);
            M.Rod(Start,End,.15,.15,Flax,6);
            Start=End;
        }
    }
}

void ChamomileSprigs(Clay& M,Pocket Kind=Pocket::Chamomile)
{
    FRandomStream G(41251);
    struct Sprig { V Head; double Scale,Pitch,Yaw; };
    const Sprig Bunch[]={
        {{-9,6,4.7},.65,35,18},{{8,3,4.1},.64,24,64},
        {{-5,16,5.5},.74,33,-25},{{6,17,4.7},.67,19,-66},
        {{-1,1,6},.55,29,42},{{8,10,8},.51,42,-26},
        {{0,9,9.2},.76,28,13}
    };
    for(int I=0;I<UE_ARRAY_COUNT(Bunch);++I){
        const auto& Stem=Bunch[I];
        const double A=I*UE_PI/3;
        const V Radius=I==6?V::ZeroVector:V(FMath::Cos(A),0,FMath::Sin(A));
        const V Cut=V(0,-22.+I%4,1.72)+Radius*1.49;
        const V Tie=V(0,-9.6,1.5)+Radius*.87;
        const V Joint=FMath::Lerp(Tie,Stem.Head,.51)-V(0,0,.8);
        const Color Green=Dye(I%2?0x658635:0x79993e);
        M.Rod(Cut,Tie,.42,.4,Green,7);
        M.Egg(Cut,{.32,.09,.32},Dye(0xc6cb79),7,4);
        M.Rod(Tie,Joint,.4,.29,Green,7);
        M.Rod(Joint,Stem.Head,.29,.17,Green,6);
        CutFrond(M,FMath::Lerp(Tie,Joint,.49),I%2?1.:-1.,7.+I%3,Green);
        CutFrond(M,Joint,I%2?-1.:1.,5.+I%3,Green);
        if(Kind==Pocket::Marigold){
            for(int Petal=0;Petal<12;++Petal){
                V Axis=FRotator(0,Petal*30.,0).Vector();
                M.Egg(Stem.Head+Axis*2.2,{1.9,1.05,.9},Dye(Petal%2?0xf59c23:0xe17914),7,4,Axis.Rotation());
            }
            M.Egg(Stem.Head+V(0,0,.65),{1.7,1.7,1.3},Dye(0xb55011));
        }else if(Kind==Pocket::Yarrow){
            for(int Floret=0;Floret<9;++Floret){
                V End=Stem.Head+FRotator(0,Floret*137.,0).Vector()*FMath::Sqrt(double(Floret));
                M.Egg(End,{1,1,.7},Dye(0xf3edd6),6,4);
            }
        }else CutBloom(M,Stem.Head,Stem.Scale,FRotator(Stem.Pitch,Stem.Yaw,0),G);
    }
    TieSprigs(M);
}
}

void AWalker::PrepareHerbBunch()
{
    Clay Herbs;
    ChamomileSprigs(Herbs);
    auto* Bench=Herbs.Mount(Land->GetOwner(),Lit,Land);
    Bench->SetRelativeLocation(HerbBenchSpot());
    Parts.Add(TEXT("BenchChamomile"),Bench);
    Parts.Add(TEXT("CarryChamomile"),Herbs.Mount(Land->GetOwner(),Lit,Eye,false));
    for(auto Kind:{Pocket::Marigold,Pocket::Yarrow}){
        Clay Sprigs;
        ChamomileSprigs(Sprigs,Kind);
        Parts.Add(Kind==Pocket::Marigold?TEXT("CarryGold"):TEXT("CarryYarrow"),Sprigs.Mount(Land->GetOwner(),Lit,Eye,false));
    }
    ShowHerbBunch(0);
}

void AWalker::ShowHerbBunch(double Bob)
{
    const auto& D=Day;
    Parts.FindChecked(TEXT("BenchChamomile"))->SetVisibility(D.Herbs.Placed());
    const bool Gold=D.Preview==Pocket::Marigold && D.Herbs.Marigold;
    const bool White=D.Preview==Pocket::Yarrow && D.Herbs.Yarrow;
    auto* Held=Parts.FindChecked(Gold?TEXT("CarryGold"):White?TEXT("CarryYarrow"):TEXT("CarryChamomile")).Get();
    const bool Lift=(Gold||White||(D.Herbs.Carrying()&&D.Preview==Pocket::Chamomile))&&D.Showing(D.Preview)&&
        D.ParcelLift<=0&&D.Touch<=0&&D.Doing==Aim::None&&!D.Meal.InHands()&&!D.Dinner.Seated&&
        D.Dinner.Blend==0&&D.Find(1)<0&&D.Ewe.Holding==Supply::None&&D.Pour<=0&&!D.Home.Resting();
    Parts.FindChecked(TEXT("CarryGold"))->SetVisibility(Gold&&Lift);
    Parts.FindChecked(TEXT("CarryYarrow"))->SetVisibility(White&&Lift);
    Parts.FindChecked(TEXT("CarryChamomile"))->SetVisibility(!Gold&&!White&&Lift);
    if(!Lift)return;

    // Turn the bench's upper face toward the eye and grip below the knot.
    const FRotator Turn(0,-90,-90);
    const V GripAt(53,-20,-19+Bob-24*(1.-Ease(0,.3,D.Inspect)));
    Held->SetRelativeLocationAndRotation(GripAt-Turn.RotateVector({0,-15,1.5}),Turn);
    Poses[0]={Grip::Hay,GripAt+V(-4.,-3.8,-1.),FRotator(0,-8,0)};
    Poses[1]={};
}
