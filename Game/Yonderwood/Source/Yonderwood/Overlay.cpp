#include "Evening.h"
#include "PauseMenu.h"
#include "SatchelView.h"
#include "KitchenMenu.h"
#include "EttaLines.h"
#include "Clay.h"
#include "Glenoran.h"
#include "StockLane.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Kismet/KismetSystemLibrary.h"
using namespace Farm;
namespace
{
FString YesNo(bool B){return B?TEXT("On"):TEXT("Off");}
FString Number(double Value,const TCHAR* Unit){return FString::Printf(TEXT("%.2f %s"),Value,Unit);}
}
FString AWalker::SupperCaption()const
{
    const auto& Meal=Day.Dinner;
    if(!Meal.Seated||Meal.Blend<1.||Meal.Elapsed<=2.1||Meal.Finished()
        ||Menu>=0||Sketch||!Prefs.HUD||!Prefs.Prompt||!Prefs.Assist
        ||Day.Choice!=Aim::None||Day.SpeechTime>0)return {};
    return FString(TEXT("Etta: "))+UTF8_TO_TCHAR(SupperLine(Meal.Recipe));
}

TArray<FString> AWalker::OptionsList()const
{
    const auto& P=Prefs;
    int Today=int(Day.Hour/24)+1;
    using PauseMenu::Command;
    auto Value=[&](Command Id)->FString{
        switch(Id){
        case Command::Pace: return Number(P.Walk/100,TEXT("m/s"));
        case Command::Clock: return FString::Printf(TEXT("%g x"),P.Rate);
        case Command::Preview: return P.Preview<0?TEXT("Live"):FString::Printf(TEXT("%02d:00"),P.Preview);
        case Command::Wait: return FString::Printf(TEXT("Day %d, %02d:00"),Today+int(P.JumpHour<=FMath::Fmod(Day.Hour,24.)),P.JumpHour);
        case Command::Navigation: return FString(P.Map?TEXT("M  /  Farm sketch"):TEXT("Landmarks"));
        case Command::Help: return FString(P.Assist==0?TEXT("Off"):P.Assist==1?TEXT("Prompts"):TEXT("Highlight"));
        case Command::Fill: return Number(P.Fill,TEXT("s"));
        case Command::Pick: return Number(P.Pick,TEXT("s"));
        case Command::Stamina: return YesNo(P.Stamina);
        case Command::Drain: return Number(P.Drain*100,TEXT("% / s"));
        case Command::Recovery: return Number(P.Recovery*100,TEXT("% / s"));
        case Command::Overlays: return YesNo(P.HUD);
        case Command::Energy: return YesNo(P.ShowEnergy);
        case Command::Prompt: return YesNo(P.Prompt);
        case Command::Highlight: return YesNo(P.Highlight);
        case Command::Road: return YesNo(P.Road);
        case Command::Interval: return P.Interval?Number(P.Interval,TEXT("min")):FString(TEXT("Ambience only"));
        case Command::Volume: return FString::Printf(TEXT("%.0f %%"),P.Volume*100);
        case Command::Sensitivity: return FString::Printf(TEXT("%.0f %%"),P.Sensitivity*100/.13);
        case Command::Invert: return YesNo(P.Invert);
        case Command::Remap: return BindingKey?FString(TEXT("Press a key")):Binding(TEXT("Use"));
        case Command::Resume:
        case Command::Defaults:
        case Command::Restart:
        case Command::Quit: return TEXT("Enter");
        }
        return {};
    };
    TArray<FString> Values;
    Values.Reserve(PauseMenu::Count);
    for(const auto& Row:PauseMenu::Rows)Values.Add(Value(Row.Id));
    return Values;
}
void AWalker::WaitUntil(int Hour)
{
    if(PortableTrial)return; // Only explicit trial steps may advance this clock.
    Day.Choice=Aim::None;
    Day.SpeechTime=0;
    Day.AdvanceTo(Garden::NextHour(Day.Hour,Hour));
    RefreshForecast();
    Prefs.Preview=-1;
    Weather();
}
void AWalker::Options(AHands* H)
{
    if(Menu==-1){Menu=0; return;}
    if(BindingKey){
        for(auto K:H->Pressed)
        {
            if(K==EKeys::Escape){BindingKey=false;return;}
            bool Used=false;
            for(auto& Pair:Prefs.Keys)if(Pair.Key!=TEXT("Use")&&Pair.Value.Contains(K))Used=true;
            if(!Used&&K.IsValid()&&!K.IsMouseButton()&&K!=EKeys::Enter){
                Prefs.Keys[TEXT("Use")]={K}; BindingKey=false;return;
            }
        }
        return;
    }
    if(Action(H,TEXT("Menu"),true)){Menu=-1;return;}
    // The shortcut is only active on the pause screen.
    auto Morning=[&](){WaitUntil(Garden::Morning);Menu=-1;};
    if(H->Tap(EKeys::N)){Morning();return;}
    const int Nav=H->Tap(EKeys::Down)-H->Tap(EKeys::Up);
    const int Adjust=H->Tap(EKeys::Right)-H->Tap(EKeys::Left);
    int W=0,Ht=0;
    if(H->Click)H->GetViewportSize(W,Ht);
    const auto Resolved=PauseMenu::Resolve(Menu,Nav,Adjust,H->Tap(EKeys::Enter),
        H->Click,W,Ht,H->DownAt.X,H->DownAt.Y);
    Menu=Resolved.Selected;
    if(Resolved.Morning){Morning();return;}
    const bool Apply=Resolved.Apply;
    if(!Resolved.Diff&&!Apply)return;
    const int Diff=Resolved.Diff?Resolved.Diff:1;
    auto& P=Prefs;
    auto Change=[Diff](float& Val,float By,float Min,float Max) {Val=FMath::Clamp(Val+By*Diff,Min,Max);};
    using PauseMenu::Command;
    switch(PauseMenu::Rows[Menu].Id){
        case Command::Resume: if(Apply)Menu=-1;break;
        case Command::Pace: if(Apply)P.Walk=Defaults.Walk;else Change(P.Walk,20,60,400);break;
        case Command::Clock: if(Apply)P.Rate=Defaults.Rate;else Change(P.Rate,3,0,96);break;
        case Command::Preview: P.Preview=(P.Preview+1+Diff+25)%25-1;break;
        case Command::Wait: if(Apply){ WaitUntil(P.JumpHour); return; }
            P.JumpHour=(P.JumpHour+Diff+24)%24;break;
        case Command::Navigation: P.Map=!P.Map;break;
        case Command::Help: P.Assist=(P.Assist+Diff+3)%3;break;
        case Command::Fill: Change(P.Fill,.25,.4,5);break;
        case Command::Pick: Change(P.Pick,.1,.22,1.62);break;
        case Command::Stamina: P.Stamina=!P.Stamina;break;
        case Command::Drain: Change(P.Drain,.02,.02,.5);break;
        case Command::Recovery: Change(P.Recovery,.02,.02,.5);break;
        case Command::Overlays: P.HUD=!P.HUD;break;
        case Command::Energy: P.ShowEnergy=!P.ShowEnergy;break;
        case Command::Prompt: P.Prompt=!P.Prompt;break;
        case Command::Highlight: P.Highlight=!P.Highlight;break;
        case Command::Road: P.Road=!P.Road;break;
        case Command::Interval: Change(P.Interval,.25,0,8);
            if(Day.SongTime<=0)Day.SongIn=60*P.Interval;
            if(P.Interval==0)Day.SongTime=0;
            break;
        case Command::Volume: Change(P.Volume,.1,0,1); if(P.Volume<.01)P.Volume=0;break;
        case Command::Sensitivity: Change(P.Sensitivity,.02,.03,.39);break;
        case Command::Invert: P.Invert=!P.Invert;break;
        case Command::Remap: if(Apply)BindingKey=true;break;
        case Command::Defaults: if(Apply){Prefs=Defaults;if(!Day.SongTime)Day.SongIn=60*Prefs.Interval;}break;
        case Command::Restart: if(Apply)ResetEvening();break;
        case Command::Quit: if(Apply)UKismetSystemLibrary::QuitGame(this,H,EQuitPreference::Quit,false);break;
    }
    Weather();
}
void AFarmHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* W=Cast<AWalker>(GetOwningPawn());
    if(!W||!Canvas)return;
    const auto& P=W->Prefs;
    const auto& D=W->Day;
    float Width=Canvas->SizeX,Height=Canvas->SizeY;
    namespace MenuUI=PauseMenu;
    float S=MenuUI::Scale(Width,Height);
    auto Ink=Dye(0x142620),Paper=Dye(0xffefce),Gold=Dye(0xf3ba68),Ash=Dye(0xb3c1b4);
    auto Rect=[&](float X,float Y,float A,float B,Color C){
        DrawRect(C,(Width-MenuUI::DesignWidth*S)*.5+X*S,(Height-MenuUI::DesignHeight*S)*.5+Y*S,A*S,B*S);
    };
    auto Text=[&](const FString& Label,float X,float Y,Color C,float Scale=1.f,int Align=0){
        UFont* Font=GEngine->GetMediumFont();float A=0,B=0;
        GetTextSize(Label,A,B,Font,S*Scale);
        DrawText(Label,C,(Width-MenuUI::DesignWidth*S)*.5+X*S-Align*A*.5,(Height-MenuUI::DesignHeight*S)*.5+Y*S,Font,S*Scale);
    };
    if(W->Menu>=0)
    {
        DrawRect({.004,.012,.012,.58},0,0,Width,Height);
        Rect(189,60,902,600,Ink); Rect(190,60,901,3,Gold);
        Text(TEXT("Y O N D E R W O O D"),234,104,Gold,1.04);
        Text(TEXT("A day on the farm"),232,140,Paper,1.88);
        int Minutes=int(D.Hour*60)%1440;
        Text(FString::Printf(TEXT("Day %d    /    %02d:%02d"),int(D.Hour/24)+1,Minutes/60,Minutes%60),235,198,Ash,1.14);
        TArray<FString> Keys={TEXT("WASD  or  arrows     Move"),TEXT("Drag to look   /   Release pointer"),TEXT("R    Walk or run"),TEXT("Shift    Sprint"),TEXT("Space    Jump      C    Crouch"),
            W->Binding(TEXT("Use"))+TEXT("  or click    Interact"),TEXT("Q    Satchel       B    Lunch"),TEXT("H    Hide or restore overlays"),TEXT("Esc  or  Tab    Resume")};
        for(int I=0;I<Keys.Num();++I)Text(Keys[I],235,261+I*33,Ash,1.07);
        Rect(MenuUI::MorningX,MenuUI::MorningY,MenuUI::MorningWidth,MenuUI::MorningHeight,Dye(0x344a39));
        Text(TEXT("N    Wait until morning  /  07:00"),MenuUI::MorningX+10,MenuUI::MorningY+9,Gold,1.06);
        Text(W->Version,235,605,Gold,.95);
        Rect(554,104,1,516,Dye(0x52604b));
        int Menu=W->Menu;
        const auto Values=W->OptionsList();
        const int First=MenuUI::First(Menu);
        Text(FString::Printf(TEXT("PLAYTEST     /     %02d   of   %d"),Menu+1,MenuUI::Count),590,107,Gold,1.);
        for(int Slot=0;Slot<MenuUI::Visible;++Slot)
        {
            const int I=First+Slot;
            const auto& Row=MenuUI::Rows[I];
            const float Y=MenuUI::Top(Slot)+MenuUI::TextOffsetY;
            if(I==Menu)Rect(MenuUI::RowX,MenuUI::Top(Slot),MenuUI::RowWidth,MenuUI::HighlightHeight,Gold);
            Text(UTF8_TO_TCHAR(Row.Label),MenuUI::LabelX,Y,I==Menu?Ink:Paper,1.1);
            const bool Adjust=Row.Adjustable();
            Text(Values[I],Adjust?MenuUI::AdjustValueX:MenuUI::ValueX,Y,I==Menu?Ink:Ash,1.,2);
            if(Adjust){
                Text(TEXT("-"),MenuUI::MinusX,Y-3,I==Menu?Ink:Gold,1.22,1);
                Text(TEXT("+"),MenuUI::PlusX,Y-3,I==Menu?Ink:Gold,1.22,1);
            }
        }
        Text(TEXT("Up / down    Choose      Left / right    Adjust"),590,594,Ash,1.);
        return;
    }
    if(D.KitchenOpen){
        DrawKitchenMenu(*this,S,(Width-MenuUI::DesignWidth*S)*.5f,(Height-MenuUI::DesignHeight*S)*.5f,D.Plot,D.KitchenPick,
            W->Binding(TEXT("Use")),W->Binding(TEXT("Menu")));
        return;
    }
    if(!P.HUD)return;
    if(D.PackOpen){
        const PackList Items=D.Contents();
        DrawSatchel(*this,S,(Width-MenuUI::DesignWidth*S)*.5f,(Height-MenuUI::DesignHeight*S)*.5f,Items,
            Items.Find(D.Selected),W->Binding(TEXT("Use")),W->Binding(TEXT("Inspect")),D.Memory.SeedType());
        return;
    }
    if(W->Sketch)
    {
        DrawRect({.01,.02,.01,.55},0,0,Width,Height);
        Rect(192,47,896,626,Dye(0xe4d7b5));
        auto Screen=[&](Point Q){return FVector2D(Width*.5+Q.Y*.024*S,Height*.5-(Q.X+3600)*.024*S);};
        auto Dot=[&](Point Q,float R,Color C){
            auto B=Screen(Q);DrawRect(C,B.X-S*R/2,B.Y-S*R/2,R*S,R*S);
        };
        auto DrawTrail=[&](const TArray<Point>& Trail){
            for(int I=1;I<Trail.Num();++I){
                auto A=Screen(Trail[I-1]),B=Screen(Trail[I]);
                DrawLine(A.X,A.Y,B.X,B.Y,Dye(0x75543a),2*S);
            }
        };
        for(const auto& Trail:W->Map.Trails)DrawTrail(Trail);
        DrawTrail(StockLane::Route());
        for(int Y=-7800;Y<7700;Y+=90)Dot({Valley::Stream(Y),double(Y)},6,Dye(0x569897));
        for(int Y=5250;Y<10100;Y+=85)for(int X=1500;X<4600;X+=85)if(Valley::Lake({double(X),double(Y)})<0)Dot({double(X),double(Y)},4,Dye(0x579491));
        // The well is where the market path forks off the village road.
        for(int X=-15500;X<=-11500;X+=90)
            Dot({double(X),Glenoran::Bank(X)+360},8,Dye(0x569897));
        Dot({-13880,-74},10,Ink);
        Dot({-13880,-74},5,Paper);
        Text(TEXT("FARM   /   footpaths"),228,76,Ink,1.4);
        // Offset the optional sketch label away from the garden path.
        const auto Meadow=Screen({-1080,-6000});
        DrawLine(Meadow.X,Meadow.Y,Width*.5-170*S,Height*.5-86*S,Dye(0x50623c),1.5*S);
        Dot({-1080,-6000},11,Dye(0x50623c));
        Dot({-1080,-6000},5,Dye(0xf1bc4e));
        Text(TEXT("Woodland meadow"),464,259,Ink,1.,2);
        Text(TEXT("Cottage"),536,251,Ink,1.05,1);
        Text(TEXT("High trail"),615,124,Ink,1.05,1);
        Text(TEXT("Lake"),827,187,Paper,1.,1);
        Text(TEXT("Bridge"),632,413,Ink,1.);
        Text(TEXT("Stock farm"),508,512,Ink,1.,1);
        Text(TEXT("Well"),592,574,Ink,1.);
        Text(TEXT("Village"),651,619,Ink,1.);
        Text(TEXT("River"),756,589,Ink,1.);
        Text(TEXT("Potter"),519,610,Ink,1.);
        Text(TEXT("Mill"),674,369,Ink,1.);
        Text(TEXT("M   /   Close"),1038,621,Ink,1.,2);
        Dot(XY(W->Position),16,Paper);Dot(XY(W->Position),10,Dye(0xa03424));
        return;
    }
    if(P.ShowEnergy&&P.Stamina&&D.StaminaFade>.01){
        Ink.A=D.StaminaFade;Gold.A=D.StaminaFade;
        Rect(532,663,216,9,Ink);Rect(535,666,210*D.Breath,3,Gold);
        Ink.A=Gold.A=1;
    }
    if(P.Preview>=0){Rect(1032,42,194,34,Ink);Text(FString::Printf(TEXT("Sky preview   %02d:00"),P.Preview),1129,51,Paper,1.,1);}
    if(P.Road&&D.Notice){
        Rect(405,88,470,42,Ink); Text(TEXT("The road beyond the village is still closed."),640,100,Paper,1.09,1);
    }
    float PackY=47;
    if(D.Inspect>0){
        auto Item=[&](const FString& Title,const FString& Note=FString()){
            const float Height=Note.IsEmpty()?42:65;
            Rect(48,PackY,289,Height,Ink);
            Text(Title,64,PackY+10,Paper,1.04);
            if(!Note.IsEmpty())Text(Note,64,PackY+35,Gold);
            PackY+=Height+8;
        };
        if(D.Herbs.Marigold&&D.Showing(Pocket::Marigold))Item(TEXT("Marigold"),TEXT("Woodland meadow"));
        if(D.Herbs.Yarrow&&D.Showing(Pocket::Yarrow))Item(TEXT("Yarrow"),TEXT("Woodland meadow"));
        if(D.Herbs.Carrying()&&D.Showing(Pocket::Chamomile))Item(TEXT("Chamomile"),TEXT("For the drying bench"));
        if(D.Trip.HasJar()&&D.Showing(Pocket::Jar))Item(TEXT("Borrowed jar"),TEXT("Right at the jug in the village"));
        if(D.Trip.Flowers()&&D.Showing(Pocket::Flowers))Item(TEXT("Flowers for Etta"),TEXT("For the vase on the porch"));
        if(const int Type=D.InspectedCrop(); Type>=0){
            const TCHAR* Names[]={TEXT("Radishes"),TEXT("Turnips"),TEXT("Golden beets")};
            const int Count=D.Plot.Produce[Type];
            Item(FString::Printf(TEXT("%s    %d %s"),Names[Type],Count,Count==1?TEXT("bunch"):TEXT("bunches")),TEXT("For the pot by the fire"));
        }
        if(D.Jam.Holding()&&D.Showing(Pocket::Berries))Item(TEXT("Wild berries"),D.Jam.Packed()||D.Jam.Ready()?TEXT("For the next batch"):TEXT("For Granny's pantry dish"));
        if(D.Jam.Packed()&&D.Showing(Pocket::Jam))Item(TEXT("Berry jam"),D.Meal.Packed()?TEXT("For the heel of bread"):TEXT("For my next lunch"));
        if(D.Memory.Kept()&&D.Showing(Pocket::Seeds))Item(TEXT("Seeds in Granny's linen bag"));
    }
    const auto Offer=D.Offer();
    const bool ShowHint=P.Assist&&P.Prompt&&(D.HintTime>0||!D.ShutterHint.IsEmpty());
    const bool Prompt=D.Choice!=Aim::None;
    const bool Speaking=D.Looking==Aim::Crock||D.Looking==Aim::Potter||D.Looking==Aim::Fergus||
        D.Looking==Aim::Greet||D.Looking==Aim::None||(Offer.Managed&&!Offer.Available&&!ShowHint);
    if(Prompt||(Speaking&&D.SpeechTime>0)){
        const float Top=Prompt?535:578;
        Rect(284,Top,712,Prompt?151:84,Ink);
        Rect(284,Top,4,Prompt?151:84,Gold);
        Text(D.Speaker,309,Top+12,Gold,1.05);
        Text(D.Words,309,Top+40,Paper,1.09);
        if(Prompt){
            const bool Taking=D.Choice==Aim::Crock;
            Rect(309,626,324,45,Gold);
            Rect(647,626,324,45,Dye(0x375046));
            Text(W->Binding(TEXT("Use"))+(Taking?TEXT("    Take the jar"):TEXT("    Give the jar back")),471,639,Ink,1.07,1);
            Text(W->Binding(TEXT("Lunch"))+TEXT("    Another time"),809,639,Paper,1.07,1);
        }
        return;
    }
    if(!P.Assist)return;
    if(D.Home.Resting()){
        if(P.Prompt&&D.Home.Sitting&&D.Home.Seat==1.){
            Rect(1032,638,196,40,Ink);
            Text(W->Binding(TEXT("Use"))+TEXT("    Stand up"),1130,648,Paper,1.,1);
        }
        return;
    }
    if(D.Dinner.Seated){
        if(P.Prompt&&D.Dinner.Blend==1.){
            Rect(1032,638,196,40,Ink);
            Text(W->Binding(TEXT("Use"))+TEXT("    Stand up"),1130,648,Paper,1.,1);
            const FString Reply=W->SupperCaption();
            if(!Reply.IsEmpty()){
                Rect(325,43,630,44,Ink);
                Text(Reply,640,55,Paper,1.04,1);
            }
        }
        return;
    }
    if(P.Prompt&&D.Meal.Packed()&&(D.ParcelLift>0||D.Showing(Pocket::Lunch))){
        const float Y=PackY;
        Rect(48,Y,293,65,Ink);
        Text(TEXT("Bread and hard cheese"),64,Y+9,Paper,1.08);
        Text(W->Binding(TEXT("Lunch"))+TEXT("    Unwrap outside"),64,Y+35,Gold);
    }
    bool Low=D.Looking==Aim::Pat||D.Meal.InHands()||D.Find(1)>=0||D.Inspect>0||
        D.Ewe.Holding!=Supply::None||D.ParcelLift>0;
    float Y=Low?38:555;
    const bool AskSheep=D.Looking==Aim::Pat&&D.CanAskSheep();
    if(ShowHint){
        const float Top=AskSheep?(P.Road&&D.Notice?138:92):(Low?Y:591);
        Rect(350,Top,580,44,Ink);Text(D.CurrentHint(),640,Top+12,Paper,1.04,1);
        if(!AskSheep)return;
    }
    if(D.Looking==Aim::None||D.Looking==Aim::Occupied)return;
    if(D.Looking==Aim::Pot&&D.Cooking.Active())return;
    if(D.Looking==Aim::Fergus&&!D.Mill.Ready())return;
    if(IsRoadObject(D.Looking)&&(D.Touch>0||!D.Road.CanUse(D.Looking)))return;
    if(Offer.Managed){
        if(!Offer.Available)return;
    }else{
        if(IsFarmObject(D.Looking)&&(D.Touch>0||!D.Yard.CanUse(D.Looking)))return;
        if(IsCottageObject(D.Looking)&&(D.Touch>0||!D.Home.Available()))return;
    }
    if(P.Highlight&&P.Assist==2&&D.Looking!=Aim::Eat)
    {
        auto Spot=Project(D.Target);
        if(Spot.Z>0)DrawLine(Spot.X-15*S,Spot.Y,Spot.X+15*S,Spot.Y,Gold,3*S);
    }
    if(!P.Prompt)return;
    if(AskSheep){
        // Keep both gestures in view while the route or response is visible.
        const FString Keys=W->Binding(TEXT("Use"))+TEXT(" / Left click");
        float KeyWidth=0,KeyHeight=0;
        GetTextSize(Keys,KeyWidth,KeyHeight,GEngine->GetMediumFont(),S);
        const float KeyScale=KeyWidth>156*S?156*S/KeyWidth:1.f;
        Rect(350,Y,580,46,Ink);
        Rect(360,Y+8,172,29,Gold);
        Text(Keys,446,Y+13+9*(1-KeyScale),Ink,KeyScale,1);
        Text(TEXT("Tap"),548,Y+13,Gold,1.05);
        Text(TEXT("Stroke the sheep"),590,Y+13,Paper,1.05);
        Rect(738,Y+10,1,26,Dye(0x52604b));
        Text(TEXT("Hold"),754,Y+13,Gold,1.05);
        Text(D.Pet==Sheep::Following?TEXT("Stay here"):TEXT("Come along"),807,Y+13,Paper,1.05);
        const float Progress=D.SheepInput.Progress();
        if(Progress>0&&Progress<1)Rect(739,Y+43,191*Progress,3,Gold);
        return;
    }
    FString Verb;
    if(Offer.Managed)Verb=UTF8_TO_TCHAR(Offer.Verb);
    else switch(D.Looking){
        case Aim::ClimbLoft:Verb=TEXT("Climb to Cade's loft");break;
        case Aim::LeaveLoft:Verb=TEXT("Climb down to the kitchen");break;
        case Aim::Marigold:Verb=TEXT("Gather marigold");break;
        case Aim::Yarrow:Verb=TEXT("Gather yarrow");break;
        case Aim::Chamomile:Verb=TEXT("Gather chamomile");break;
        case Aim::HerbBench:Verb=D.Herbs.Carrying()?TEXT("Lay out the chamomile"):
            D.Herbs.Placed()?TEXT("Check the drying flowers"):TEXT("Look at Etta's workbench");break;
        case Aim::Crock:Verb=D.Trip.Available()?TEXT("Look at the borrowed jar"):
            D.Trip.Flowers()?TEXT("Put flowers in the vase"):D.Trip.Home()?TEXT("Smell the flowers"):TEXT("Look at the vase");break;
        case Aim::Rustle:Verb=TEXT("Tap the hollow log");break;
        case Aim::Chimes:Verb=TEXT("Brush the clay chimes");break;
        case Aim::Scales:Verb=TEXT("Tip the apple scales");break;
        case Aim::Well:Verb=TEXT("Turn the well crank");break;
        case Aim::Boat:Verb=TEXT("Launch the reed boat");break;
        case Aim::Stone:Verb=TEXT("Flick a pebble");break;
        case Aim::Hollow:Verb=D.Yard.Open?TEXT("Close the little door"):TEXT("Open the little door");break;
        case Aim::Lantern:Verb=D.Home.Lit?TEXT("Shade the lantern"):TEXT("Open the lantern hood");break;
        case Aim::Workbox:Verb=D.Home.TinOpen?TEXT("Close the sewing tin"):TEXT("Open the sewing tin");break;
        case Aim::Fergus:Verb=TEXT("Talk to Fergus");break;
        case Aim::Potter:Verb=TEXT("Talk to the potter");break;
        case Aim::Join:Verb=D.Dinner.Served()?TEXT("Sit with Granny"):TEXT("Join Granny for supper");break;
        case Aim::Seeds:Verb=TEXT("Take the seeds she saved");break;
        case Aim::Parcel:Verb=TEXT("Take the lunch she packed");break;
        case Aim::Eat:Verb=TEXT("Eat lunch       ")+W->Binding(TEXT("Lunch"))+TEXT("  /  Wrap up");break;
        case Aim::Lake:Verb=TEXT("Hold to fill the can");break;
        case Aim::Door:Verb=D.DoorOpen?TEXT("Close the door"):TEXT("Open the door");break;
        case Aim::Greet:Verb=TEXT("Greet Granny");break;
        case Aim::Pat:Verb=D.Ewe.Holding==Supply::Blanket?TEXT("Tuck her in"):
            D.Ewe.Holding==Supply::Hay?TEXT("Offer the hay"):TEXT("Stroke the sheep");break;
        case Aim::Hay:Verb=D.Ewe.Fed?TEXT("Check the rack"):D.Ewe.Holding==Supply::Hay?TEXT("Put the hay back"):TEXT("Take some hay");break;
        case Aim::Blanket:Verb=D.Ewe.Warm?TEXT("Check the shelf"):D.Ewe.Holding==Supply::Blanket?TEXT("Fold it back up"):TEXT("Take the blanket");break;
        case Aim::Garden:Verb=W->GardenPrompt();break;
        case Aim::Pot:Verb=D.Plot.Bunches>1?
            TEXT("Choose vegetables"):D.Plot.Bunches?TEXT("Add vegetables to soup"):TEXT("Smell the soup");break;
        case Aim::Post:Verb=TEXT("Trace the height marks");break;
        case Aim::Barn:Verb=TEXT("Check the barn latch");break;
        case Aim::Table:Verb=TEXT("Check the table");break;
        case Aim::Berries:Verb=D.Jam.CanPick()?TEXT("Pick berries"):TEXT("Check the basket");break;
        case Aim::Pantry:
            Verb=D.Jam.Ready()?TEXT("Pack the berry jam"):D.Jam.Waiting()?TEXT("Check the berries"):
                D.Jam.Packed()?TEXT("Check the pantry"):D.Jam.Holding()?TEXT("Leave berries for Granny"):TEXT("Look at the berry dish");
            break;
        case Aim::Shelf:Verb=D.Find(1)<0?TEXT("Take a bowl"):TEXT("Return the bowl");break;
        default:Verb=TEXT("Set this place");break;
    }
    Rect(439,Y,402,46,Ink);Rect(450,Y+8,97,29,Gold);
    const bool ClickOnly=D.Looking==Aim::LeaveLoft&&D.HatchClickOnly;
    Text(ClickOnly?FString(TEXT("Click")):W->Binding(TEXT("Use"))+TEXT(" / Click"),498,Y+13,Ink,.98,1);
    Text(Verb,565,Y+13,Paper,1.1);
    if(D.Doing!=Aim::None)Rect(440,Y+43,400*D.Contact/D.TargetTime,3,Gold);
}
