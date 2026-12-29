#include "SheepFollow.h"
#include "Evening.h"

using namespace Farm;

void AWalker::AskSheep()
{
    if(!Day.CanAskSheep())return;
    Day.Pet=SheepOnRequest(Day.Pet);
    Day.Hoofprints.Reset();
    Day.AtGate=false;
}

void AWalker::AdvanceSheep(float Dt)
{
    auto& D=Day;
    if(D.Inside)return;
    const Point P=XY(Position);
    const double Gap=(D.Animal-P).Size();
    const Sheep State=SheepOnWalk(D.Pet,Gap,D.AtGate);
    if(State!=D.Pet)
    {
        D.Pet=State;
        D.Hoofprints.Reset();
    }
    if(State!=Sheep::Following)return;

    if(D.Hoofprints.IsEmpty()||(P-D.Hoofprints.Last()).Size()>24)D.Hoofprints.Add(P);
    if(D.Hoofprints.Num()>95)D.Hoofprints.RemoveAt(0);
    if(Map.InPen(P)&&Gap<460)D.AtGate=true;
    // Use a frame's entire travel allowance even around a corner.
    // Catch a jogger, but allow someone sprinting to lose the sheep.
    double Left=Dt*(D.AtGate?246.:FMath::Clamp(192.+(Gap-150.)*.77,192.,383.));
    if(!D.AtGate)Left=FMath::Min(Left,Gap-145.);
    while(Left>.01 && !D.Hoofprints.IsEmpty())
    {
        Point Target=D.Hoofprints[0];
        if(D.AtGate)
        {
            if(Map.InPen(D.Animal))Target=Point(-212,-215);
            else Target=(D.Animal.X< -700&&(D.Animal-Map.Gate).Size()>95)?Map.Gate:Point(-382,-215);
        }
        Point To=Target-D.Animal;
        double Step=FMath::Min3(To.Size(),Left,8.);
        if(Step<.01){
            if(D.AtGate||D.Hoofprints.Num()==1)break;
            D.Hoofprints.RemoveAt(0);
            continue;
        }
        Point Next=D.Animal+To.GetSafeNormal()*Step;
        if(!Map.CanStand(Next,18)||Map.Depth(Next)>31)
        {
            if(D.AtGate||D.Hoofprints.Num()==1)break;
            D.Hoofprints.RemoveAt(0);
            continue;
        }
        D.Animal=Next; D.SheepStride+=Step; Left-=Step;
        D.SheepHeading=FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X));
        if(!D.AtGate&&To.Size()<=Step+.1&&D.Hoofprints.Num()>1)D.Hoofprints.RemoveAt(0);
    }
    if(Map.InPen(D.Animal)&&D.AtGate&&(D.Animal-Point(-212,-215)).Size()<55)
    {
        D.Pet=Sheep::Settled;
        D.Hint=TEXT("There's hay and a folded blanket by the gate.");
        D.HintTime=3.7;
    }
}
