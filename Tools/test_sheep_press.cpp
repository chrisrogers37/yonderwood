#include "../Game/Yonderwood/Source/Yonderwood/SheepPress.h"
#include <cassert>

using namespace Farm;

int main()
{
    SheepPress Input;
    using enum SheepAction;
    auto Key=[&](double Dt,bool Press,bool Held,bool Eligible=true){
        return Input.Update(Dt,Eligible,Press,Held,false,false,false,false);
    };
    auto Mouse=[&](double Dt,bool Press,bool Held,bool Click=false,bool Drag=false,bool Eligible=true){
        return Input.Update(Dt,Eligible,false,false,Press,Held,Click,Drag);
    };

    // A mapped key or a pointer can go down and up between two frames.
    assert(Key(.6,true,false)==Stroke);
    assert(Mouse(.6,true,false,true)==Stroke);
    assert(Mouse(.01,true,false,true)==Stroke);
    assert(!Input.Active() && Input.Progress()==0);
    assert(Key(.54,true,true)==None);
    assert(Key(.1,false,false)==Stroke);
    assert(Key(.1,false,false)==None);

    assert(Key(.3,true,true)==None);
    assert(Input.Active() && !Input.UsingPointer());
    assert(Input.Progress()>.5 && Input.Progress()<.6);
    assert(Key(.25,false,true)==Toggle);
    assert(Key(1,false,true)==None && Input.Progress()==1);
    assert(Key(.01,false,false)==None && !Input.Active());

    // A pointer release requires a real click, and never pets after a hold.
    assert(Mouse(.1,true,true)==None && Input.UsingPointer());
    assert(Mouse(.1,false,false,true)==Stroke);
    assert(Mouse(.1,true,true)==None);
    assert(Mouse(.1,false,false)==None);
    assert(Mouse(.1,false,false,true)==None);
    assert(Mouse(.55,true,true)==Toggle);
    assert(Mouse(.1,false,true)==None);
    assert(Mouse(.1,false,false,true)==None && !Input.Active());

    // Walking into range mid-press, looking away, dragging or pausing.
    assert(Key(.2,true,true,false)==None);
    assert(Key(.8,false,true)==None);
    assert(Key(.1,false,false)==None);
    assert(Mouse(.2,true,true,false,false,false)==None);
    assert(Mouse(.1,false,false,true)==None);
    assert(Mouse(.2,true,true)==None);
    assert(Mouse(.5,false,true,false,false,false)==None);
    assert(Mouse(.1,false,false,true)==None);
    assert(Mouse(.2,true,true)==None);
    assert(Mouse(.5,false,false,false,true)==None);
    assert(Mouse(.1,false,false,true)==None);
    assert(Key(.4,true,true)==None);
    Input.Cancel();
    assert(!Input.Active() && Input.Progress()==0);
    assert(Key(.3,false,true)==None);
    assert(Key(.1,false,false)==None);

    // The first source owns the gesture. A simultaneous start favors pointer.
    assert(Key(.2,true,true)==None);
    assert(Input.Update(.1,true,false,true,true,false,true,false)==None);
    assert(Key(.1,false,false)==Stroke);
    assert(Input.Update(.2,true,true,true,true,true,false,false)==None);
    assert(Input.UsingPointer());
    assert(Input.Update(.4,true,false,true,false,false,true,false)==Stroke);
    assert(Key(.8,false,true)==None);
    assert(Key(.1,false,false)==None);
    assert(Key(.1,true,false)==Stroke);
}
