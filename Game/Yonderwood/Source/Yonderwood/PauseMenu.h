#pragma once

namespace Farm::PauseMenu
{
enum class Command {
    Resume, Pace, Clock, Preview, Wait, Navigation, Help, Fill, Pick, Stamina,
    Drain, Recovery, Overlays, Energy, Prompt, Highlight, Road, Interval, Volume,
    Sensitivity, Invert, Remap, Defaults, Restart, Quit
};
enum class Mode { Activate, AdjustAndApply, Adjust, EnterOnly };

struct Row
{
    Command Id;
    const char* Label;
    Mode Behavior;

    constexpr bool Adjustable() const
    {
        return Behavior==Mode::Adjust || Behavior==Mode::AdjustAndApply;
    }
};

// Row order is also used by scripted walks.
inline constexpr Row Rows[]={
    {Command::Resume,      "Return to the farm",           Mode::Activate},
    {Command::Pace,        "Walking pace  /  Enter resets",Mode::AdjustAndApply},
    {Command::Clock,       "World clock  /  Enter resets", Mode::AdjustAndApply},
    {Command::Preview,     "Preview sky",                  Mode::Adjust},
    {Command::Wait,        "Wait until  /  Enter",         Mode::AdjustAndApply},
    {Command::Navigation,  "Navigation",                   Mode::Adjust},
    {Command::Help,        "Interaction help",             Mode::Adjust},
    {Command::Fill,        "Fill watering can",            Mode::Adjust},
    {Command::Pick,        "Pick berries",                 Mode::Adjust},
    {Command::Stamina,     "Sprint stamina",               Mode::Adjust},
    {Command::Drain,       "Sprint drain",                 Mode::Adjust},
    {Command::Recovery,    "Recovery",                     Mode::Adjust},
    {Command::Overlays,    "Show all overlays",            Mode::Adjust},
    {Command::Energy,      "Stamina bar",                  Mode::Adjust},
    {Command::Prompt,      "Action text",                  Mode::Adjust},
    {Command::Highlight,   "Target highlight",             Mode::Adjust},
    {Command::Road,        "Road notice",                  Mode::Adjust},
    {Command::Interval,    "Quiet between songs",          Mode::Adjust},
    {Command::Volume,      "Sound volume",                 Mode::Adjust},
    {Command::Sensitivity, "Look sensitivity",             Mode::Adjust},
    {Command::Invert,      "Invert vertical look",         Mode::Adjust},
    {Command::Remap,       "Interact key  /  Enter",       Mode::Activate},
    {Command::Defaults,    "Restore defaults",             Mode::EnterOnly},
    {Command::Restart,     "Restart evening",              Mode::EnterOnly},
    {Command::Quit,        "Quit to desktop",              Mode::EnterOnly}
};
inline constexpr int Count=sizeof(Rows)/sizeof(Rows[0]);
inline constexpr int Visible=11;
static_assert(Count>=Visible);

constexpr int First(int Selected)
{
    const int Start=Selected-Visible/2;
    return Start<0 ? 0 : Start>Count-Visible ? Count-Visible : Start;
}

inline constexpr int DesignWidth=1280, DesignHeight=720;
inline constexpr int MorningX=225, MorningY=552, MorningWidth=304, MorningHeight=36;
inline constexpr int RowX=578, RowWidth=483, RowHeight=39, HighlightHeight=37;
inline constexpr int TextOffsetY=9, LabelX=591, AdjustValueX=907, ValueX=1045;
inline constexpr int MinusEdge=919, PlusEdge=984;
inline constexpr int MinusX=(MinusEdge+PlusEdge+1)/2, PlusX=MinusX+(PlusEdge-MinusEdge);

constexpr int Top(int Slot){return 145+Slot*RowHeight;}

// Keep float precision for the HUD and double for press coordinates.
template<class Real>
constexpr Real Scale(Real Width,Real Height)
{
    const Real Horizontal=Width/DesignWidth, Vertical=Height/DesignHeight;
    return Horizontal<Vertical ? Horizontal : Vertical;
}

struct Input
{
    int Selected;
    int Diff;
    bool Apply;
    bool Morning;
};

constexpr Input Resolve(int Selected,int Nav,int Diff,bool Apply,bool Click=false,
                        int Width=0,int Height=0,double X=0,double Y=0)
{
    Selected=(Selected+Nav+Count)%Count;
    if(!Click)return {Selected,Diff,Apply,false};

    // A missed click consumes any simultaneous adjustment or Enter.
    const double S=Scale(double(Width),double(Height));
    if(S<=0)return {Selected,0,false,false};
    X=(X-Width*.5)/S+DesignWidth*.5;
    Y=(Y-Height*.5)/S+DesignHeight*.5;
    if(X>=MorningX && X<=MorningX+MorningWidth && Y>=MorningY && Y<=MorningY+MorningHeight)
        return {Selected,0,false,true};

    if(!(X>=RowX && X<=RowX+RowWidth-1 && Y>=Top(0) && Y<Top(Visible)))
        return {Selected,0,false,false};

    Selected=First(Selected)+int((Y-Top(0))/RowHeight);
    const Row& Target=Rows[Selected];
    if(Target.Adjustable()){
        if(X>PlusEdge)return {Selected,1,Apply,false};
        if(X>MinusEdge)return {Selected,-1,Apply,false};
    }
    if(Target.Behavior==Mode::Activate || Target.Behavior==Mode::AdjustAndApply)
        return {Selected,Diff,true,false};
    return {Selected,0,false,false};
}
}
