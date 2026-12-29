#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

// Ripe fruit hangs from its cap. Rotate the same fruit loose in the basket.
void Farm::Raspberry(Clay& Mesh,V Center,double Radius,uint32 Tint,FRotator Rotation)
{
    auto At=[&](V P){return Center+Rotation.RotateVector(P*Radius);};
    Mesh.Egg(Center,V(.74,.74,.96)*Radius,Dye(Tint,.58),7,4,Rotation);
    for(int Row:{0,1}){
        const int Count=6-Row;
        for(int I=0;I<Count;++I){
            const double A=(I+Row*.45)*2*UE_PI/Count;
            const double R=Row?.49:.61;
            V P=At({R*FMath::Cos(A),R*FMath::Sin(A),Row?-.36:.29});
            Mesh.Egg(P,V(.415*Radius),Dye(Tint,1.08-.18*Row+.12*FMath::Sin(I*7.)),5,3);
        }
    }
    Mesh.Egg(At({0,0,-.79}),V(.38*Radius),Dye(Tint,.84),5,3);
    for(int I=0;I<5;++I){
        double A=I*2*UE_PI/5.;
        V D(FMath::Cos(A),FMath::Sin(A),0),Side(-D.Y,D.X,0),C(0,0,.95);
        Mesh.Tri(At(C-Side*.29),At(D*.91+V(0,0,.57)),At(C+Side*.29),Dye(0x8b993c,.75+.09*I));
    }
}

namespace
{
// A folded, toothed blade. Keep the stalk fixed in the wind material.
void BrambleLeaf(Clay& M,V Base,double Angle,double Length,double Rise,double Twist,Color Tint)
{
    const V D=FRotator(0,Angle,0).Vector(),S(-D.Y,D.X,0),Up(0,0,1);
    int Prev=-1;
    for(int I=0;I<=8;++I){
        const double T=I/8.,Arch=FMath::Sin(UE_PI*T);
        const double W=Length*(.022-.018*T+.32*Arch*(I%2?1.:.82));
        V C=Base+Length*(D*T+Up*(Rise*T+.21*Arch));
        V N=(Up-D*(Rise+.21*UE_PI*FMath::Cos(UE_PI*T))-S*Twist).GetSafeNormal();
        float Flex=.23*T*T;
        Color Green=Surface(Tint*float(.62+.53*T),Flex);
        Color Vein=Surface(Dye(0xabbb63,.68),Flex);
        V Edge=(S+Up*Twist)*W,Rib=S*(Length*(.012-.011*T));
        int K=M.Add(C-Edge-Up*(.21*W),N-S*.2,Green);
        M.Add(C-Rib*1.6,N,Green);
        M.Add(C-Rib,N,Vein);
        M.Add(C+Rib,N,Vein);
        M.Add(C+Rib*1.6,N,Green);
        M.Add(C+Edge-Up*(.21*W),N+S*.2,Green);
        if(Prev>=0)for(int J=0;J<5;++J){
            M.Face(Prev+J,K+J,K+J+1);
            M.Face(Prev+J,K+J+1,Prev+J+1);
        }
        Prev=K;
    }
}
}

void AWalker::Pasture()
{
    Clay Timber,Greens,Berries;
    FRandomStream G(Map.Seed+5);
    auto Wood=[&](){return Dye(G.FRand()>.4?0x936942:0x795036,G.FRandRange(.81,1.16));};
    auto Fence=[&](Point A,Point B,double H)
    {
        int Count=FMath::CeilToInt((A-B).Size()/161.);
        V Last;
        for(int I=0;I<=Count;++I)
        {
            V P=Valley::At(FMath::Lerp(A,B,double(I)/Count));
            Timber.Box(P+V(0,0,H*.5-3),{12,12,H+9},Wood(),FRotator(G.FRandRange(-4,4),G.FRandRange(-8,8),0));
            if(I>0)for(double Z:{.36,.79})
                Timber.Rod(Last+V(0,0,Z*H),P+V(0,0,Z*H),5,5,Wood(),6);
            Last=P;
        }
        Map.Block((A+B)*.5,FMath::Abs(A.X-B.X)+10,FMath::Abs(A.Y-B.Y)+10);
    };
    // The near corner of the east garden is deliberately open.
    Fence({-700,-2720},{-700,-1670},63);
    Fence({-700,-1670},{-1400,-1670},63);
    Fence({-1400,-1670},{-1400,-2720},63);
    Fence({-1400,-2720},{-1010,-2720},63);
    PlantGarden();
    BuildGardenPour();
    BuildGardenLife();
    // Both ends of the timber span are clear of the south road limit.
    const double BY=Map.Bridge.Y;
    for(int I=0;I<40;++I)
    {
        Point P(Map.Bridge.X-487.5+25*I,BY);
        V B(P,Valley::Deck(P));
        Timber.Box(B-V(0,0,6),{24.4,302,12},Wood(),FRotator(-6*FMath::Sin((P.X+5344)*.00315),0,0));
        for(int S:{-1,1})
        {
            Timber.Egg(B+V(0,S*107,0),{1.8,1.8,1.25},Dye(0x4c3c33),6,3);
            if(I%5==0||I==39)
            {
                V Post=B+V(0,S*134,0);
                Timber.Box(Post+V(0,0,-31),{17,17,263},Wood());
                if(I!=39)
                {
                    Point End(P.X+FMath::Min((39-I)*25,125),BY+S*134);
                    for(int Z:{46,87})Timber.Rod(Post+V(0,0,Z),V(End,Valley::Deck(End)+Z),5,5,Wood());
                }
            }
        }
    }
    for(int S:{-1,1})Map.Block({Map.Bridge.X,BY+S*134},990,17);
    // Paddock with an open entrance and the exterior of the barn.
    Fence({-665,-820},{-665,-355},103);
    Fence({-665,-75},{-665,700},103);
    Fence({-665,700},{840,700},103);
    Fence({840,700},{840,-820},103);
    Fence({840,-820},{-665,-820},103);
    Barn();
    const V Bush=Valley::At(Map.Berry),Up(0,0,1);
    // Preserve the stream used by the hollyhocks below. Each cane still
    // draws three coordinates, wood, five leaves and four unit vectors.
    for(int I=0;I<46;++I)
    {
        double A=I*137.51+G.FRandRange(-9,9);
        V D=FRotator(0,A,0).Vector(),Side(-D.Y,D.X,0);
        double R=G.FRandRange(9,51),H=G.FRandRange(87,123)-R*.66+8*D.X;
        Color Bark=Wood();
        V Foot=Bush+D*10-Up*6;
        V Bend=Bush+D*(R*.45)+Up*(H*.73)+Side*(I%2?8.:-8.);
        V Fork=Bush+D*R+Up*H;
        V Tip=Fork+D*8+Up*(I%3?5.:-2.);
        Timber.Rod(Foot,Bend,1.12,.83,Bark,6);
        Timber.Rod(Bend,Fork,.86,.48,Bark,6);
        Timber.Rod(Fork,Tip,.49,.24,Dye(0x72652e),5);
        BrambleLeaf(Greens,Bend,A,21.,-.48,.21,Dye(0x3a6434));
        for(int J=-2;J<=2;++J){
            V Shape=G.VRand();
            Color Green=Dye(J==0?0x649238:0x3d7133,G.FRandRange(.74,1.27));
            double Rise=G.FRandRange(-.53,.28),Yaw=G.FRandRange(-13,13);
            bool Lower=FMath::Abs(J)==2;
            BrambleLeaf(Greens,Lower?Bend:Fork,A+180+J*62+Yaw,
                        (J==0?19.:16.)+Shape.X*3,Rise,Shape.Y*.38,Green);
        }
        for(int S:{-1,1}){
            V Stem=Tip+Side*(S*3.8)+D*3+G.VRand()*1.75;
            V Variation=G.VRand();
            Timber.Rod(Tip,Stem,.24,.16,Dye(0x859041),5);
            if(S==1&&I%4==0){
                for(int J=0;J<5;++J){
                    double Yaw=72.*J+Variation.X*30;
                    V Petal=FRotator(0,Yaw,0).Vector()*1.46;
                    Greens.Egg(Stem+Petal,{1.68,1.12,.37},Surface(Dye(0xffe9ce),0),6,3,FRotator(16,Yaw,0));
                }
                Greens.Egg(Stem+Up*.39,V(.82),Surface(Dye(0xf4b641),0),6,3);
                continue;
            }
            double Radius=2.95+.46*Variation.Z;
            FRotator Turn(Variation.X*24,A,Variation.Y*24);
            uint32 Tint=Variation.Z<-.4?0xe33949:Variation.Z>.46?0x971d3b:0xc22142;
            Raspberry(Berries,Stem-Bush-Turn.RotateVector(Up*(.91*Radius)),Radius,Tint,Turn);
        }
    }
    // Warm field hollyhocks frame the open door.
    for(int I=0;I<24;++I)
    {
        V P0(-482+G.FRandRange(-30,30),-2984+(I%2?-1:1)*G.FRandRange(105,251),9);
        double H=G.FRandRange(60,166);
        Greens.Rod(P0,P0+V(3,3,H),1,.6,Dye(0x406427),5);
        for(int K=0;K<7;++K)
        {
            V Q=P0+V(G.FRandRange(-6,6),G.FRandRange(-7,7),H*(.45+K*.085));
            for(int L=0;L<5;++L){
                double PetalAngle=L*72+I*17;
                V Petal=V(-1,4.5*FMath::Cos(FMath::DegreesToRadians(PetalAngle)),4.5*FMath::Sin(FMath::DegreesToRadians(PetalAngle)));
                Greens.Egg(Q+Petal,{1.4,4.6,3.3},Dye(I%3?0xd77b84:0xffefd0,.81+.044*L),7,4,FRotator(0,18,-PetalAngle));
            }
            Greens.Egg(Q+V(-5,0,3),V(2.6),Dye(0xf2c548),6,3);
            Greens.Egg(Q-V(0,0,32),{5,12,1.4},Dye(0x476532),8,4,FRotator(0,K*68,28));
        }
    }
    auto* Root=Land->GetOwner();
    Parts.Add(TEXT("Fruit"),Berries.Mount(Root,Lit,Land));
    Parts[TEXT("Fruit")]->SetWorldLocation(Bush);
    for(auto& Tint:Timber.Colors)Tint.A=.3f;
    Timber.Mount(Root,Grain,Land);
    Greens.Mount(Root,Wind,Land);
}
