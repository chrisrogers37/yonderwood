#include "Evening.h"
#include "Clay.h"
#include "RiverBanks.h"
#include "ValleyAir.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// A low ridge pierces the surface in the middle first. Its tapered ends
// disappear into the water before the batch returns to its starting point.
void ThreadOfWater(Clay& M,V Centre,V Along,V Across,Color Tint)
{
    const V Tip=Centre-V(0,0,2.4);
    const V A=Tip-Along,B=Tip+Along,C=Centre+Across,D=Centre-Across;
    M.Tri(A,D,Centre,Tint);
    M.Tri(A,Centre,C,Tint);
    M.Tri(Centre,D,B,Tint);
    M.Tri(Centre,B,C,Tint);
}

Color LakePigment(Point P,double L)
{
    // Scalloped tongues of reflected canopy, cut up by cross ripples.
    const double X=P.X-3020,Y=P.Y-7690;
    const double Break=FMath::Sin(.069*X+.017*Y)+.6*FMath::Sin(.031*Y-.043*X);
    const double Trees=Wave(4*X,4*Y)+.19*Break;
    const double Edge=L+80*Break+330*Trees;
    const double Shadow=Ease(-850,-170,Edge)*(1.-Ease(-290,-65,L));
    const double Sky=Ease(-.62,.81,Wave(X,Y)+.18*Break);
    Color C=FMath::Lerp(Dye(0x173c50),Dye(0x37687b),float(Sky));
    C=FMath::Lerp(C,Dye(0x102f31),float(.86*Shadow));
    const double Shelf=L+23*Break+42*Trees;
    C=FMath::Lerp(C,Dye(0x498879),float(Ease(-330,-95,Shelf)));
    return FMath::Lerp(C,Dye(0x998f61),float(Ease(-122,12,Shelf)));
}

const FName LakeBands[]={TEXT("LakeCatspawA"),TEXT("LakeCatspawB"),TEXT("LakeCatspawC")};

void WindPrints(Clay& M,FRandomStream& R)
{
    for(int I=0;I<115;++I){
        Point P(R.FRandRange(1530,4510),R.FRandRange(5300,10060));
        if(Valley::Lake(P)>-235)continue;
        const double A=R.FRandRange(-.02,.66);
        const Point Windward(FMath::Cos(A),FMath::Sin(A)),Along(-Windward.Y,Windward.X);
        const int Count=R.RandRange(3,8);
        for(int J=0;J<Count;++J){
            Point Q=P+Windward*(17.*J)+Along*R.FRandRange(-62,62);
            const double Radius=R.FRandRange(19,83);
            if(Valley::Lake(Q)>-210)continue;
            const Color Tint=Dye(J%3?0x609096:0x1a444c,R.FRandRange(.65,1.08));
            ThreadOfWater(M,V(Q,70+R.FRandRange(-.8,.45)),V(Along*Radius,0),
                          V(-Windward*R.FRandRange(1.3,5.6),0),Tint);
        }
    }
}

// Displacements in Y and X per second of downstream travel. The straight
// mill race carries the wheel's froth on past the end of its paddle wake.
struct CreekRun
{
    FName Names[3];
    double Speed,Slope,Period;
};
const CreekRun CreekRuns[]={
    {{TEXT("CreekTraceA"),TEXT("CreekTraceB"),TEXT("CreekTraceC")},36,.61,1.81},
    {{TEXT("SpanTraceA"),TEXT("SpanTraceB"),TEXT("SpanTraceC")},53,1.06,1.49},
    {{TEXT("RaceTraceA"),TEXT("RaceTraceB"),TEXT("RaceTraceC")},91,-.046,1.32}
};

void CreekCurrent(Clay& M,FRandomStream& R,double Y,double Offset,bool Fast)
{
    const double Bend=(Valley::Stream(Y+24)-Valley::Stream(Y-24))/48.;
    const V Along(Bend,1,.082),Side(-1,Bend,.082*Bend);
    V P(Valley::Stream(Y)+Offset,Y,Valley::Water({0,Y})+R.FRandRange(-.8,.6));
    const int Count=Fast?R.RandRange(2,5):R.RandRange(1,3);
    for(int J=0;J<Count;++J){
        V Q=P+Along*R.FRandRange(-23,23)+Side*R.FRandRange(-9,9);
        const double Size=R.FRandRange(4,Fast?32:21);
        ThreadOfWater(M,Q,Along*Size,Side*R.FRandRange(.65,2.6),
            Dye(J?0x79b3b1:0xc0dcd2,R.FRandRange(.72,1.04)));
    }
}
}

void AWalker::Headwaters(FRandomStream& G)
{
    auto* Root=Land->GetOwner();
    FRandomStream R(18354);
    Clay Pond,Water,Foam[UE_ARRAY_COUNT(CreekRuns)][3];
    for(int I=0;I<=85;++I)for(int J=0;J<=133;++J)
    {
        Point P(880+I*46,4550+J*46);
        double L=Valley::Lake(P);
        auto C=LakePigment(P,L);
        C*=G.FRandRange(.93,1.06);
        int K=Pond.Add(V(P,70+G.FRandRange(-.36,.36)),V(0,0,1),C);
        if(I&&J&&L<100){Pond.Face(K-135,K-1,K);Pond.Face(K-135,K,K-134);}
    }
    Pond.Mount(Root,Pool,Land,false);
    for(FName Name:LakeBands){
        Clay Crests;
        WindPrints(Crests,R);
        Parts.Add(Name,Crests.Mount(Root,Pool,Land,false));
    }
    for(int I=0;I<=432;++I)
    {
        double Y=-9650+I*40.,X=Valley::Stream(Y);
        for(int J=0;J<5;++J)
        {
            Point P(X+(J-2)*94,Y);
            const double Bend=Wave(X*.8,Y*4.)+.24*FMath::Sin(.037*Y+J);
            const bool Edge=J%4==0;
            auto C=FMath::Lerp(Dye(Edge?0x426557:0x20515d),Dye(Edge?0x859570:0x498d96),
                               float(Ease(-.88,.72,Bend+.44*(J==2))));
            C*=G.FRandRange(.83,1.1); C.A=G.FRand();
            int K=Water.Add(V(P,Valley::Water(P)+G.FRandRange(-1.2,1.2)-16*(1-Ease(-130,0,Valley::Lake(P)))),V(0,0,1),C);
            River::ShapeWater(Water,K);
            if(I&&J&&!River::OpenWaterRow(Y-20.)){Water.Face(K-6,K-5,K); Water.Face(K-6,K,K-1);}
        }
        if(I%2==0 && Valley::Lake({X,Y})>0){
            // Preserve the landscape stream's draw even in the flat outlet.
            double Offset=G.FRandRange(-85,85);
            if(Y<7220)CreekCurrent(Foam[0][R.RandRange(0,2)],R,Y,Offset,false);
        }
    }
    for(int J=0;J<3;++J){
        for(int I=0;I<15;++I){
            const double Y=R.FRandRange(-1430,-615);
            CreekCurrent(Foam[1][J],R,Y,R.FRandRange(-56,56),true);
            const double Race=R.FRandRange(690,1430);
            const double Spread=29+Ease(1430,750,Race)*48;
            CreekCurrent(Foam[2][J],R,Race,R.FRandRange(-Spread,Spread),true);
        }
    }
    Lakeside();
    River::FordRipples(Water);
    Water.Mount(Root,Flow,Land,false);
    for(int I=0;I<UE_ARRAY_COUNT(CreekRuns);++I)for(int J=0;J<3;++J){
        auto* Mesh=Foam[I][J].Mount(Root,Lit,Land,false);
        if(!I&&!J)StreamLines=Mesh;
        else Parts.Add(CreekRuns[I].Names[J],Mesh);
    }
}

void AWalker::ShowHeadwaters()
{
    const double T=Day.Time;
    const auto Air=Farm::ValleyAir::Sample(T);
    Pool->SetScalarParameterValue(TEXT("Seconds"),.55*T+.018*Air.Travel);
    Flow->SetVectorParameterValue(TEXT("Breeze"),Color(1.8*Air.Sway,1.2*Air.Cross,2.1*FMath::Sin(T*1.8),0));
    for(int I=0;I<UE_ARRAY_COUNT(LakeBands);++I){
        double Phase=FMath::Fmod(Air.Travel/(119.+8*I)+I/3.,1.);
        double X=(Phase-.5)*(119.+8*I);
        double Lift=Ease(0,.29,Phase)*Ease(1,.74,Phase);
        Parts.FindChecked(LakeBands[I])->SetRelativeLocation(
            {X,.32*X+3*Air.Cross,-1.6+Lift*(2.42+Air.Gust)});
    }
    for(int I=0;I<UE_ARRAY_COUNT(CreekRuns);++I)for(int J=0;J<3;++J){
        const CreekRun& Lane=CreekRuns[I];
        double Phase=FMath::Fmod(T/Lane.Period+J/3.,1.);
        double Y=(.5-Phase)*Lane.Speed*Lane.Period;
        double Lift=Ease(0,.26,Phase)*Ease(1,.74,Phase);
        USceneComponent* Mesh=!I&&!J?StreamLines.Get():Parts.FindChecked(Lane.Names[J]).Get();
        Mesh->SetRelativeLocation({Lane.Slope*Y,Y,.082*Y-5.6+8.3*Lift+FMath::Sin(T*1.8)});
    }
}
