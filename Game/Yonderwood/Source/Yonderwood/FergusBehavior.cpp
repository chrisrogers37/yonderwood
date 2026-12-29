#include "Evening.h"
#include "FergusFrame.h"
#include "FergusLines.h"

using namespace Farm;

namespace
{
constexpr double FergusSpotHeight=124;
}

void AWalker::PrepareFergus()
{
    const FVector Yard=FergusSpot()-FVector(0,0,FergusSpotHeight);
    BuildFergus(Yard);
    Map.Block(XY(Yard)-Point(0,48),128,50);
    Map.Block(XY(Yard),60,46);
}

void AWalker::UpdateFergus(Point P,float Dt)
{
    const bool AtMill=Day.Mill.Near();
    Day.Mill.Update(Dt,(P-XY(FergusSpot())).Size(),Day.Inside);
    if(AtMill&&!Day.Mill.Near()&&Day.Speaker==TEXT("Fergus"))Day.SpeechTime=0;
}

void AWalker::TalkToFergus()
{
    if(Day.Mill.Busy()){
        if(Day.Mill.Tie()<1.){
            Day.Hint=UTF8_TO_TCHAR(FergusBusy());
            Day.HintTime=FMath::Min(1.2,(1.-Day.Mill.Tie())*2.);
        }
        return;
    }
    const bool Returning=Day.Mill.Familiar();
    if(Day.Mill.Talk())VisitLine(TEXT("Fergus"),UTF8_TO_TCHAR(FergusGreeting(Returning)));
}

FergusFrame AWalker::FergusCues() const
{
    FVector Visitor=Position+FVector(0,0,Day.Stance)-FergusSpot();
    Visitor.Z+=FergusSpotHeight;
    return {Day.Time,Day.Mill.Tie(),Day.Mill.Attention(),Visitor};
}
