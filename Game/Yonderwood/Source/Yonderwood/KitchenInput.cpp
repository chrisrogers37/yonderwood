#include "Evening.h"
#include "KitchenMenu.h"

using namespace Farm;

void AWalker::OfferHarvest()
{
    auto& D=Day;
    const auto& Plot=D.Plot;
    if(Plot.Bunches==1){
        AddIngredient(3);
        return;
    }
    // Default to a single bunch. A whole basket is an explicit choice.
    D.Inspect=D.ParcelLift=0;
    D.Preview=Pocket::None;
    const int Type=HarvestType(D.Selected);
    D.KitchenPick=Type>=0&&Plot.Produce[Type]?Type:0;
    while(D.KitchenPick<3&&!Plot.Produce[D.KitchenPick])++D.KitchenPick;
    D.KitchenOpen=true;
}

void AWalker::AddIngredient(int Pick)
{
    auto& D=Day;
    auto& Plot=D.Plot;
    const int Prior=Plot.Recipe;
    int Mask=0;
    for(int Type=0;Type<3;++Type)
        if((Pick==3||Type==Pick)&&Plot.Produce[Type])Mask|=1<<Type;
    if(!Mask||!(Pick==3?Plot.AddToSoup():Plot.AddOne(Pick)))return;

    // A step away mid-stir must never spend a second bunch or lose the gift.
    D.Memory.RememberHarvest(Plot.FirstIngredient);
    D.KitchenOpen=false;
    D.CookPrior=Prior;
    D.CookMask=Mask;
    D.HearthStartHeight=D.Stance;
    D.CookTime=2.4;
    D.Touch=D.Inspect=D.ParcelLift=D.SpeechTime=D.HintTime=0;
    D.Preview=Pocket::None;
    CookingSound();
}

void AWalker::KitchenInput(AHands* H)
{
    auto& D=Day;
    int Hit=-1;
    if(H->Click&&H->DownAt.X>=0){
        int W,Height;
        H->GetViewportSize(W,Height);
        const double S=FMath::Min(W/1280.,Height/720.);
        if(S>0){
            auto Row=[&](const FVector2D& P){return KitchenHit((P.X-W*.5)/S+640,(P.Y-Height*.5)/S+360);};
            // A player can change their mind by dragging off the button.
            if(Row(H->DownAt)==Row(H->UpAt))Hit=Row(H->DownAt);
        }
    }
    if(Hit==-2||Action(H,TEXT("Menu"),true)||Action(H,TEXT("Inspect"),true)
        ||H->Tap(EKeys::W)||H->Tap(EKeys::A)||H->Tap(EKeys::S)||H->Tap(EKeys::D)){
        D.KitchenOpen=false;
        return;
    }
    if(H->Click){
        if(Hit>=0)AddIngredient(Hit);
        return;
    }
    const int Direction=(H->Tap(EKeys::Right)||H->Tap(EKeys::Down))-
        (H->Tap(EKeys::Left)||H->Tap(EKeys::Up));
    if(Direction){
        do D.KitchenPick=(D.KitchenPick+4+Direction)%4;
        while(D.KitchenPick!=3&&!D.Plot.Produce[D.KitchenPick]);
    }else if(Action(H,TEXT("Use"),true)||H->Tap(EKeys::Enter)){
        AddIngredient(D.KitchenPick);
    }
}
