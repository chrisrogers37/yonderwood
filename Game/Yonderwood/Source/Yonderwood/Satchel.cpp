#include "Satchel.h"
#include "Evening.h"
#include "SatchelView.h"

using namespace Farm;

PackList Life::Contents()const
{
    PackList List;
    List.Add(Pocket::Chamomile,Herbs.Carrying());
    List.Add(Pocket::Marigold,Herbs.Marigold);
    List.Add(Pocket::Yarrow,Herbs.Yarrow);
    List.Add(Pocket::Jar,Trip.HasJar());
    List.Add(Pocket::Flowers,Trip.Flowers());
    List.AddHarvest(Plot.Produce);
    List.Add(Pocket::Berries,Jam.Holding());
    List.Add(Pocket::Jam,Jam.Packed());
    List.Add(Pocket::Seeds,Memory.Kept());
    List.Add(Pocket::Lunch,Meal.Packed());
    List.Add(Pocket::Water,Plot.WaterLeft());
    return List;
}

// Consume the frame when selecting so a click can't also reach the world.
bool AWalker::SatchelInput(AHands* H)
{
    auto& D=Day;
    const auto Items=D.Contents();
    int Index=Items.Find(D.Selected),Hit=-1;
    if(H->Click&&H->DownAt.X>=0){
        int W,Height;
        H->GetViewportSize(W,Height);
        const double S=FMath::Min(W/1280.,Height/720.);
        if(S>0)Hit=SatchelHit((H->DownAt.X-W*.5)/S+640,(H->DownAt.Y-Height*.5)/S+360,Items.Count);
    }
    if(Action(H,TEXT("Menu"),true)||Action(H,TEXT("Inspect"),true)||Hit==-2){
        D.PackOpen=false;
        return true;
    }
    // Never forward an overlapping Use press or click into the world.
    const bool LunchKey=Action(H,TEXT("Lunch"),true);
    const bool Hide=Action(H,TEXT("Hide"),true);
    if(LunchKey||Hide||H->Tap(EKeys::W)||H->Tap(EKeys::A)||H->Tap(EKeys::S)||H->Tap(EKeys::D)){
        D.PackOpen=false;
        H->ClearPointer();
        if(Hide)Prefs.HUD=false;
        else if(LunchKey)LunchAction(H,false);
        return true;
    }
    if(!Items.Count)return true;
    if(Hit>=0)Index=Hit;
    else{
        if(H->Tap(EKeys::Left))--Index;
        if(H->Tap(EKeys::Right))++Index;
        if(H->Tap(EKeys::Up))Index-=4;
        if(H->Tap(EKeys::Down))Index+=4;
    }
    D.Selected=Items.Items[FMath::Clamp(Index,0,Items.Count-1)];
    if(Hit==-3||Action(H,TEXT("Use"),true)||H->Tap(EKeys::Enter)){
        D.PackOpen=false;
        D.SpeechTime=D.HintTime=0;
        if(D.Find(1)>=0||(D.Ewe.Holding!=Supply::None&&D.Selected!=Pocket::Berries&&!IsHarvest(D.Selected))){
            D.Hint=TEXT("I'll need a free moment to take that out.");
            D.HintTime=1.9;
        }else{
            // Finish the reach first, even if Q followed the pickup immediately.
            D.Inspect=4.2+D.Touch;
            D.Preview=D.Selected;
        }
    }
    return true;
}
