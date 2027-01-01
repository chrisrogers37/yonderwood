#include "Evening.h"
#include "VillageExterior.h"
#include "Woodwork.h"
#include "WheelSound.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
const V MillAxle=Village::Vector(Village::MillFrame.World(Village::Axle));
const V Race=Village::Vector(Village::MillFrame.World({0,1,0}))-Village::Vector(Village::MillFrame.Origin);
using Farm::WheelSound::PaddleCount;
using Farm::WheelSound::DegreesPerSecond;
using Farm::WheelSound::PaddleInterval;
const FName FrothNames[]={TEXT("MillFrothA"),TEXT("MillFrothB"),TEXT("MillFrothC")};

// Local X heads upstream, Y points along the spindle into the mill.
void Bearings(Clay& Frame,FRandomStream& G)
{
    const Color Oak=Dye(0x724125),Iron=Surface(Dye(0x383533),.8f);
    Frame.Joinery=true;
    Frame.Box({0,180,0},{120,28,94},Oak);
    for(double S:{-1.,1.}){
        Hew(Frame,G,{48*S,164,-92},{48*S,164,54},14,17,Dye(0x54301d));
        Hew(Frame,G,{48*S,164,-80},{48*S,128,-28},13,12,Oak);
        Frame.Rod({48*S,157,30},{48*S,151,30},3,3,Iron);

        V Foot(70*S,-104,-298);
        Hew(Frame,G,Foot,Foot+V(0,0,274),26,29,Oak);
        Hew(Frame,G,Foot+V(0,0,157),{14*S,-104,-35},16,17,Dye(0x905b34));
        Frame.Box({70*S,-104,-44},{29,34,9},Iron);
        Frame.Rod({70*S,-118,-28},{70*S,-125,-28},4,4,Iron);
    }
    for(double Y:{-104.,140.}){
        EasedBoard(Frame,{0,Y,-28},{Y<0?100.:66.,0,0},{0,22,0},21,Oak);
        Frame.Box({0,Y,4},{63,35,46},Dye(0x93582e));
        Frame.Box({0,Y,27},{77,39,8},Dye(0x61351f));
        for(double S:{-1.,1.}){
            Frame.Box({26*S,Y,5},{6,40,54},Iron);
            Frame.Box({26*S,Y,31},{6,40,4},Iron);
        }
        Frame.Rod({0,Y-20,0},{0,Y+20,0},21,21,Iron,24);
    }
}

void Runner(Clay& Wheel,FRandomStream& G)
{
    const V Shaft(0,1,0);
    const Color Iron=Dye(0x393333),Brass=Dye(0xc88742);
    Wheel.Rod(-Shaft*137,Shaft*210,16,16,Dye(0x754526),12);
    Wheel.Rod(-Shaft*62,Shaft*62,34,34,Dye(0x98582d),16);
    for(double S:{-1.,1.}){
        Wheel.Rod(Shaft*(54*S),Shaft*(60*S),36,36,Iron,24);
        Wheel.Rod(Shaft*(62*S),Shaft*(65*S),25,25,Brass,16);
        Wheel.Rod(Shaft*(67*S),Shaft*(74*S),18,18,Iron,16);
    }
    // Two open spoke frames share a row of replaceable float boards.
    const double Step=2*UE_PI/PaddleCount;
    for(int I=0;I<PaddleCount;++I){
        double A=I*Step;
        V Radial(FMath::Cos(A),0,FMath::Sin(A)),Tangent(-Radial.Z,0,Radial.X);
        V Float=Radial*213;
        EasedBoard(Wheel,Float,Shaft*54,Radial*17,6,Dye(0x91542b,G.FRandRange(.7,1.14)));
        EasedBoard(Wheel,Float+Radial*13,Shaft*54.2,Radial*3.8,6.8,Dye(0x603b2b));
        for(double S:{-1.,1.}){
            V Side=Shaft*(46*S);
            if(I%3==0){
                EasedBoard(Wheel,Side+Radial*104,Radial*80,Tangent*9,13,Dye(0xae6836));
                EasedBoard(Wheel,Side+Radial*48,Radial*9,Tangent*11,14,Iron);
            }
            double HalfSpan=190*FMath::Tan(Step*.5);
            EasedBoard(Wheel,Side+Radial*190,Tangent*HalfSpan,Radial*13,15,
                       Dye(0x794222,G.FRandRange(.81,1.18)));
            // Stagger the seam of the outer cheek over the rim joint.
            V Mid=Radial*FMath::Cos(Step*.5)+Tangent*FMath::Sin(Step*.5);
            EasedBoard(Wheel,Shaft*(55*S)+Mid*190,(Mid^Shaft)*HalfSpan,Mid*8,4,Dye(0xb2753f));
            V Bolt=Side+Radial*190;
            Wheel.Rod(Bolt,Bolt+Shaft*(13*S),5,5,Iron);
            Wheel.Rod(Bolt+Shaft*(13*S),Bolt+Shaft*(15*S),2.8,2.4,Brass,6);
        }
    }
}
}

void AWalker::PrepareMillWheel()
{
    auto* Root=Land->GetOwner();
    FRandomStream G(33642);
    Clay Frame,Wheel,Spray;
    Bearings(Frame,G);
    auto* Base=Frame.Mount(Root,Grain,Land);
    Base->SetRelativeLocationAndRotation(MillAxle,FRotator(0,Farm::Village::MillFrame.Heading(90),0));
    Runner(Wheel,G);
    // Keep the moving timber free of the static world's projected grain.
    Parts.Add(TEXT("MillWheel"),Wheel.Mount(Root,Lit,Base));
    Farm::Village::RegisterWheel(Map);

    for(FName Name:FrothNames){
        Clay Wake;
        for(int I=0;I<30;++I){
            double Y=G.FRandRange(-49,49);
            double X=G.FRandRange(-16,11)-.006*Y*Y;
            Wake.Egg({X,Y,G.FRandRange(-1,1)},{G.FRandRange(3,12),G.FRandRange(2,5),1.8},
                     Dye(I%3?0x99cfcb:0x5eadaf),6,4);
        }
        Parts.Add(Name,Wake.Mount(Root,Lit,Base,false));
    }
    for(int I=0;I<21;++I)
        Spray.Egg({G.FRandRange(-7,7),G.FRandRange(-53,53),G.FRandRange(-4,4)},
                  {1.2,1.2,G.FRandRange(1,3)},Dye(0xb1e2de),5,4);
    Parts.Add(TEXT("MillSpray"),Spray.Mount(Root,Lit,Base,false));
    ShowMillWheel();
}

void AWalker::ShowMillWheel()
{
    // The falling stream intersects the downstream 230 cm tip at -111.7 degrees.
    double Phase=Day.Time/PaddleInterval;
    Parts.FindChecked(TEXT("MillWheel"))->SetRelativeRotation(
        FRotator(-111.7-FMath::Fmod(Day.Time*DegreesPerSecond,360.),0,0));
    auto SurfacePoint=[](double X){
        double Z=Valley::Water(XY(MillAxle+Race*X))-MillAxle.Z;
        return V(X,0,Z+2);
    };
    for(int I=0;I<UE_ARRAY_COUNT(FrothNames);++I){
        double Age=FMath::Fmod(Phase+I,double(UE_ARRAY_COUNT(FrothNames)))*PaddleInterval;
        auto* Wake=Parts.FindChecked(FrothNames[I]).Get();
        Wake->SetRelativeLocationAndRotation(SurfacePoint(-85-99*Age),FRotator(4.69,0,0));
        double Foam=Ease(0,.14,Age)*Ease(3*PaddleInterval,.85,Age);
        Wake->SetRelativeScale3D({Foam,1+.2*Age,Foam});
    }
    double T=FMath::Fmod(Phase,1.)*PaddleInterval;
    auto* Spray=Parts.FindChecked(TEXT("MillSpray")).Get();
    Spray->SetRelativeLocation(SurfacePoint(-85)+V(-82*T,0,132*T-490*T*T));
    Spray->SetRelativeScale3D({1.,1.+.7*T,Ease(.29,.21,T)});
}
