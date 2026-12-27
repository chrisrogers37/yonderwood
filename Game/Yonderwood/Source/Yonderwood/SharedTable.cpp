#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

void AWalker::SeatPlayer(AHands* Hands,float Dt)
{
    auto& Meal=Day.Dinner;
    if(!Meal.Seated&&Meal.Blend<=0)return;
    const double Before=Ease(0.,1.,Meal.Blend);
    Meal.Advance(Dt,Day.Plot.Shared>0);
    const double AtSeat=Ease(0.,1.,Meal.Blend);
    // Only the viewpoint moves to the blocked chair. The walker stays on
    // clear floor. A drag overrides the turn even while settling in.
    if(!Hands->Delta.IsNearlyZero())Day.SeatYaw=Day.SeatPitch=0;
    if(Meal.Seated){
        Heading+=Day.SeatYaw*(AtSeat-Before);
        Tilt=FMath::Clamp(Tilt+Day.SeatPitch*(AtSeat-Before),-82.,82.);
    }
    FVector Seat(Map.HisChair()+Point(12,0),Map.TableZ+43);
    Eye->SetRelativeLocation(FMath::Lerp(Eye->GetRelativeLocation(),Seat-Position,AtSeat));
}

namespace
{
void Soup(Clay& Stock,Clay& Roots,FRandomStream& G)
{
    Stock.Rod({0,0,5.2},{0,0,7.72},8.,10.48,Dye(0xb06124),52);
    for(int I=0;I<68;++I){
        double A=G.FRand()*2*UE_PI;
        double R=FMath::Sqrt(G.FRand())*9.4;
        V P(R*FMath::Cos(A),R*FMath::Sin(A),7.75);
        double W=G.FRandRange(.11,.42);
        Stock.Egg(P,{W,W,.065},Dye(I%3?0xe69d36:0x723415),7,4);
    }
    for(int I=0;I<11;++I){
        double A=I*2.41;
        double R=2.7+I*.53;
        V P(R*FMath::Cos(A),R*FMath::Sin(A),7.87);
        Stock.Egg(P,{1.5,.42,.19},Dye(0xf4c573),10,5,FRotator(1,I*67.,0));
        Stock.Egg(P+V(.45,-.5,.07),{.85,.24,.13},Dye(0x47713a),9,4,FRotator(0,18+I*41,0));
        if(I%2==0){
            Roots.Box(P+V(-.7,.38,.02),{2.25,1.82,1.07},Dye(I%4?0xffcf77:0xffe3a1),FRotator(7,37*I,11));
            Roots.Egg(P+V(.34,.38,.32),{.84,.43,.2},Dye(0x99444c),10,6,FRotator(0,27*I,0));
        }
    }
}

void Candle(Clay& Brass,Clay& Flame,V Base,FRandomStream& G)
{
    auto Gold=Dye(0xb58547),Dark=Dye(0x725037),Wax=Dye(0xf4d694);
    V Up(0,0,1);
    Brass.Rod(Base,Base+Up,7.,8.,Dark,32);
    Brass.Rod(Base+Up,Base+Up*1.4,8.,8.2,Gold,32);
    Brass.Rod(Base+Up*1.4,Base+Up*1.6,7.63,7.65,Dark,32);
    Brass.Rod(Base+Up,Base+Up*5,5,2.6,Gold,32);
    Brass.Rod(Base+Up*5,Base+Up*8,2.6,4.,Dark,32);
    Brass.Rod(Base+Up*7.7,Base+Up*8.3,4.3,4.4,Gold,32);
    Brass.Rod(Base+Up*8,Base+Up*20,3.16,2.85,Wax,32);
    for(int I=0;I<12;++I){
        const double T=I*2.4,H=G.FRandRange(1.2,4.3);
        V P=Base+V(2.83*FMath::Cos(T),2.83*FMath::Sin(T),20);
        Brass.Egg(P-Up*H,{.46,.48,H+.14},Dye(0xffe2aa),9,7);
    }
    Brass.Rod(Base+Up*20,Base+Up*21.4,.18,.14,Dye(0x563428));
    Flame.Egg({0,0,1.55},{.8,.8,1.63},Dye(0xffbf48,2.2),14,9);
    Flame.Rod({0,0,1.7},{.33,.05,4.6},.78,.04,Dye(0xffeb9a,2.4),14);
}
}

void AWalker::LayTable()
{
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+851);
    Clay Boards,Brass,Flame;
    Boards.Joinery=true;
    const V Center(-60,-2770,104.6);
    Boards.Rod(Center,Center+V(0,0,1.57),17.,17.1,Dye(0x87582f),44);
    for(int I=0;I<42;++I){
        V P=Center+V(G.FRandRange(-14.,-8.),G.FRandRange(-7.,7.),1.71);
        Boards.Egg(P,{.29,.23,.16},Dye(I%2?0x9b5323:0xeab077),6,4);
    }
    Boards.Mount(Root,Grain,Land);
    V Base(-60,-2724,104.6);
    Candle(Brass,Flame,Base,G);
    Brass.Mount(Root,Lit,Land);
    auto* Wick=Flame.Mount(Root,Glow,Land,false);
    Wick->SetRelativeLocation(Base+V(0,0,21.));
    Parts.Add(TEXT("TableFlame"),Wick);
    for(int I=0;I<2;++I){
        Clay Stock,Roots;
        Soup(Stock,Roots,G);
        auto Plate=[&](Clay& M,FName Name){
            auto* Food=M.Mount(Root,Lit,Land,false);
            Food->SetRelativeLocation(V(Map.Places[I],Map.TableZ+1));
            Food->SetVisibility(false);
            Parts.Add(Name,Food);
        };
        Plate(Stock,I?TEXT("Broth1"):TEXT("Broth0"));
        Plate(Roots,I?TEXT("Roots1"):TEXT("Roots0"));
    }
}

void AWalker::ShowSupper()
{
    auto Piece=[&](FName Name){return Parts.FindChecked(Name).Get();};
    const auto& Meal=Day.Dinner;
    const double T=Meal.Elapsed;
    auto* Flame=Piece(TEXT("TableFlame"));
    Flame->SetRelativeRotation(FRotator(5*FMath::Sin(Day.Time*5.3),0,4*FMath::Sin(Day.Time*7)));
    Flame->SetRelativeScale3D({1.,1.,1.+.085*FMath::Sin(Day.Time*9.8)});
    for(int I=0;I<2;++I){
        auto* Stock=Piece(I?TEXT("Broth1"):TEXT("Broth0"));
        auto* Roots=Piece(I?TEXT("Roots1"):TEXT("Roots0"));
        Stock->SetVisibility(Meal.Served());
        Roots->SetVisibility(Meal.FromGarden());
        double Fill=.28+.72*Ease(.0,.52,T);
        V Scale(.45+.55*Fill,.45+.55*Fill,Fill);
        Stock->SetRelativeScale3D(Scale);
        Roots->SetRelativeScale3D(Scale);
    }
    // Keep his bite over the actual table, even if he looks away.
    const V Place(Map.Places[0],Map.TableZ+1.);
    const V Start=Place+V(2.,23.,.12);
    const double Take=Ease(.76,1.56,T);
    const double Dip=Ease(1.61,1.99,T)*(1.-Ease(2.14,2.44,T));
    const double Bite=Ease(2.38,3.43,T);
    V Bread=FMath::Lerp(Start,Place+V(0.,2.,12.),Take);
    Bread.Z+=6.8*FMath::Sin(UE_PI*Take)-3.95*Dip;
    const V Mouth(Map.HisChair()+Point(25.,1.),Map.TableZ+29.);
    Bread=FMath::Lerp(Bread,Mouth,Bite);
    Bread.Z+=5*FMath::Sin(UE_PI*Bite);
    const FRotator Turn(-8.*Take+21.*Bite,-21.-17*Take,-19*Dip);
    auto* Heel=Piece(TEXT("SupperCrust"));
    Heel->SetVisibility(T<3.42);
    Heel->SetRelativeLocationAndRotation(Bread,Turn);
    if(!Meal.Seated||T<.16||T>=3.52)return;
    const double Reach=Ease(.16,.76,T);
    V Palm=FMath::Lerp(Place+V(-51.,46.,-6.),Bread+V(-2.,6.9,7.8),Reach);
    Palm.Z+=12*FMath::Sin(Reach*UE_PI);
    FRotator Facing(-26.+12*Bite,-19.-24*Bite,8.);
    const auto& View=Eye->GetComponentTransform();
    Poses[1]={Grip::Dip,View.InverseTransformPosition(Palm),View.InverseTransformRotation(Facing.Quaternion()).Rotator()};
}
