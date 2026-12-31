#include "SheepFollow.h"
#include "Evening.h"

using namespace Farm;

void AWalker::AskSheep()
{
    if(!Day.CanAskSheep())return;
    Day.Pet=SheepOnRequest(Day.Pet);
    Day.Roam={};
    Day.Hoofprints.Reset();
    Day.AtGate=false;
}

void AWalker::AdvanceSheep(float Dt)
{
    auto& D=Day;
    const Point P=XY(Position);
    const bool Busy=D.SheepInput.Active()||D.StrokeLeft>0;
    if(D.Pet==Sheep::Staying||D.Pet==Sheep::Roaming)
    {
        D.Roam.Advance(D.Pet,Dt,D.Animal,D.SheepHeading,D.SheepStride,Busy,[&](Point From,Point To){
            // A stay near the doorstep or gate must still allow walking away.
            const auto Approaching=[&](Point Centre,double Radius){
                return (To-Centre).Size()<Radius&&(To-Centre).Size()<(From-Centre).Size();
            };
            if((!D.Inside&&Approaching(P,90))||Approaching(Map.Step,175)||Approaching(Map.Gate,95))
                return false;
            return !Valley::Indoors(To)&&!Map.InPen(To)&&Map.CanStand(To,18)&&Map.Depth(To)<=31&&
                FMath::Abs(Valley::Height(To)-Valley::Height(From))<26;
        });
        return;
    }
    if(D.Inside)return;
    const double Gap=(D.Animal-P).Size();
    const Sheep State=SheepOnWalk(D.Pet,Gap,D.AtGate);
    if(State!=D.Pet)
    {
        D.Pet=State;
        D.Hoofprints.Reset();
    }
    if(State!=Sheep::Following||(!D.AtGate&&Busy&&Gap<210))return;

    if(D.Hoofprints.IsEmpty()||(P-D.Hoofprints.Last()).Size()>24)D.Hoofprints.Add(P);
    if(D.Hoofprints.Num()>95)D.Hoofprints.RemoveAt(0);
    if(Map.InPen(P)&&Gap<460)D.AtGate=true;
    // Use a frame's entire travel allowance even around a corner.
    // Catch a jogger, but allow someone sprinting to lose the sheep.
    double Left=Dt*(D.AtGate?246.:FMath::Clamp(192.+(Gap-150.)*.91,192.,495.));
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
        D.Hint=TEXT("Hay by the gate, a folded blanket on the barn shelf.");
        D.HintTime=3.7;
    }
}
