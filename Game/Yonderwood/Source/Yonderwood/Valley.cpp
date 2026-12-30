#include "Valley.h"
#include "StockLane.h"
#include "Glenoran.h"
#include "Misc/FileHelper.h"
#include "Serialization/JsonSerializer.h"

namespace Farm
{
namespace
{
const TArray<Point> VillageRoad{
    {-7300,-610},{-8410,-620},{-9480,-240},{-10460,60},{-11320,-170},
    {-12610,-780},{-13980,-725},{-15535,-600}
};

// Signed distance from the level village ground. Round out to whole 40 cm cells.
double VillageEdge(Point P)
{
    return FMath::Max(FMath::Abs(P.X+13700)-1740.,FMath::Abs(P.Y+1320)-2200.);
}

double RiverWalk(Point P,double Hill)
{
    // Cut a shallow, winding descent through the rise behind the shops.
    // Lose the shoulders as the path opens onto the river's gravel shelf.
    double Lane=Valley::TrailDistance(P,Glenoran::Lane());
    double Grade=-560.-54.*Ease(880,3180,P.Y);
    double Ground=FMath::Lerp(Grade,Hill,Ease(260,1490,Lane));

    // Signed distance along Y. The bed stays below the surface between
    // the two banks. Bury the ends of the water mesh in the wooded hills.
    double Near=Glenoran::Bank(P.X)-P.Y,Far=P.Y-Glenoran::FarBank(P.X);
    double Shore=FMath::Max(Near,Far);
    double Bed=Glenoran::WaterZ+FMath::Clamp(.21*Shore,-86.,38.);
    Bed+=Ease(90,610,Far)*(85.+46.*Wave(P.X,P.Y));
    double Reach=Ease(-16500,-15900,P.X)*(1-Ease(-11700,-11100,P.X));
    return FMath::Lerp(Ground,Bed,Reach*(1-Ease(250,1450,Shore)));
}
}

void Valley::Read(const FJsonObject& D)
{
    const auto PointAt=[&](const TCHAR* Key){return ReadPoint(D.GetArrayField(Key));};
    Seed=D.GetIntegerField(TEXT("seed"));
    Step=PointAt(TEXT("steps")); Berry=PointAt(TEXT("berry")); Stray=PointAt(TEXT("stray"));
    Gate=PointAt(TEXT("gate")); Bridge=PointAt(TEXT("bridge")); Shelf=PointAt(TEXT("shelf"));
    Chair=PointAt(TEXT("chair")); Mending=PointAt(TEXT("mending"));
    ShelfZ=D.GetArrayField(TEXT("shelf"))[2]->AsNumber();
    for(int I=0;I<2;++I)
    {
        auto& A=D.GetArrayField(TEXT("places"))[I]->AsArray();
        Places[I]=ReadPoint(A); TableZ=A[2]->AsNumber();
    }
    TSharedPtr<FJsonObject> Json;
    FString Text;
    FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/TEXT("Tuning/trails.json")));
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Json))
        UE_LOG(LogTemp,Fatal,TEXT("Unable to read trails"));
    for(const auto& Item:Json->Values)
    {
        TArray<Point> Route;
        for(const auto& Value:Item.Value->AsArray())
        {
            Point P=ReadPoint(Value->AsArray());
            Route.Add(Pixel(P.X,P.Y));
        }
        // Bend around the actual cottage footprint and leave the front step clear.
        if(Item.Key==TEXT("toLake")){
            Route[1]={-583,-2720}; Route[2]={-570,-2420};
            Route[3]={-543,-2016}; Route[4]={-471,-1580};
        }
        Trails.Add(MoveTemp(Route));
    }
    Trails.Add({Point(-3600,-766),Point(-4285,-960),Bridge,Point(-6140,-780),VillageRoad[0]});
    Trails.Add({Step,Point(-800,-2960),Point(-1280,-2620),Point(-1770,-2020)});
    Trails.Add({Point(-913,-1100),Gate,Point(-372,-215)});
    Trails.Add({Point(-2990,-1600),Stray,Point(-3500,-5450)});
    Trails.Add({Point(1830,-8020),Berry,Point(2550,-8980)});
    // Grove removes these spurs in reverse order for the original seeded layout.
    Trails.Add(VillageRoad);
    Trails.Add({Point(-13980,-725),Point(-14140,-1250),Point(-14350,-1820),Point(-14350,-2180)});
    // Clear the end of the bridge rail before turning back towards the water.
    Trails.Add({Point(-5910,-1016),Point(-5925,-800),Point(-5710,-530),Point(-5270,-60),
                Point(-4870,310),Point(-4630,740),Point(-4630,990)});
    Trails.Add(Glenoran::Lane());
}
double Valley::TrailDistance(Point P,const TArray<Point>& R)
{
    double Best=1.e16;
    for(int I=1;I<R.Num();++I)
    {
        Point D=R[I]-R[I-1],A=P-R[I-1];
        double T=FMath::Clamp((A|D)/FMath::Max(1.,D.SizeSquared()),0.,1.);
        Best=FMath::Min(Best,(A-D*T).SizeSquared());
    }
    return FMath::Sqrt(Best);
}
double Valley::Path(Point P)const
{
    double D=1.e9;
    for(const auto& R:Trails)D=FMath::Min(D,TrailDistance(P,R));
    return D;
}
// Signed offset in centimeters relative to the lake shore.
double Valley::Lake(Point P)
{
    return (FMath::Sqrt(Sq((P.X-3020)/1480)+Sq((P.Y-7690)/2390))-1)*1750
          +26*FMath::Sin(P.Y*.006+P.X*.002)+36*FMath::Sin(P.X*.005);
}
double Valley::OriginalStream(double Y)
{
    constexpr double Creek[][2]={{-16000,-13400},{-6400,-10180},{-3960,-7700},{-2820,-6230},
        {-1700,-5830},{-1016,-5344},{-430,-4640},{420,-4280},{1040,-3740},{2170,-3610},
        {2900,-3160},{3820,-2890},{4710,-2560},{5630,-1900},{6000,-1300},{6220,-890},
        {6600,-395},{7450,225},{7550,880},{7620,1460},{7730,2650},{14000,3850}};
    int I=1;
    while(I<UE_ARRAY_COUNT(Creek)-1 && Creek[I][0]<Y)++I;
    double T=FMath::Clamp((Y-Creek[I-1][0])/(Creek[I][0]-Creek[I-1][0]),0.,1.);
    return FMath::Lerp(Creek[I-1][1],Creek[I][1],T)+FMath::Sin(T*UE_PI)*26;
}
double Valley::Stream(double Y)
{
    // A straight run under the paddles, opening out below the mill yard.
    if(Y> -430 && Y<2000){
        double Race=-3660.-80.*Ease(520,1250,Y);
        double Turn=Ease(-430,520,Y)*(1-Ease(1750,2000,Y));
        return FMath::Lerp(OriginalStream(Y),Race,Turn);
    }
    // Skirt the paddock upstream, meeting the existing channel before the meadow.
    double Channel=OriginalStream(Y);
    if(Y< -4050 && Y> -8610)
        Channel=FMath::Lerp(Channel,-7300.,Ease(4050,4870,-Y)*(1-Ease(6480,8610,-Y)));
    // Keep the wooded bend, abutments and meadow on their original banks.
    double Bend=Ease(1700,2850,-Y)*(1-Ease(3560,5550,-Y));
    return FMath::Lerp(Channel,-5740.,Bend);
}
double Valley::CreekSide(Point P)
{
    return FMath::Abs(P.X-Stream(P.Y))-(P.Y<7800?145:0);
}
double Valley::Water(Point P)
{
    return FMath::Min(70.,-612.+(P.Y+1016)*.082);
}
double Valley::Bed(Point P)
{
    double X=P.X,Y=P.Y;
    double H=FMath::Clamp((X+900)*.103,-615.,450.);
    H+=Wave(X,Y)*83+Wave(X*.4,Y*.4)*86;
    H+=930*FMath::Exp(-Sq((X-5290)/1840)-Sq((Y+6860)/1900));
    H+=270*FMath::Exp(-Sq((X-100)/1200)-Sq((Y-2080)/1620));
    H+=345*FMath::Exp(-Sq((X-2600)/1640)-Sq((Y+5600)/1500));
    const double Home=FMath::Max(FMath::Abs((X+145)/1140),FMath::Abs((Y+2650)/1740));
    H*=Ease(.87,1.7,Home);
    // Lower the meadow to keep the span in view over the vegetable rows.
    double Clearing=Ease(740,1740,-X)*(1-Ease(4190,5500,-X))*(1-Ease(1280,3520,FMath::Abs(Y+2250)));
    H=FMath::Lerp(H,.125*(X+770)-45.+Wave(X*.55,Y*.45)*25.,Clearing);
    H+=FMath::Max(0.,FMath::Max(FMath::Abs(Y)-10500,X-6500))*.56;
    // A wooded rise above the village road hides the join to the distant ridges.
    H+=Ease(7970.,9700.,-X)*(730+226*Wave(X*.65,Y*.32));
    double L=Lake(P);
    H=FMath::Lerp(70+FMath::Clamp(.21*L,-140.,270.),H,Ease(115,1360,L));
    if(Y<7800)
    {
        double C=CreekSide(P);
        // Steepen the east bank gradually so the old meadow walk keeps
        // its profile even where the bend comes closest to it.
        if(Y< -1700 && Y> -5550 && X> -5450 && C<1050)
            C=FMath::Lerp(C,FMath::Min(C+170.,X-OriginalStream(Y)-145.),Ease(-5450,-5000,X));
        if(Y> -430 && Y<2000 && X>Stream(Y) && C>0)
            C=FMath::Lerp(C,X-OriginalStream(Y)-145.,Ease(0,165,C));
        double Bank=Water(P)+FMath::Clamp(.44*C,-78.,114.);
        H=FMath::Lerp(H,Bank,(1-Ease(50,1050,C))*Ease(-225,20,L));
    }
    // The bridge and both dry abutments span the entire cut.
    double FromSpan=FMath::Max(FMath::Abs(X+5344)/600.,FMath::Abs(Y+1016)/225.);
    if(FromSpan<1.55)
    {
        double Abutment=-525.-66*Ease(1.,1.55,FromSpan);
        H=FMath::Lerp(H,Abutment,(1-Ease(1.,1.55,FromSpan))*Ease(65,200,CreekSide(P)));
    }
    // Wind through a shallow saddle. The cut reaches the terrace at the
    // edge of the village, then fades into the wooded slopes behind it.
    if(X< -6400 && Y> -4600 && Y<2100){
        double D=TrailDistance(P,VillageRoad);
        double Cut=(1-Ease(165,880,D))*Ease(6500,7620,-X);
        double Rise=310*Ease(7600,10200,-X)*(1-Ease(10200,11960,-X));
        H=FMath::Lerp(H,-560.+Rise,Cut);
        H=FMath::Lerp(H,-560.,1-Ease(0,1020,VillageEdge(P)));
    }
    // Carry the saddle grade across the fork, then level out before the gate.
    // A low wooded bank inside the second turn interrupts the view into the yard.
    if(X> -12100 && X< -7500 && Y< -240 && Y> -7150){
        double Lane=StockLane::Distance(P);
        double Track=(1-Ease(285,670,Lane))*Ease(240,380,-Y)*Ease(140,205,TrailDistance(P,VillageRoad));
        double Grade=FMath::Lerp(-560.+310*Ease(7600,10200,-X),-300.,Ease(410,1350,-Y));
        H=FMath::Lerp(H,Grade,Track);
        // Round the outer corners and broaden the wooded shoulder behind the
        // cattle. Keep the narrower bank on the creek side of the pasture.
        double DX=FMath::Max(0.,FMath::Abs(X+9600)-1500.);
        double DY=FMath::Max(0.,FMath::Abs(Y+4850)-1300.);
        double Rim=FMath::Sqrt(DX*DX+DY*DY);
        double Spread=510.+Ease(9250,10700,-X)*(345.+88.*Wave(X*.74,Y*.54));
        H=FMath::Lerp(H,-300.,1-Ease(60,Spread,Rim));
        // Close the low notch overlooking the shops without disturbing the green.
        double Knoll=(1-Ease(40,405,FMath::Abs(X+11455)))*(1-Ease(135,920,FMath::Abs(Y+3630)));
        H=FMath::Lerp(H,FMath::Max(H,-56.+48.*Wave(X,Y)),Knoll*Ease(60,305,Rim));
    }
    if(X> -16500 && X< -11100 && Y>880 && Y<6600)H=RiverWalk(P,H);
    // Set the mill foundations on whole terrain cells. Narrow the bank
    // beside the axle, leaving the entire wet channel at its natural depth.
    if(X> -6480 && X< -3765 && Y> -620 && Y<2960){
        double Shore=FMath::Min(-3765.,Stream(Y)-145.-55.*Ease(1750,2000,Y));
        double Width=FMath::Max(35.,Shore+3920.);
        double Across=Ease(-6480,-5760,X)*Ease(0,Width,Shore-X);
        double Along=Ease(-620,520,Y)*(1-Ease(2240,2960,Y));
        H=FMath::Lerp(H,-365.,Across*Along);
    }
    const double BarnEdge=FMath::Max(FMath::Abs(X-942.)-370.,FMath::Abs(Y+1210.)-375.);
    return H*Ease(0,245,BarnEdge);
}
bool Valley::Indoors(Point P)
{
    return (P.X>-430&&P.X<267&&P.Y>-3424&&P.Y<-2544) ||
           (P.X>-100&&P.X<267&&P.Y>-3890&&P.Y<=-3424);
}
bool Valley::IsBridge(Point P)
{
    return FMath::Abs(P.X+5344)<=497 && FMath::Abs(P.Y+1016)<=147;
}
double Valley::Deck(Point P){return -518+36*FMath::Cos((P.X+5344)*.00315);}
double Valley::Height(Point P)
{
    if(IsBridge(P))return Deck(P);
    // Raised plank floor and threshold. This outbuilding stays in outdoor gameplay.
    if(P.X>=616 && P.X<=1052 && P.Y>=-2180 && P.Y<=-1570)return 22.;
    if(P.X>=568 && P.X<616 && FMath::Abs(P.Y+1880)<106)return 11.;
    // The kitchen terrace sits one step down from the back door.
    if(P.X>=267 && Sq(P.X-499)+Sq(P.Y+2778)<=Sq(266.))return 11.;
    if(Indoors(P))return 22.;
    if(P.X>=-583 && P.X<=-420 && FMath::Abs(P.Y+2984)<141)return P.X>=-538?22:11;
    return Bed(P);
}
double Valley::Depth(Point P)const
{
    if(IsBridge(P))return 0;
    double D=0;
    if(Lake(P)<70)D=FMath::Max(0.,70.-Bed(P));
    if(P.Y<7800&&CreekSide(P)<40)D=FMath::Max(D,Water(P)-Bed(P));
    if(P.X> -16500 && P.X< -11100 && P.Y>=Glenoran::Bank(P.X) && P.Y<=Glenoran::FarBank(P.X))
        D=FMath::Max(D,Glenoran::WaterZ-Bed(P));
    return D;
}
bool Valley::CanStand(Point P,double R)const
{
    if(FMath::Abs(P.Y)>11935||P.X>7935||P.X< -15535||Depth(P)>39)return false;
    if(P.X< -7935 && VillageEdge(P)>335 && TrailDistance(P,VillageRoad)>520
        && StockLane::YardEdge(P)>0 && StockLane::Distance(P)>365){
        // The river lane also opens through the old boundary. Fan out
        // on the near bank, stopping at the actual waterline on every bend.
        double Width=310.+310.*Ease(2600,3480,P.Y);
        if(P.Y>Glenoran::Bank(P.X) || TrailDistance(P,Glenoran::Lane())>Width)return false;
    }
    for(const auto& Wall:Walls)
    {
        if(Wall.ComputeSquaredDistanceToPoint(P)<R*R)return false;
    }
    return true;
}
}
