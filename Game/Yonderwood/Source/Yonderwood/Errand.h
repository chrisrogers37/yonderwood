#pragma once

namespace Farm
{
struct Errand
{
    bool Available()const{return State==Stage::Porch;}
    bool HasJar()const{return State==Stage::CarryingJar;}
    bool Flowers()const{return State==Stage::CarryingFlowers;}
    bool Home()const{return State==Stage::Vase;}
    bool Returned()const{return Flowers() || Home();}
    bool Remembered()const{return Recognized;}

    bool Take()
    {
        if(!Available())return false;
        State=Stage::CarryingJar;
        return true;
    }
    bool Give()
    {
        if(!HasJar())return false;
        State=Stage::CarryingFlowers;
        AtWheel=true;
        return true;
    }
    bool Arrange()
    {
        if(!Flowers())return false;
        State=Stage::Vase;
        return true;
    }

    bool Visit()
    {
        if(AtWheel)return false;
        AtWheel=true;
        if(!Returned())return false;
        Recognized=true;
        return true;
    }
    // Remember a conversation only after the visitor walks away.
    void Chat(){Spoke=true;}
    bool Familiar()const{return Met;}
    void Leave()
    {
        AtWheel=false;
        if(Spoke)Met=true;
    }
    // Nothing expires, and waiting beside the wheel is still the same visit.
    void Dawn(){}

private:
    enum class Stage { Porch, CarryingJar, CarryingFlowers, Vase };
    Stage State=Stage::Porch;
    bool AtWheel=false;
    bool Recognized=false;
    bool Spoke=false;
    bool Met=false;
};
}
