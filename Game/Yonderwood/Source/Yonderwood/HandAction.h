#pragma once

namespace Farm
{
enum class Handling { None, Harvest, Latch, Take, Return, Set };

// Keep the chosen row, bowl or latch stable while aim moves. The object
// changes ownership once, at contact. Later motion can only shorten release.
struct HandAction
{
    Handling Kind=Handling::None;
    int Index=-1, Destination=-1;
    double Age=0;
    bool Committed=false;
    bool Busy()const {return Kind!=Handling::None;}
    bool Bowl()const {return Kind==Handling::Take||Kind==Handling::Return||Kind==Handling::Set;}
    double Contact()const
    {
        switch(Kind){
        case Handling::Harvest:return .44;
        case Handling::Latch:return .20;
        case Handling::Take:return .35;
        default:return .58;
        }
    }
    double Duration()const
    {
        switch(Kind){
        case Handling::Harvest:return 1.05;
        case Handling::Latch:return .60;
        case Handling::Take:return .95;
        default:return .88;
        }
    }
    bool Start(Handling What,int Which,int Where=-1)
    {
        if(Busy()||What==Handling::None)return false;
        *this={What,Which,Where};
        return true;
    }
    bool Advance(double Dt,bool Interrupted)
    {
        if(!Busy())return false;
        if(Interrupted&&!(Bowl()&&Committed)){*this={};return false;}
        Age+=Dt;
        if(!Committed&&Age>=Contact()){
            Committed=true;
            return true;
        }
        if(Age>=Duration())*this={};
        return false;
    }
};
}
