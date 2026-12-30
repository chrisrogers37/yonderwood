#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Fine divided leaves, in alternating sprays along each stalk.
void ChamomileLeaf(Clay& M,V Base,V Out,double Length,Color Green)
{
    const V Side(-Out.Y,Out.X,0),Up(0,0,1);
    V Tip=Base+(Out+Up*.57)*Length;
    M.Quad(Base-Side*.28,Tip-Side*.1,Tip+Side*.1,Base+Side*.28,Green);
    for(int I=1;I<=5;++I)for(int S:{-1,1}){
        double T=.143*I+.031*S;
        V Joint=FMath::Lerp(Base,Tip,T);
        V End=Joint+(Out*.31+Side*(S*.29)+Up*.16)*(Length*(1.-T));
        V Mid=(Joint+End)*.5+Up*.44;
        V Edge=(Side-Out*S)*.32;
        M.Quad(Joint,Mid-Edge,End,Mid+Edge,Green*float(.84+.49*T));
    }
}

void ChamomileHead(Clay& M,V Center,double Scale,FRandomStream& R)
{
    // A slightly drooping skirt and a raised pollen dome. Tilt individual
    // flowers toward the light so the gold stays visible from the cut.
    const FRotator Tilt(R.FRandRange(6,36),R.FRandRange(-75,75),0);
    const V Up=Tilt.RotateVector(V(0,0,1))*Scale;
    const int Rays=R.RandRange(11,15);
    for(int I=0;I<Rays;++I){
        V Out=Tilt.RotateVector(FRotator(0,360.*I/Rays,0).Vector())*Scale;
        V Edge=(Up^Out).GetSafeNormal()*(Scale*R.FRandRange(.98,1.34));
        V Base=Center+Out*1.8;
        V Shoulder=Center+Out*4.8-Up*.42;
        V Tip=Center+Out*R.FRandRange(6.1,7.7)-Up*R.FRandRange(.62,2.1);
        Color Ivory=Dye(I%3?0xfffdf1:0xffefdb,R.FRandRange(.98,1.23));
        M.Quad(Base-Edge*.38,Shoulder-Edge,Shoulder+Edge,Base+Edge*.38,Ivory*.89f);
        M.Quad(Shoulder-Edge,Tip-Edge*.61,Tip+Edge*.61,Shoulder+Edge,Ivory);
        M.Tri(Tip-Edge*.61,Tip+Out*.37,Tip+Edge*.61,Ivory);
    }
    M.Egg(Center-Up*.57,V(2.51,2.51,1.19)*Scale,Dye(0x79903b),10,5,Tilt);
    M.Egg(Center+Up*.49,V(2.66,2.66,1.97)*Scale,Dye(0xffae12),13,6,Tilt);
    for(int I=0;I<14;++I){
        double Radius=FMath::Sqrt(I/14.);
        V Out=Tilt.RotateVector(FRotator(0,I*137.5,0).Vector())*Scale;
        V P=Center+Out*(2.45*Radius)+Up*(2.42-1.28*Radius*Radius);
        M.Egg(P,V(.37*Scale),Dye(I%3?0xffdb42:0xf99212),5,3);
    }
}

// A ladybird half hidden on a dock leaf remains after the flowers are cut.
void LadybirdLeaf(Clay& M,V Root)
{
    V Tip=Root+V(-27,5,26),Side(0,7,0),Mid=Root+V(-16,3,24);
    M.Quad(Mid,Root,Mid+Side,Tip,Dye(0x799636));
    M.Quad(Mid,Tip,Mid-Side,Root,Dye(0x8da842));
    M.Rod(Root,Mid,.58,.32,Dye(0xb1be55),5);
    M.Rod(Mid,Tip,.32,.1,Dye(0xb1be55),5);
    V Back=Mid+V(-1,0,.74);
    Color Ink=Dye(0x2c211c);
    M.Egg(Back-V(1.78,0,0),{.92,1.02,.72},Ink);
    M.Egg(Back,{2.04,1.59,1.31},Dye(0xe63519));
    M.Rod(Back+V(-1.1,0,1.15),Back+V(1.1,0,1.15),.17,.17,Ink,5);
    for(int S:{-1,1})for(int I:{-1,1})
        M.Egg(Back+V(.77*I,.81*S,1.01),V(.32),Ink,6,4);
}
}

void AWalker::ChamomileClearing()
{
    const Point Origin=XY(ChamomileSpot());
    const V Up(0,0,1);
    FRandomStream R(Map.Seed+964);
    Clay Stubble,Blooms,Border;
    // The lower stems stay rooted. Only the upper stalks and flowers
    // belong to the gatherable mesh, including their small side sprays.
    const Point Clumps[]={{0,0},{-14,-27},{7,-44},{18,-17},{-17,8},{9,27},{-3,47}};
    for(Point Offset:Clumps){
        V Base=Valley::At(Origin+Offset,-3);
        double Turn=R.FRandRange(0,360);
        for(int J=0;J<3;++J){
            V Out=FRotator(0,Turn+J*120,0).Vector();
            V Cut=Base+Out*4+Up*R.FRandRange(18,25);
            V Head=Base+Out*R.FRandRange(8,13)+Up*R.FRandRange(41,63);
            Color Green=Dye(0x77983a,R.FRandRange(.82,1.23));
            Stubble.Rod(Base,Cut,.74,.58,Green,6);
            Blooms.Rod(Cut-Up*.15,Head,.58,.34,Green,6);
            for(int I=0;I<6;++I){
                V Dir=FRotator(0,I*137.5,0).RotateVector(Out);
                V Joint=I<4?FMath::Lerp(Base,Cut,.29+.21*I):FMath::Lerp(Cut,Head,.15+.29*(I-4));
                ChamomileLeaf(I<4?Stubble:Blooms,Joint,Dir,16.-I*1.75,Green);
            }
            ChamomileHead(Blooms,Head,R.FRandRange(.8,1.13),R);
        }
    }
    // Broken groups of low foliage frame the patch, leaving the near
    // shoulder open. Warm tips pick up scattered pools of sunlight.
    for(int I=0;I<106;++I){
        Point P=Origin+Point(R.FRandRange(-95,151),R.FRandRange(-179,174));
        if(Map.Path(P)<104 || ((P-Origin).X<40 && FMath::Abs(P.Y-Origin.Y)<65))continue;
        V Base=Valley::At(P,-4);
        double Size=R.FRandRange(11,34);
        double Dapple=.5+.5*FMath::Sin(P.X*.049)*FMath::Cos(P.Y*.077);
        for(int J=0;J<8;++J){
            V Out=FRotator(0,J*137.5+I*37,0).Vector();
            V Side=(Up^Out)*R.FRandRange(1.4,4.6);
            V Mid=Base+Out*Size*.38+Up*Size*.63;
            V Tip=Base+Out*Size*.92+Up*Size*R.FRandRange(.39,1.1);
            Color Leaf=Dye(Dapple>.66?0x99ac45:0x5b803b,R.FRandRange(.6,1.05));
            Border.Tri(Base,Mid-Side,Mid,Surface(Leaf*.69f,.08f));
            Border.Tri(Base,Mid,Mid+Side,Surface(Leaf*.85f,.08f));
            Border.Tri(Mid-Side,Tip,Mid,Surface(Leaf,.31f));
            Border.Tri(Mid,Tip,Mid+Side,Surface(Leaf*1.24f,.31f));
        }
    }
    LadybirdLeaf(Stubble,Valley::At(Origin+Point(-24,39),-2));
    auto* Root=Land->GetOwner();
    // Keep wildflower drifts low and leave room to approach the three taller patches.
    FRandomStream MeadowRand(Map.Seed+631);
    Clay Field;
    const Point Middle(-1080,-6000);
    for(int I=0;I<98;++I){
        const double DriftAngle=I*2.4,Dist=MeadowRand.FRandRange(120,880);
        Point Clump=Middle+Point(FMath::Cos(DriftAngle)*Dist,FMath::Sin(DriftAngle)*Dist*.92);
        for(int J=0;J<14;++J){
            Point P=Clump+Point(MeadowRand.FRandRange(-98,98),MeadowRand.FRandRange(-95,95));
            if(Map.Path(P)<65 || (P-Origin).Size()<141 || (P-XY(MarigoldSpot())).Size()<125 ||
               (P-XY(YarrowSpot())).Size()<125)continue;
            V Ground=Valley::At(P,-3);
            V Tip=Ground+V(MeadowRand.FRandRange(-9,9),4,MeadowRand.FRandRange(15,39));
            const Color Grass=Dye(I%2?0x788749:0x687842,MeadowRand.FRandRange(.68,1.12));
            Field.Tri(Ground-V(1,0,0),Ground+V(1,0,0),Tip,Grass);
            Field.Tri(Ground-V(0,1,0),Tip,Ground+V(0,1,0),Grass);
            for(double Side:{-1.,1.})
                Field.Tri(Ground,Ground+V(8*Side,3,17),Ground+Up*10,Grass);
            if(J%3==0){
                Color Petals=Dye(I%3==0?0x9582b5:I%3==1?0xc89bb2:0xd1b967);
                Field.Egg(Tip,{2.8,2.8,1.5},Petals,6,3);
            }
        }
    }
    Field.Mount(Root,Lit,Land,false);
    for(bool Gold:{true,false}){
        Clay Flowers;
        Point Spot=XY(Gold?MarigoldSpot():YarrowSpot());
        for(int I=0;I<27;++I){
            V Axis=FRotator(0,137.5*I,0).Vector();
            V Foot=Valley::At(Spot+XY(Axis)*(8.*FMath::Sqrt(double(I))),-2);
            V Crown=Foot+Up*(MeadowRand.FRandRange(36,56)+(Gold?0:11))+Axis*9;
            auto Green=Dye(Gold?0x587132:0x55724b);
            Flowers.Rod(Foot,Crown,.56,.29,Green,5);
            for(int J=1;J<5;++J){
                V Joint=FMath::Lerp(Foot,Crown,J*.18);
                V Dir=FRotator(0,J*125.+I*78,0).Vector();
                if(!Gold)ChamomileLeaf(Flowers,Joint,Dir,13,Green);
                else Flowers.Egg(Joint+Dir*5+Up*2,{7,2.8,.8},Green,6,4,FRotator(18,J*125.+I*78,0));
            }
            if(Gold){
                for(int J=0;J<14;++J){
                    V Ray=FRotator(0,J*25.71,0).Vector();
                    Flowers.Egg(Crown+Ray*3,{2.8,1.52,1},Dye(J%2?0xf69a1d:0xda6712),6,4,FRotator(18,J*25.71,0));
                }
                Flowers.Egg(Crown+Up,{2.5,2.5,1.7},Dye(0xa44c16),9,5);
            }else for(int J=0;J<14;++J){
                V Ray=FRotator(0,J*137.5,0).Vector();
                V End=Crown+Ray*(1.68*FMath::Sqrt(double(J)))+Up*(3-J*.15);
                Flowers.Rod(Crown-Up*4,End,.23,.13,Green,4);
                Flowers.Egg(End,{1.76,1.76,1.1},Dye(0xf6ead6),6,4);
            }
        }
        Parts.Add(Gold?TEXT("MeadowMarigold"):TEXT("MeadowYarrow"),Flowers.Mount(Root,Lit,Land));
    }
    Border.Mount(Root,Wind,Land,false);
    Stubble.Mount(Root,Lit,Land);
    Parts.Add(TEXT("ChamomileHeads"),Blooms.Mount(Root,Lit,Land));
    ShowChamomile();
}

void AWalker::ShowChamomile()
{
    Parts.FindChecked(TEXT("MeadowMarigold"))->SetVisibility(!Day.Herbs.Marigold);
    Parts.FindChecked(TEXT("MeadowYarrow"))->SetVisibility(!Day.Herbs.Yarrow);
    Parts.FindChecked(TEXT("ChamomileHeads"))->SetVisibility(Day.Herbs.Growing());
}
