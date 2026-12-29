#include "Evening.h"
#include "PotterFrame.h"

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

PotterFrame AWalker::PotterCues() const
{
    return {Day.Time,Position+FVector(0,0,Day.Stance)-PotterYard()};
}
