#include "../Game/Yonderwood/Source/Yonderwood/PauseMenu.h"
#include <cassert>
#include <initializer_list>
#include <string_view>

using namespace Farm::PauseMenu;

// Stable scripted indices and the text to the left of each value.
constexpr Row Original[]={
    {Command::Resume,"Return to the farm",Mode::Activate},
    {Command::Pace,"Walking pace  /  Enter resets",Mode::AdjustAndApply},
    {Command::Clock,"World clock  /  Enter resets",Mode::AdjustAndApply},
    {Command::Preview,"Preview sky",Mode::Adjust},
    {Command::Wait,"Wait until  /  Enter",Mode::AdjustAndApply},
    {Command::Navigation,"Navigation",Mode::Adjust},
    {Command::Help,"Interaction help",Mode::Adjust},
    {Command::Fill,"Fill watering can",Mode::Adjust},
    {Command::Pick,"Pick berries",Mode::Adjust},
    {Command::Stamina,"Sprint stamina",Mode::Adjust},
    {Command::Drain,"Sprint drain",Mode::Adjust},
    {Command::Recovery,"Recovery",Mode::Adjust},
    {Command::Overlays,"Show all overlays",Mode::Adjust},
    {Command::Energy,"Stamina bar",Mode::Adjust},
    {Command::Prompt,"Action text",Mode::Adjust},
    {Command::Highlight,"Target highlight",Mode::Adjust},
    {Command::Road,"Road notice",Mode::Adjust},
    {Command::Interval,"Quiet between songs",Mode::Adjust},
    {Command::Volume,"Sound volume",Mode::Adjust},
    {Command::Sensitivity,"Look sensitivity",Mode::Adjust},
    {Command::Invert,"Invert vertical look",Mode::Adjust},
    {Command::Remap,"Interact key  /  Enter",Mode::Activate},
    {Command::Defaults,"Restore defaults",Mode::EnterOnly},
    {Command::Restart,"Restart evening",Mode::EnterOnly},
    {Command::Quit,"Quit to desktop",Mode::EnterOnly}
};

void Check(Input Result,int Selected,int Diff=0,bool Apply=false)
{
    assert(Result.Selected==Selected);
    assert(Result.Diff==Diff);
    assert(Result.Apply==Apply);
    assert(!Result.Morning);
}

void Pointer(int Width,int Height,double Scale,int Left,int Above)
{
    auto Click=[&](int Menu,double X,double Y,int Diff=0,bool Enter=false,int Nav=0){
        return Resolve(Menu,Nav,Diff,Enter,true,Width,Height,Left+Scale*X,Above+Scale*Y);
    };
    for(int Menu=0;Menu<25;++Menu){
        int Start=Menu<5?0:Menu>19?14:Menu-5;
        assert(First(Menu)==Start);
        for(int Slot=0;Slot<11;++Slot){
            int I=Start+Slot;
            int Y=145+39*Slot;
            assert(Top(Slot)==Y);
            bool Activate=I==0||I==21;
            bool Body=Activate||I==1||I==2||I==4;
            Check(Click(Menu,578,Y),I,0,Body);
            // The two pixels below the highlight still belong to this row.
            Check(Click(Menu,919,Y+38.75,-1,true),I,Body?-1:0,Body);
            for(double X:{919.25,984.,984.25,1060.}){
                int Direction=X>984?1:-1;
                if(I>=22){
                    Check(Click(Menu,X,Y,-1,true),I);
                }else{
                    Check(Click(Menu,X,Y),I,Activate?0:Direction,Activate);
                    Check(Click(Menu,X,Y,-Direction,true),I,Activate?-Direction:Direction,true);
                }
            }
        }
        Check(Click(Menu,577.75,145,1,true),Menu);
        Check(Click(Menu,1060.25,145,1,true),Menu);
        Check(Click(Menu,952,144.75,1,true),Menu);
        Check(Click(Menu,952,574,1,true),Menu);
    }
    // Navigation changes the viewport before the press is interpreted.
    Check(Click(5,704,184,0,false,1),2,0,true);
    Check(Click(0,704,418,0,false,-1),21,0,true);
    Check(Click(24,704,574,1,true,1),0);
    for(double X:{225.,529.})
        for(double Y:{552.,588.})
            assert(Click(24,X,Y,1,true).Morning);
    Check(Click(24,224.75,570,1,true),24);
    Check(Click(24,529.25,570,1,true),24);
    Check(Click(24,360,551.75,1,true),24);
    Check(Click(24,360,588.25,1,true),24);
}

int main()
{
    static_assert(Count==25 && Visible==11);
    for(int I=0;I<25;++I){
        assert(Rows[I].Id==Original[I].Id);
        assert(Rows[I].Label==std::string_view(Original[I].Label));
        assert(Rows[I].Behavior==Original[I].Behavior);
        assert(Rows[I].Adjustable()==(I>=1&&I<=20));
        Check(Resolve(I,-1,0,false),(I+24)%25);
        Check(Resolve(I,1,0,false),(I+1)%25);
        // Pure routing only. The adapter gates effects on Apply for 0 and 21–24.
        for(int Diff:{-1,0,1}){
            Check(Resolve(I,0,Diff,false),I,Diff);
            Check(Resolve(I,0,Diff,true),I,Diff,true);
        }
    }
    Check(Resolve(0,-1,1,true,true,0,720),24);
    Check(Resolve(24,1,1,true,true,1280,0),0);
    Pointer(1280,720,1,0,0);
    Pointer(1920,1080,1.5,0,0);
    Pointer(1280,960,1,0,120);
    Pointer(1600,720,1,160,0);
}
