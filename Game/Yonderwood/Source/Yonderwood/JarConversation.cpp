#include "Evening.h"
#include "VisitDialogue.h"

using namespace Farm;

void AWalker::VisitLine(const TCHAR* Speaker,const FString& Words)
{
    auto& D=Day;
    D.Speaker=Speaker;
    D.Words=Words;
    D.SpeechTime=4.6;
    D.HintTime=0;
}

void AWalker::Talk(Aim Target)
{
    auto& D=Day;
    auto& Trip=D.Trip;
    D.Inspect=D.ParcelLift=0;
    if(Target==Aim::Crock){
        if(Trip.Flowers()){
            if(Trip.Arrange()){
                D.TouchPoint=CrockSpot();
                D.Touch=.85;
                VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaThanks()));
            }
            return;
        }
        if(!Trip.Available()){
            VisitLine(TEXT("Cade"),Trip.Home()?TEXT("The whole porch smells like the meadow."):
                TEXT("Follow the road to the village. Right at the painted jug."));
            return;
        }
        // The first action reads the request. A separate, deliberate reply takes the crock.
        VisitLine(TEXT("Etta"),UTF8_TO_TCHAR(EttaRequest()));
    }else{
        if(Trip.Returned()&&!Trip.Remembered()){
            VisitLine(TEXT("Potter"),UTF8_TO_TCHAR(PotterLater()));
            return;
        }
        if(Prefs.HUD&&Trip.Available())Trip.Chat();
        const char* Hello=PotterHello(Trip.HasJar(),Trip.Remembered(),Trip.Familiar(),D.Herbs.Carrying());
        VisitLine(TEXT("Potter"),UTF8_TO_TCHAR(Hello));
        if(!Trip.HasJar())return;
    }
    D.Choice=Target;
    D.AskedAt=D.Time;
}

bool AWalker::AnswerVisit(AHands* H,bool Press)
{
    auto& D=Day;
    if(D.Choice==Aim::None)return false;
    const bool PickingUp=D.Choice==Aim::Crock;
    const FVector Spot=PickingUp?CrockSpot():PotterSpot();
    const auto Forward=FRotator(Tilt,Heading,0).Vector();
    const auto Toward=(Spot-Position-FVector(0,0,D.Stance)).GetSafeNormal();
    bool Leave=D.Moving||D.Jump>0||D.Inside||(Forward|Toward)<.32||
        (XY(Spot)-XY(Position)).Size()>(PickingUp?164:253)||Action(H,TEXT("Inspect"),true);
    bool Later=Action(H,TEXT("Lunch"),true);
    if(Prefs.HUD&&H->Click){
        int W,Ht; H->GetViewportSize(W,Ht);
        const double Scale=FMath::Min(W/1280.,Ht/720.);
        if(Scale>0){
            double X=(H->DownAt.X-W*.5)/Scale+640,Y=(H->DownAt.Y-Ht*.5)/Scale+360;
            if(Y>=626&&Y<=671){
                Press|=X>=309&&X<=633;
                Later|=X>=647&&X<=971;
            }
        }
    }
    if(Leave||Later){
        D.Choice=Aim::None;
        D.SpeechTime=0;
        if(Later&&!Leave)VisitLine(PickingUp?TEXT("Etta"):TEXT("Potter"),
            PickingUp?FString(TEXT("Leave it on the step for now.")):FString(UTF8_TO_TCHAR(PotterLater())));
        return true;
    }
    D.Looking=D.Choice;
    D.Target=Spot;
    if(Prefs.HUD&&Press&&D.Time-D.AskedAt>.36){
        D.Choice=Aim::None;
        D.SpeechTime=0;
        if(PickingUp?D.Trip.Take():D.Trip.Give()){
            D.Touch=.85;
            D.TouchPoint=Spot;
            D.Inspect=3.65;
            if(!PickingUp)VisitLine(TEXT("Potter"),UTF8_TO_TCHAR(PotterThanks()));
        }
    }
    return true;
}
