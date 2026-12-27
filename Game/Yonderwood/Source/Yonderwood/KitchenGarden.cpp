#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"

using namespace Farm;
namespace
{
struct Variety
{
    const TCHAR* Name;
    uint32 Root, Leaf, Rib;
};
const Variety& Seed(int Row)
{
    static const Variety Types[]={
        {TEXT("radishes"),0xc92f49,0x608639,0xbcc676},
        {TEXT("turnips"),0x995378,0x486f45,0xc8c677},
        {TEXT("golden beets"),0xde8c2d,0x426433,0xea9a43}
    };
    return Types[Row%UE_ARRAY_COUNT(Types)];
}
FName RowPart(int Row,const TCHAR* Part)
{
    return FName(*FString::Printf(TEXT("Row%d%s"),Row,Part));
}

// Curved blades with folded edges. The center vein and tip bend with the
// blade while the stalk stays anchored below the crown.
void Leaf(Clay& M,V Base,FRandomStream& G,const Variety& Type,double Size,double Angle)
{
    const V Dir=FRotator(0,Angle,0).Vector(),Side(-Dir.Y,Dir.X,0);
    const double L=Size*G.FRandRange(.8,1.25), Rise=G.FRandRange(.55,1.32);
    const float Gain=G.FRandRange(.76,1.21);
    const double Bend=G.FRandRange(-.25,.25);
    int Prev=-1;
    for(int I=0;I<=7;++I){
        const double T=I/7., Mid=FMath::Sin(UE_PI*T);
        const double Width=L*(.017+.34*Mid*Ease(.12,.53,T)*(I%2?.87:1));
        const V Center=Base+L*(Dir*(.25*T+.63*T*T)+Side*(Bend*T*T)+V(0,0,T*Rise+.29*Mid));
        const V Normal=(V(0,0,.25+1.26*T)-Dir*(Rise+.29*UE_PI*FMath::Cos(UE_PI*T))).GetSafeNormal();
        const float Flex=.52f*T*T;
        const Color Green=Surface(Dye(Type.Leaf,Gain*float(.64+.64*T)),Flex);
        const double Rib=L*(.011-.010*T);
        int K=M.Add(Center-Side*Width+V(0,0,Width*(.13+.18*FMath::Sin(Angle+I))),Normal*.96+Side*.22,Green);
        M.Add(Center-Side*(Rib*1.7),Normal,Surface(Green*.79f,Flex));
        M.Add(Center-Side*Rib,Normal,Surface(Dye(Type.Rib,.77),Flex));
        M.Add(Center+Side*Rib,Normal,Surface(Dye(Type.Rib,.85),Flex));
        M.Add(Center+Side*(Rib*1.7),Normal,Surface(Green*.86f,Flex));
        M.Add(Center+Side*Width+V(0,0,Width*(.16-.13*FMath::Cos(Angle+I))),Normal*.96-Side*.22,Green);
        if(Prev>=0)for(int J=0;J<5;++J){
            M.Face(Prev+J,K+J,K+J+1);
            M.Face(Prev+J,K+J+1,Prev+J+1);
        }
        Prev=K;
    }
}
void Vegetable(Clay& M,V Base,FRandomStream& G,int Row,bool Mature)
{
    const auto& Type=Seed(Row);
    const double Scale=G.FRandRange(.84,1.14);
    if(Mature){
        const double R=(Row%3==0?7.:9.)*Scale;
        const int First=M.Colors.Num();
        M.Egg(Base+V(0,0,R*.48),{R,R,R*1.08},Dye(Type.Root,G.FRandRange(.9,1.2)),14,9);
        for(int I=First;I<M.Colors.Num();++I){
            const float Crown=Ease(.05,.96,(M.Points[I].Z-Base.Z)/R);
            M.Colors[I]=Surface(FMath::Lerp(Dye(0xf1dbac),M.Colors[I],Crown),0);
        }
        Base.Z+=R*1.34;
    }
    double A=G.FRandRange(0,360);
    for(int J=0;J<(Mature?8:5);++J)
        Leaf(M,Base,G,Type,Scale*(Mature?22.:15.),A+J*137.51);
}

// Follow the slope of the plot so that soil, plants and walking agree.
double SoilHeight(Point P,int Row)
{
    double Across=(P.Y-Valley::Plant(Row,0).Y)/44.;
    return Valley::Height(P)+9.-6.*Sq(Across)+.9*FMath::Sin(P.X*.17+P.Y*.04)+.6*FMath::Sin(P.Y*.48);
}
void Soil(Clay& M,int Row,FRandomStream& G)
{
    Point Corner=Valley::Plant(Row,0)+Point(43,-44);
    constexpr int Width=12;
    for(int X=0;X<=74;++X)for(int Y=0;Y<=Width;++Y){
        Point P=Corner+Point(-8.3*X,88.*Y/Width);
        const double Edge=FMath::Min(FMath::Min(Y,Width-Y),FMath::Min(X,74-X));
        const double Z=SoilHeight(P,Row)-(Edge==0?10.:0.);
        V N(SoilHeight(P-Point(2,0),Row)-SoilHeight(P+Point(2,0),Row),
            SoilHeight(P-Point(0,2),Row)-SoilHeight(P+Point(0,2),Row),4.);
        int K=M.Add(V(P,Z),N.GetSafeNormal(),Surface(Dye(0x795234,G.FRandRange(.72,1.22)),.7f));
        if(X&&Y){
            M.Face(K-Width-2,K-Width-1,K);
            M.Face(K-Width-2,K,K-1);
        }
    }
    for(int J=0;J<210;++J){
        Point P=Corner+Point(-G.FRandRange(9,604),G.FRandRange(7,81));
        V B(P,SoilHeight(P,Row));
        if(J%4==0)
            M.Rod(B,B+V(6,G.FRandRange(-4,4),.4),.38,.19,Surface(Dye(0xb59662),.7f),4);
        else
            M.Egg(B,V(G.FRandRange(1,3),1.55,1.16),Surface(Dye(0x77593d,G.FRandRange(.52,1.37)),.7f),5,3);
    }
}
}

void AWalker::PlantGarden()
{
    auto* Root=Land->GetOwner();
    Clay Stakes;
    Stakes.Joinery=true;
    FRandomStream G(Map.Seed+828);
    for(int Row=0;Row<Garden::Rows;++Row){
        Clay Dirt,Young,Full;
        Soil(Dirt,Row,G);
        Parts.Add(RowPart(Row,TEXT("Soil")),Dirt.Mount(Root,Grain,Land,false));
        for(auto& C:Dirt.Colors){C.R*=.33f; C.G*=.38f; C.B*=.47f;}
        Parts.Add(RowPart(Row,TEXT("Damp")),Dirt.Mount(Root,Grain,Land,false));
        for(int I=0;I<Garden::Columns;++I)for(int Side:{-1,1}){
            Point P=Valley::Plant(Row,I)+Point(20*Side+G.FRandRange(-7,7),Side*13+G.FRandRange(-6,6));
            V Base(P,SoilHeight(P,Row)-.6);
            Vegetable(Young,Base,G,Row,false);
            Vegetable(Full,Base,G,Row,true);
        }
        Parts.Add(RowPart(Row,TEXT("Sprouts")),Young.Mount(Root,Wind,Land));
        Parts.Add(RowPart(Row,TEXT("Roots")),Full.Mount(Root,Wind,Land));
        V End=Valley::At(Valley::Plant(Row,0)+Point(35,-17));
        Stakes.Rod(End,End+V(3,0,45),2.3,1.7,Dye(0x896341),6);
        Stakes.Box(End+V(2,0,35),{3,20,14},Dye(0xaf8650),FRotator(5,0,-6));
        // A painted root on a weathered marker, visible from the lake path.
        for(int Face:{-1,1}){
            V Badge=End+V(2+1.9*Face,0,35);
            Stakes.Egg(Badge,{1,4.4,4.2},Surface(Dye(Seed(Row).Root),.8f),10,6);
            for(int S:{-1,1})Stakes.Egg(Badge+V(0,S*2.,4.5),{1,1.7,3},Surface(Dye(0x415728),.8f),7,4,FRotator(0,0,S*38));
        }
        for(int EndSide:{-1,1}){
            V Previous;
            for(int I=0;I<=Garden::Columns;++I){
                V B=Valley::At(Valley::Plant(Row,I)+Point(44,EndSide*41),4);
                if(I>0)Stakes.Rod(Previous,B,3.6,3.2,Dye(0x825736,G.FRandRange(.82,1.12)),7);
                if(I%2==0)Stakes.Rod(B-V(0,0,9),B+V(0,0,9),2.7,2.5,Dye(0x795336),6);
                Previous=B;
            }
        }
    }
    Stakes.Mount(Root,Grain,Land);

    Clay Trug,Broth,Shower;
    // Willow ribs, a looped rim and a cloth beneath the picked roots.
    auto Rim=[](double A,double Z){return V((10+Z*.37)*FMath::Cos(A),(8+Z*.25)*FMath::Sin(A),Z);};
    for(int I=0;I<36;++I){
        double A=I*UE_PI/18.,B=(I+1)*UE_PI/18.;
        if(I%2==0)Trug.Rod(Rim(A,-6),Rim(A,4),.52,.41,Dye(0xad793d),5);
        Trug.Quad(Rim(A,-6),Rim(B,-6),Rim(B,4),Rim(A,4),Dye(0x82502c));
        for(int J=-5;J<=4;++J)Trug.Rod(Rim(A,J),Rim(B,J),.56,.61,Dye(J==4?0xe4c488:0xc39257,G.FRandRange(.78,1.14)),5);
    }
    Trug.Egg({0,0,2},{10,7,3},Dye(0xdac79f));
    auto* Basket=Trug.Mount(Root,Lit,Eye);
    Parts.Add(TEXT("Produce"),Basket);
    for(int Type=0;Type<3;++Type){
        Clay Roots;
        for(int I=0;I<5;++I){
            V Center(-6.+3*I,I%2?3.:-3.,5.);
            Roots.Egg(Center,{3.2,3.2,4.3},Dye(Seed(Type).Root,G.FRandRange(.8,1.2)),12,8,FRotator(-26,0,0));
            for(int N=0;N<3;++N)Leaf(Roots,Center+V(1,0,3),G,Seed(Type),6,90.*N+I*33);
        }
        Parts.Add(RowPart(Type,TEXT("Picked")),Roots.Mount(Root,Lit,Basket));
    }
    for(int I=0;I<54;++I){
        double A=I*2.4+G.FRandRange(-.11,.11),R=2.36*FMath::Sqrt(double(I));
        V P(-6+R*FMath::Cos(A),-3272+R*FMath::Sin(A),120.34);
        if(I%3==0){
            Broth.Egg(P,{2.4,1.57,.59},Dye(0xaa3424),13,5,FRotator(0,I*71,0));
            Broth.Egg(P+V(0,0,.35),{1.96,1.13,.42},Dye(0xffdfad),13,5,FRotator(0,I*71,0));
        }else if(I%3==1)
            Broth.Box(P,{2.7,2.25,1.16},Dye(0xe79b38),FRotator(10,I*61,8));
        else
            Broth.Egg(P,{2.3,.76,.42},Dye(0x5c7a31),8,5,FRotator(0,I*29,0));
    }
    Parts.Add(TEXT("Broth"),Broth.Mount(Root,Lit,Land));
    for(int I=0;I<54;++I){
        double T=G.FRandRange(.015,.98),R=1.2+T*6;
        Shower.Egg({G.FRandRange(-R,R),G.FRandRange(-R,R),T*100},{.48,.48,1.8},Dye(0xa4dde3),5,3);
    }
    Parts.Add(TEXT("Shower"),Shower.Mount(Root,Lit,Land,false));
}

void AWalker::ShowBasket(bool Visible,double Bob)
{
    auto* Trug=Parts.FindChecked(TEXT("Produce")).Get();
    Trug->SetVisibility(Visible);
    Trug->SetRelativeLocation({58,-19,-14.+Bob});
    for(int Type=0;Type<3;++Type)
        Parts.FindChecked(RowPart(Type,TEXT("Picked")))->SetVisibility(Visible&&Day.Plot.LastHarvest%3==Type);
}
void AWalker::ShowGarden()
{
    for(int I=0;I<Garden::Rows;++I){
        Crop C=Day.Plot.Beds[I];
        if(GardenReady&&Displayed[I]==C)continue;
        Displayed[I]=C;
        Parts.FindChecked(RowPart(I,TEXT("Damp")))->SetVisibility(C==Crop::Wet);
        Parts.FindChecked(RowPart(I,TEXT("Soil")))->SetVisibility(C!=Crop::Wet);
        Parts.FindChecked(RowPart(I,TEXT("Sprouts")))->SetVisibility(C==Crop::Dry||C==Crop::Wet);
        Parts.FindChecked(RowPart(I,TEXT("Roots")))->SetVisibility(C==Crop::Ripe);
    }
    GardenReady=true;
    Parts.FindChecked(TEXT("Broth"))->SetVisibility(Day.Plot.Shared>0);
}

FString AWalker::GardenPrompt()const
{
    const auto& D=Day;
    if(D.Row<0)return {};
    const TCHAR* Verb=TEXT("Check");
    switch(D.Plot.Beds[D.Row]){
    case Crop::Dry: if(D.Plot.Pours)Verb=TEXT("Water");break;
    case Crop::Wet: Verb=TEXT("Check watered");break;
    case Crop::Bare: Verb=TEXT("Sow");break;
    case Crop::Ripe: Verb=TEXT("Harvest");break;
    }
    return FString::Printf(TEXT("%s %s"),Verb,Seed(D.Row).Name);
}

void AWalker::TendRow()
{
    auto& D=Day;
    if(D.Row<0)return;
    ++D.Plants;
    D.TouchPoint=D.Target;
    D.Touch=.85;
    D.HintTime=2.65;
    D.Inspect=0;
    switch(D.Plot.Use(D.Row)){
    case Tending::NeedsWater:
        D.Hint=TEXT("Dry soil. I can fill the can at the lake.");
        break;
    case Tending::AlreadyWet:
        D.Hint=TEXT("Still damp. I'll check again in the morning.");
        break;
    case Tending::Watered:
        D.Touch=0;
        D.Pour=1.2;
        D.Hint=D.Plot.Pours?TEXT("One pour left. Esc, then N to wait for morning."):
                            TEXT("The can is empty. Esc, then N to wait for morning.");
        break;
    case Tending::Picked:
        D.Hint=FString::Printf(TEXT("Fresh %s for the soup. I can sow this row again."),Seed(D.Row).Name);
        D.Inspect=3.5;
        break;
    case Tending::Sown:
        D.Hint=TEXT("Seeds tucked in. All they need is water.");
        break;
    }
}
