#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
void Lily(Clay& Pads,FRandomStream& G,V P,double Radius,bool Flower)
{
    double Start=G.FRandRange(0,6.28);
    auto Out=[&](int I){
        double A=Start+I*.235;
        return V(FMath::Cos(A),FMath::Sin(A),.042+.055*FMath::Cos(4*A));
    };
    auto Green=Surface(Dye(G.FRand()>.5?0x527330:0x718139,G.FRandRange(.71,1.12)),.19f);
    for(int I=0;I<25;++I){
        V A=P+Out(I)*Radius,B=P+Out(I+1)*Radius;
        Pads.Tri(P,A,B,Green);
        if(I%3==0){
            V Root=P+V(0,0,.18);
            V Vein=Out(I);
            Pads.Tri(Root,Root+Vein*(Radius*.83),Root+V(-Vein.Y,Vein.X,0)*.33,Surface(Dye(0xa5ae58),.19f));
        }
    }
    if(!Flower)return;
    P.Z+=1;
    for(int I=0;I<22;++I){
        double A=2.4*I,B=I/22.;
        V Petal=P+V((4.8-3*B)*FMath::Cos(A),(4.8-3*B)*FMath::Sin(A),1.2+1.85*B);
        Pads.Egg(Petal,{5.8-2*B,1.95,.91},Surface(Dye(I<9?0xe8c6b6:0xfff4db),.19f),8,4,
                 FRotator(9.+57*B,A*180/UE_PI,0));
    }
    Pads.Egg(P+V(0,0,4),{2.62,2.62,2.21},Surface(Dye(0xf4b039),.19f));
}

// Split the reflection of a reed clump into small arcs on its lake side.
// The same displacement as the pads lets the lips break the water at a lull.
void ReedRipples(Clay& M,Point P,Point In)
{
    Point Along(-In.Y,In.X);
    for(int I=0;I<3;++I){
        const double Radius=37.+I*21.;
        const double Start=-1.2+.38*FMath::Sin(.02*P.X+I);
        for(int J=0;J<13;++J){
            if((J+I*3)%7==1)continue;
            auto Lip=[&](int K,double Width){
                const double A=Start+.165*K;
                Point Q=P+(In*FMath::Cos(A)+Along*FMath::Sin(A))*(Radius+Width);
                return V(Q,70.48+.33*FMath::Sin(A*4+I));
            };
            const double W=1.3+.61*FMath::Sin(J*.95);
            M.Quad(Lip(J,0),Lip(J,W),Lip(J+1,W),Lip(J+1,0),
                   Surface(Dye(I==1?0x364f40:0x80a493),.31f));
        }
    }
}

void Reeds(Clay& Bank,FRandomStream& G,V Root)
{
    // Lighter edges catch the sun on long, folded blades.
    for(int I=0;I<28;++I){
        double A=G.FRandRange(0.,6.28);
        V Dir(FMath::Cos(A),FMath::Sin(A),0),Side(-Dir.Y,Dir.X,0);
        double R=G.FRandRange(0,1);
        V P=Root+Dir*(17*R);
        double Height=G.FRandRange(64,118)*(1.-.63*R);
        V Q=P+Dir*10+V(0,0,Height*.67),Tip=Q+Dir*(7+29*R)+V(0,0,Height*(.5-.44*R));
        auto Leaf=Surface(Dye(I%7==0?0xc49751:I%3?0x617034:0x86953b,G.FRandRange(.7,1.18)),.39f);
        for(int S:{-1,1}){
            V Edge=Side*S*1.51;
            Bank.Quad(P,P+Edge,Q+Edge,Q+Dir,Leaf);
            Bank.Tri(Q+Dir,Q+Edge,Tip,Leaf);
        }
    }
    for(int I=0;I<3;++I){
        V P=Root+V(G.FRandRange(-14,14),G.FRandRange(-14,14),0);
        V D(G.FRandRange(-20,20),G.FRandRange(-20,20),G.FRandRange(104,137));
        auto Stalk=Surface(Dye(0x9e9046),.35f);
        Bank.Rod(P,P+D*1.1,.95,.55,Stalk,5);
        Bank.Rod(P+D*.82,P+D,2.35,1.94,Surface(Dye(0x66351c),.35f));
        Bank.Rod(P+D,P+D*1.024,1.92,.67,Surface(Dye(0x92603a),.35f));
    }
}
}

void AWalker::Lakeside()
{
    FRandomStream G(19615);
    Clay Pads,Bank,Stones;
    auto Shore=[](double A){
        Point Ray(1480*FMath::Cos(A),2390*FMath::Sin(A));
        Point P=Point(3020,7690)+Ray;
        for(int J=0;J<3;++J)P-=Ray*(Valley::Lake(P)/1750.);
        return P;
    };
    for(int I=0;I<68;++I){
        Point P=Shore((I+G.FRand())*2*UE_PI/68.);
        if(Valley::CreekSide(P)<140)continue;
        Point In=(Point(3020,7690)-P).GetSafeNormal(),Along(-In.Y,In.X);
        for(int J=0;J<27;++J){
            Point Q=P+Along*G.FRandRange(-96,96)-In*G.FRandRange(-23,103);
            double R=G.FRandRange(2,13);
            Stones.Egg(Valley::At(Q,-.8),{1.37*R,R,.68*R},Surface(Dye(J%2?0x807665:0x57575b,G.FRandRange(.6,1.5)),.5f),7,4,FRotator(0,G.FRandRange(0,180),0));
        }
        // Leave room for the player to wade in from the farm track.
        if((P-Point(2125,5734)).Size()<168)continue;
        if(I%3!=1){
            if(Valley::Lake(P)<15)ReedRipples(Pads,P,In);
            for(int J=0;J<3;++J){
                Point Q=P+Along*(J-1)*35+In*G.FRandRange(-16,48);
                Reeds(Bank,G,Valley::At(Q,-5));
            }
        }
        if(I%3==0||I%5==0){
            P+=In*G.FRandRange(94,234);
            for(int J=0;J<17;++J){
                double R=FMath::Sqrt(double(J))*32,A=J*2.4;
                Point Q=P+Point(FMath::Cos(A)*R,FMath::Sin(A)*R*.71);
                if(Valley::Lake(Q)>-26)continue;
                Lily(Pads,G,V(Q,72),G.FRandRange(9,20),J%5==0);
            }
        }
    }
    // Damp shingle just above the waterline, drying towards the bank.
    for(int I=0;I<Stones.Points.Num();++I){
        const float Wet=1.-Ease(70.,81.,Stones.Points[I].Z);
        Stones.Colors[I]=FMath::Lerp(Stones.Colors[I],Surface(Dye(0x383e34),.5f),.68f*Wet);
    }
    auto* Root=Land->GetOwner();
    Stones.Mount(Root,Grain,Land,false);
    Bank.Mount(Root,Wind,Land);
    Pads.Mount(Root,Flow,Land,false);
}
