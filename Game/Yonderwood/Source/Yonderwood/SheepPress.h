#pragma once

namespace Farm
{
enum class SheepAction { None, Stroke, Toggle };

struct SheepPress
{
    bool Active() const {return Source!=Input::Idle;}
    bool UsingPointer() const {return Source==Input::Pointer;}
    double Progress() const {return Seconds/HoldTime;}
    void Cancel(){Source=Input::Idle; Seconds=0;}

    // Eligible follows the initiating input. Cancel on pause or binding changes.
    SheepAction Update(double Dt,bool Eligible,bool Press,bool Held,
                       bool PointerPress,bool PointerHeld,bool Click,bool Drag)
    {
        if(!Eligible||Drag){
            Cancel();
            return SheepAction::None;
        }
        if(!Active()){
            if(PointerPress)Source=Input::Pointer;
            else if(Press)Source=Input::Key;
            else return SheepAction::None;
        }

        // Release is observed before counting time. A missing mouse button
        // without a click can be a drag that ended between frames.
        if(!(UsingPointer()?PointerHeld:Held)){
            const bool Tap=Seconds<HoldTime&&(!UsingPointer()||Click);
            Cancel();
            return Tap?SheepAction::Stroke:SheepAction::None;
        }
        if(Seconds<HoldTime && Dt>0){
            Seconds+=Dt;
            if(Seconds>=HoldTime){
                Seconds=HoldTime;
                return SheepAction::Toggle;
            }
        }
        return SheepAction::None;
    }

private:
    enum class Input { Idle, Key, Pointer };
    Input Source=Input::Idle;
    static constexpr double HoldTime=.55;
    double Seconds=0;
};
}
