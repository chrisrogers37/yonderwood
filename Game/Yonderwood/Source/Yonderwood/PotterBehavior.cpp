#include "Evening.h"
#include "PotterFrame.h"
#include "PotterSight.h"

using namespace Farm;

void AWalker::PreparePotter()
{
    const FVector KilnYard=PotterYard();
    BuildPotter(KilnYard);
    Map.Block(XY(KilnYard)+Point(0,-34),46,44);
    Map.Block(XY(KilnYard)+Point(0,-4),96,38);
    Map.Block(XY(KilnYard)+Point(0,29),68,36);
    Map.Block(XY(KilnYard)+Point(0,52),48,12);
}

void AWalker::UpdatePotter(Point P)
{
    const double FromWheel=(P-XY(PotterSpot())).Size();
    if(FromWheel<295)Day.Trip.Visit();
    if(FromWheel>445)Day.Trip.Leave();
}

void AWalker::AdvancePotterAttention(double Dt)
{
    const FVector Yard=PotterYard();
    const FVector Visitor=Position+FVector(0,0,Day.Stance);
    const auto View=PotterView({Yard.X,Yard.Y,Yard.Z},{Visitor.X,Visitor.Y,Visitor.Z});
    // A live choice can outlast the spoken line. Speaker alone may be stale.
    const bool Talking=Day.Choice==Aim::Potter ||
        (Day.SpeechTime>0 && Day.Speaker==TEXT("Potter"));
    using Activity=ResidentVisit::Activity;
    PotterAttention.Advance(Dt,View,Talking?Activity::Speaking:Activity::Working);
}

PotterFrame AWalker::PotterCues() const
{
    const auto Cue=PotterAttention.Pose();
    return {Day.Time,FVector(Cue.Target.X,Cue.Target.Y,Cue.Target.Z),Cue.Look,Cue.Dip};
}
