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
    const bool WasServed=Meal.Served();
    Meal.Advance(Dt,Day.Plot.Shared>0);
    if(!WasServed&&Meal.Served())Meal.Recipe=Day.Plot.Recipe;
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
// Each row corresponds to a bit in Garden::Recipe, in planting order.
const FName BowlCuts[3][2]={{TEXT("Radish0"),TEXT("Radish1")},
    {TEXT("Turnip0"),TEXT("Turnip1")},{TEXT("GoldenBeet0"),TEXT("GoldenBeet1")}};

void Soup(Clay& Stock,Clay& Roots,Clay (&CropCuts)[3],FRandomStream& G,int Place)
{
    const V Up(0,0,1);
    Stock.Rod({0,0,5.2},{0,0,7.72},8.,10.62,Dye(0x95421c),52);
    for(int I=0;I<48;++I){
        double A=G.FRand()*2*UE_PI;
        double R=FMath::Sqrt(G.FRand())*9.85;
        V P(R*FMath::Cos(A),R*FMath::Sin(A),7.75);
        double W=G.FRandRange(.11,.42);
        Stock.Egg(P,{W,W,.065},Dye(I%3?0xe69d36:0x723415),7,4);
    }
    // Translucent-looking curls of onion remain visible between larger cuts.
    for(int I=0;I<9;++I){
        double A=I*2.41+Place;
        double R=2.5+I*.72;
        V P(R*FMath::Cos(A),R*FMath::Sin(A),7.78);
        auto Curl=[&](int J,double Radius){
            double T=A*3.+J*.39;
            return P+V(Radius*FMath::Cos(T),Radius*FMath::Sin(T),.08*FMath::Sin(J*.76));
        };
        for(int J=0;J<5;++J)
            Stock.Quad(Curl(J,1.),Curl(J,1.56),Curl(J+1,1.56),Curl(J+1,1.),Dye(0xffdb90));
        Stock.Egg(P,{.89,.29,.14},Dye(0x649046),8,4,FRotator(0,18+I*41,0));
    }
    // Three of each vegetable, interleaved to show every combination even
    // from low across the table. Vary the ladleful between the two places.
    for(int I=0;I<9;++I){
        double A=(I+.27+Place*.71)*2*UE_PI/9;
        double R=I%2?6.96:5.1;
        V P(R*FMath::Cos(A),R*FMath::Sin(A),7.99);
        FRotator Tilt(-9.-I,Place*51.+I*37,7.);
        V Axis=Tilt.RotateVector(Up);
        Clay& Cut=CropCuts[I%3];
        switch(I%3){
        case 0: // Scarlet peel framing a white radish slice.
            Cut.Rod(P-Axis*.73,P+Axis*.48,1.72,1.94,Dye(0xce123e),16);
            Cut.Rod(P+Axis*.47,P+Axis*.56,1.56,1.48,Dye(0xffdfd5),16);
            break;
        case 1: // Chunky hand-cut turnip, violet skin on one side.
            Cut.Box(P,{2.94,2.56,1.91},Dye(0xfff5cc),Tilt);
            Cut.Box(P+Tilt.RotateVector(V(-1.31,0,0)),{.36,2.58,1.94},Dye(0x92528c),Tilt);
            break;
        case 2: // Golden beet with rings of orange flesh.
            Cut.Rod(P-Axis*.78,P+Axis*.64,1.65,1.87,Dye(0xf08008),12);
            Cut.Rod(P+Axis*.63,P+Axis*.7,1.61,1.56,Dye(0xffdc25),12);
            Cut.Rod(P+Axis*.69,P+Axis*.75,1.08,1.,Dye(0xff9906),12);
            Cut.Rod(P+Axis*.74,P+Axis*.8,.62,.56,Dye(0xffe33a),12);
            break;
        }
    }
    for(int I=0;I<5;++I){
        FRotator Turn(9.,72.*I+Place*25,0);
        Roots.Egg(V(0,0,7.94)+Turn.Vector()*1.34,{1.29,.62,.22},Dye(I%2?0x3e793e:0x85a544),8,4,Turn);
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
    // Finger loop, thumb rest and the second lip of the wax catcher.
    auto Handle=[&](int I){
        double A=I*UE_PI/9.;
        return Base+V(0,8.8+3.57*FMath::Cos(A),5.+3.54*FMath::Sin(A));
    };
    for(int I=0;I<18;++I)Brass.Rod(Handle(I),Handle(I+1),.53,.53,Gold,6);
    Brass.Egg(Base+V(0,8.9,8.55),{1.58,2.76,.36},Gold,10,4);
    Brass.Rod(Base+Up*6.3,Base+Up*6.8,3.44,3.62,Gold,26);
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
    // An old bread peel. Keep the cut face and dip path clear.
    Boards.Rod(Center,Center+V(0,0,1.31),16.1,17.1,Dye(0x774727),44);
    Boards.Rod(Center+V(0,0,1.31),Center+V(0,0,1.57),17.1,16.5,Dye(0x996237),44);
    Boards.Box(Center+V(0,-21,.78),{5.8,15,1.53},Dye(0x936034));
    V End=Center+V(0,-28,0);
    Boards.Rod(End,End+V(0,0,1.54),3.28,3.24,Dye(0x936034),18);
    Boards.Rod(End+V(0,0,1.54),End+V(0,0,1.59),1.41,1.28,Dye(0x492c1c),14);
    for(int I=0;I<7;++I){
        V Cut=Center+V(-10.6-I*.57,0,1.6);
        Boards.Tri(Cut+V(-1,-6,0),Cut+V(.28,0,0),Cut+V(1,6,0),Dye(0x684127));
    }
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
        Clay Stock,Roots,CropCuts[3];
        Soup(Stock,Roots,CropCuts,G,I);
        auto Plate=[&](Clay& M,FName Name){
            auto* Food=M.Mount(Root,Lit,Land,false);
            Food->SetRelativeLocation(V(Map.Places[I],Map.TableZ+1));
            Food->SetVisibility(false);
            Parts.Add(Name,Food);
        };
        Plate(Stock,I?TEXT("Broth1"):TEXT("Broth0"));
        Plate(Roots,I?TEXT("Roots1"):TEXT("Roots0"));
        for(int K=0;K<3;++K)Plate(CropCuts[K],BowlCuts[K][I]);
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
        for(int K=0;K<3;++K){
            auto* Cut=Piece(BowlCuts[K][I]);
            bool Visible=Meal.FromGarden()&&(Meal.Recipe&(1<<K));
            Cut->SetVisibility(Visible);
            if(Visible)Cut->SetRelativeScale3D(Scale);
        }
    }
    // Keep his bite over the actual table, even if he looks away.
    const V Place(Map.Places[0],Map.TableZ+1.);
    const V Start=Place+V(2.,23.,.12);
    const double Take=Ease(.76,1.56,T);
    const double Dip=Ease(1.61,1.99,T)*(1.-Ease(2.14,2.44,T));
    const double Bite=Ease(2.38,3.43,T);
    V Bread=FMath::Lerp(Start,Place+V(0.,2.,12.),Take);
    Bread.Z+=6.8*FMath::Sin(UE_PI*Take)-3.95*Dip;
    // Finish below the seated eye, approaching from the right. The wrist
    // clears the line of sight to Etta as the crust disappears from view.
    const V Mouth(Map.HisChair()+Point(17.,1.),Map.TableZ+23.);
    Bread=FMath::Lerp(Bread,Mouth,Bite);
    Bread+=V(0.,7.,4.)*FMath::Sin(UE_PI*Bite);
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
