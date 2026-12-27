#pragma once

namespace Farm
{
// A single parcel. The food is spent only on the deliberate eat action.
// Crossing dawn while carrying it never duplicates or discards the meal.
struct Lunch
{
    enum class Stage { Window, Packed, Open, Eating, Finished };
    Stage State=Stage::Window;
    int Meals=0;
    double Elapsed=0;
    static constexpr double Duration=3.6;
    bool Ready()const{return State==Stage::Window;}
    bool Packed()const{return State==Stage::Packed;}
    bool Open()const{return State==Stage::Open;}
    bool Eating()const{return State==Stage::Eating;}
    bool InHands()const{return Open()||Eating();}
    bool Take()
    {
        if(!Ready())return false;
        State=Stage::Packed;
        return true;
    }
    bool Unwrap()
    {
        if(!Packed())return false;
        State=Stage::Open;
        return true;
    }
    bool Eat()
    {
        if(!Open())return false;
        State=Stage::Eating;
        Elapsed=0;
        ++Meals;
        return true;
    }
    void Stow()
    {
        if(Open())State=Stage::Packed;
        if(Eating())State=Stage::Finished;
        Elapsed=0;
    }
    void Advance(double Dt)
    {
        if(!Eating())return;
        Elapsed+=Dt;
        if(Elapsed>=Duration)Stow();
    }
    void Dawn()
    {
        if(Eating()||State==Stage::Finished){State=Stage::Window;Elapsed=0;}
    }
};
}
