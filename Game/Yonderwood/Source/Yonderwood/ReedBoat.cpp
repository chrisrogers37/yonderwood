#include "Evening.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace ReedCraft
{
const FName HullName(TEXT("ReedHull")),WakeName(TEXT("ReedWake"));
const FName Lines[]={TEXT("ReedThreadA"),TEXT("ReedThreadB")};
const V Cleat(31,0,9),Peg(54,-25,13);
const Color Cord=Dye(0xffda8d),Binding=Dye(0x763c22);

// The middle rushes lie flat. Gather the ends of the outer bundles
// into the raised prow and stern before tying the whole raft across.
V Rush(double T,double Side,double Layer)
{
    double Bend=T*T;
    return {35*T,Side*(1-.86*Bend),.5+9*Bend*Bend+Layer*(1-.6*Bend)};
}

void Raft(Clay& M)
{
    for(int I=-4;I<=4;++I){
        for(int J=0;J<=(FMath::Abs(I)==4?2:0);++J){
            const Color Straw=Dye(J?0xe4af59:I%2?0xc28744:0xe9bf70);
            V Prev=Rush(-1,3.2*I,J*3);
            for(int K=1;K<=16;++K){
                V Next=Rush(K/8.-1,3.2*I,J*3);
                M.Rod(Prev,Next,1.79,1.79,Straw,7);
                Prev=Next;
            }
        }
    }
    for(double T:{-.87,-.46,.39,.87}){
        V Side=Rush(T,12.8,6);
        for(double Offset:{-1.,0.,1.}){
            V A=Side+V(Offset,0,1.66),B=A*V(1,-1,1);
            Color Thread=Offset==0?Cord:Binding;
            M.Rod(A,B,.58,.58,Thread,6);
            for(V P:{A,B}){
                V Outside=P+V(0,P.Y>0?1.75:-1.75,-1.4);
                M.Rod(P,Outside,.58,.58,Thread,6);
                V Under=Rush(T,P.Y>0?12.8:-12.8,0)+V(Offset,0,-1.71);
                M.Rod(Outside,Under,.58,.58,Thread,6);
                M.Rod(Under,{Under.X,0,Under.Z},.58,.58,Thread,6);
            }
        }
    }
    M.Egg(Cleat,{1.65,2.3,1.2},Cord);
    M.Rod({-6,-14,8},{-6,14,8},1.39,1.26,Dye(0x96522d));
    M.Rod({-21,-10,7},{-21,10,7},1.42,1.36,Dye(0x96522d));
}

// A pocket-sized echo of the kingfisher on the well, looking downstream.
void Passenger(Clay& M)
{
    const Color Blue=Dye(0x175c84),Teal=Dye(0x24acc1),Ink=Dye(0x182433);
    const Color Ivory=Dye(0xffefcc),Copper=Dye(0xf49031);
    for(double S:{-1.,1.}){
        M.Rod({-20,2*S,8},{-24,2*S,7},.9,.58,Copper);
        M.Rod({-20,2*S,7},{-20,2*S,11},.73,.86,Copper);
    }
    M.Egg({-16,0,11},{6,2.6,1.22},Blue,10,6,FRotator(-18,0,0));
    M.Egg({-20,0,14},{5.4,4.5,6.2},Blue);
    M.Egg({-22,0,14},{4.62,4.24,5.81},Copper);
    M.Egg({-23,0,18},{3.63,4.4,2.65},Ivory);
    M.Egg({-23,0,21},{5.33,4.98,4.33},Teal);
    M.Rod({-26,0,21},{-37,0,20},1.83,.13,Ink,6);
    for(double S:{-1.,1.}){
        M.Egg({-19,3.7*S,14},{5.3,1.55,3.35},Blue,10,5,FRotator(-30,0,0));
        M.Egg({-19,5*S,14},{3.8,.6,1.17},Teal,9,5,FRotator(-30,0,0));
        M.Egg({-23,4.46*S,21},{4.21,.84,1.77},Ink);
        M.Egg({-25,4.86*S,21},{1.29,.59,1.36},Copper);
        M.Egg({-25,5.12*S,21},{.96,.55,1.04},Ink);
        M.Egg({-25.37,5.65*S,21.32},V(.26),Ivory,6,4);
    }
}

// Cut the repaired cloth and its running stitches on the same bowed
// surface. Both spars follow the straight top and bottom seams.
V Linen(double U,double H)
{
    double Belly=5.5*FMath::Sin(UE_PI*U)*FMath::Sin(UE_PI*H);
    return {-6+U*(36-17*H),7*H+Belly,16+39*H+U*(1+5*H)};
}

void Sail(Clay& M,Clay& Cloth)
{
    const Color Ash=Dye(0x94532e),Cream=Dye(0xffedbc),Red=Dye(0xc23e2c);
    M.Rod({-6,-2.5,2},{-6,9,66},1.35,.79,Ash);
    for(double H:{0.,1.}){
        M.Rod(Linen(-.1,H),Linen(1.06,H),.97,.69,Ash);
        for(int I=-1;I<=1;++I){
            V Knot=Linen(0,H)+V(0,0,I*1.05);
            M.Rod(Knot-V(0,0,.5),Knot+V(0,0,.5),1.64,1.71,Cord);
        }
    }
    for(int I=0;I<12;++I)for(int J=0;J<12;++J){
        bool Patch=I>=3&&I<8&&J>=3&&J<7;
        Color C=Patch?Dye(0x20767b):J==1||J==10?Cream:J<6?Red:Dye(0xdf5a33);
        double U=I/12.,H=J/12.,D=1./12;
        Cloth.Quad(Linen(U,H),Linen(U+D,H),Linen(U+D,H+D),Linen(U,H+D),C);
    }
    for(int I=0;I<5;++I)for(double J:{3.,7.})
        Cloth.Rod(Linen((3.2+I)/12,J/12),Linen((3.8+I)/12,J/12),.25,.25,Cream,5);
    for(int I=0;I<4;++I)for(double J:{3.,8.})
        Cloth.Rod(Linen(J/12,(3.2+I)/12),Linen(J/12,(3.8+I)/12),.25,.25,Cream,5);
    Cloth.Quad({-6,9,60},{-15,7,61},{-16,7,66},{-6,9,65},Red);
    Cloth.Tri({-15,7,61},{-24,9,59},{-16,7,66},Red);
    Cloth.Tri({-16,7,66},{-25,9,66},{-15,7,63},Red);
    Cloth.Finish(.1f);
}

void Mooring(Clay& M)
{
    M.Rod(Peg-V(0,0,24),Peg+V(0,0,5),4.25,3.7,Dye(0x73442a),10);
    M.Rod(Peg+V(0,0,5),Peg+V(0,0,5.5),3.7,3.2,Dye(0xd3a15a),10);
    for(int I=0;I<7;++I){
        V P=Peg-V(0,0,1.12*I);
        M.Rod(P,P+V(0,0,1),4.34,4.58,I%2?Cord:Dye(0xd99648),12);
    }
    for(int I=0;I<3;++I){
        V Bloom=Peg+V(5+I*5,I%2?-6:2,9+5*FMath::Sin(I*3.7));
        M.Rod(Peg+V(2,0,-7),Bloom,.54,.34,Dye(0x61803a),5);
        for(int J=0;J<7;++J){
            FRotator Turn(12,J*360./7,0);
            M.Egg(Bloom+Turn.Vector()*2.36,{2.09,1.12,.48},Dye(0xfff4d6),6,3,Turn);
        }
        M.Egg(Bloom+V(0,0,.41),{1.57,1.57,1.08},Dye(0xf59b21),7,4);
    }
}

// Break the wake into tapered crests at two heights. The little
// outer flecks sink away first as the rushes lose momentum.
void Ripples(Clay& M)
{
    FRandomStream G(2183);
    for(double Side:{-1.,1.})for(int J=0;J<5;++J){
        double Start=G.FRandRange(-.2,.07)+J*.68;
        double Length=G.FRandRange(.28,.61);
        double Height=G.FRandRange(.22,.62);
        auto Rim=[&](double T,double Offset){
            double A=Start+Length*T;
            return V((28+Offset)*FMath::Cos(A),Side*(17+Offset)*FMath::Sin(A),Height);
        };
        const Color Foam=Dye(J%2?0x92beb0:0x76a79f,G.FRandRange(.72,1.16));
        for(int I=0;I<6;++I){
            double T=I/6.,U=(I+1)/6.;
            M.Quad(Rim(T,0),Rim(T,.13+1.3*FMath::Sin(UE_PI*T)),
                   Rim(U,.13+1.3*FMath::Sin(UE_PI*U)),Rim(U,0),Foam);
        }
        for(int I=0;I<3;++I){
            V P=Rim(G.FRand(),G.FRandRange(2,6))-V(0,0,.36);
            M.Egg(P,{G.FRandRange(.48,1.63),.47,.16},Dye(0xb2d6ca),6,3);
        }
    }
}
}

void AWalker::ReedBoat()
{
    using namespace ReedCraft;
    auto* Root=Land->GetOwner();
    Clay Hull,Cloth,Stake,Wake,Thread;
    Raft(Hull);
    Passenger(Hull);
    Sail(Hull,Cloth);
    auto* Boat=Hull.Mount(Root,Lit,Land);
    Parts.Add(HullName,Boat);
    Cloth.Mount(Root,Handwork,Boat,true,true);
    Mooring(Stake);
    Stake.Mount(Root,Lit,Land)->SetRelativeLocation(V(XY(BoatSpot()),Glenoran::WaterZ));
    Thread.Rod({0,0,0},{1,0,0},.51,.51,Cord,6);
    for(FName Key:Lines)Parts.Add(Key,Thread.Mount(Root,Lit,Land,false));

    Ripples(Wake);
    Parts.Add(WakeName,Wake.Mount(Root,Lit,Land,false));
    ShowBoat();
}

void AWalker::ShowBoat()
{
    using namespace ReedCraft;
    const double T=Day.Road.BoatAge;
    const double Out=Ease(.25,2.3,T)-Ease(2.3,5.6,T);
    const double Drift=Ease(.55,3.25,T)-Ease(3.25,5.6,T);
    const double Turn=Ease(.25,1.6,T)-Ease(1.6,3.1,T);
    const double Return=Ease(2.3,3.8,T)-Ease(3.8,5.6,T);
    const double Ripple=Ease(.25,.65,T)-Ease(4.6,5.6,T);
    const V Water(XY(BoatSpot()),Glenoran::WaterZ);
    const V Center=Water+V(-54*Drift,84*Out,.72*Ripple*FMath::Sin(7*T));
    const FRotator Heel(2*Ripple*FMath::Sin(6*T),-27*Turn+16*Return,4*Ripple*FMath::Sin(5*T));
    Parts.FindChecked(HullName)->SetRelativeLocationAndRotation(Center,Heel);

    // Pay thread off the peg. Keep both ends pinned as the boat heels
    // and let the slack dip again as the boat comes alongside.
    const V Start=Water+Peg,End=Center+Heel.RotateVector(Cleat);
    const V Middle=(Start+End)*.5-V(0,0,7-5*Out);
    const V Knots[]={Start,Middle,End};
    for(int I=0;I<2;++I){
        V Span=Knots[I+1]-Knots[I];
        auto* Line=Parts.FindChecked(Lines[I]).Get();
        Line->SetRelativeLocationAndRotation(Knots[I],Span.Rotation());
        Line->SetRelativeScale3D({Span.Size(),1,1});
    }
    auto* Wavelet=Parts.FindChecked(WakeName).Get();
    Wavelet->SetRelativeLocationAndRotation({Center.X,Center.Y,Glenoran::WaterZ-1+1.39*Ripple},
                                           FRotator(0,Heel.Yaw,0));
    Wavelet->SetRelativeScale3D({1+.19*Ripple,1+Ripple*(.5+.04*FMath::Sin(T*8)),1});
}
