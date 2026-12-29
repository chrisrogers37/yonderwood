#include "Evening.h"
#include "EttaFrame.h"
#include "EttaLines.h"
#include "Camera/CameraComponent.h"
using namespace Farm;

void AWalker::GreetEtta()
{
    auto& D=Day;
    auto Tell=[&](const TCHAR* Words){D.Hint=Words; D.HintTime=2.1;};
    D.Greeting=3.8; ++D.Greetings;
    if(Prefs.HUD&&D.Herbs.Notice())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaChamomile()));
    else if(D.Memory.Ready())Tell(UTF8_TO_TCHAR(EttaSeedsHint()));
    else if(D.Jam.Ready())Tell(UTF8_TO_TCHAR(EttaJamHint()));
    else if(D.Trip.Home())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaThanks()));
    else if(D.Trip.Available())VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaRequest()));
}

void AWalker::AdvanceEtta(float Dt)
{
    auto& D=Day;
    if(D.Invites==0||D.WomanState==Stitch::Seated)return;
    D.Phase+=Dt;
    auto Begin=[&](Stitch S){D.WomanState=S;D.Phase=0;};
    switch(D.WomanState)
    {
    case Stitch::Glance: if(D.Phase>.8)Begin(Stitch::Finish);break;
    case Stitch::Finish: if(D.Phase>1.05)Begin(Stitch::SetDown);break;
    case Stitch::SetDown: if(D.Phase>.62)Begin(Stitch::Rise);break;
    case Stitch::Rise: if(D.Phase>1)Begin(Stitch::Walk);break;
    case Stitch::Walk:
    case Stitch::Blocked:
    {
        const Point Path[]={{-151,-3018},{86,-3010},Map.Chair};
        Point To=Path[D.Segment]-D.Woman;
        double Step=FMath::Min(To.Size(),110.*Dt);
        Point Next=D.Woman+To.GetSafeNormal()*Step;
        if((Next-XY(Position)).Size()<63){D.WomanState=Stitch::Blocked;break;}
        D.WomanState=Stitch::Walk;
        D.Woman=Next; D.Stride+=Step;
        if(To.Size()<=Step+.1&&++D.Segment==3)Begin(Stitch::Sit);
        break;
    }
    case Stitch::Sit:
        if(D.Phase>1){Begin(Stitch::Seated);D.Seatings=1;D.SeatedAt=D.Time-D.InvitationAt;}
        break;
    default:break;
    }
}

EttaFrame AWalker::EttaCues() const
{
    const auto& D=Day;
    // Her sewing chair faces the pantry. From the table it is behind her.
    const bool Seeds=D.Memory.Ready();
    const bool Pantry=!Seeds&&D.Jam.Ready()&&D.WomanState==Stitch::Mending;
    // Share the clock with the bread dip, including a return to a finished meal.
    const auto Reply=D.Dinner.Seated?SupperResponse(D.Dinner.Recipe,D.Dinner.Elapsed):SupperGesture{};
    return {
        D.WomanState,D.Time,D.Phase,D.Stride,D.Greeting,D.Segment,
        D.Woman,Map.Mending,Eye->GetComponentLocation(),
        Pantry?PantrySpot():WindowSeeds(),Seeds||Pantry,Reply
    };
}
