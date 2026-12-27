#pragma once
#include <algorithm>

namespace Farm
{
// No inventory, clock or quest dependencies. Fixtures remember their position
// until the outing is restarted. The seat affects the camera only.
struct CottageObjects
{
    double Lamp=1, Lid=0, BrushAge=10, Seat=0, Cooldown=0;
    bool Lit=true, TinOpen=false, Sitting=false;
    bool Resting() const {return Sitting || Seat>0;}
    bool Available() const {return !Resting() && Cooldown<=0;}
    bool Slide(){
        if(!Available())return false;
        Lit=!Lit; Cooldown=.86;
        return true;
    }
    bool OpenTin(){
        if(!Available())return false;
        TinOpen=!TinOpen; Cooldown=.86;
        return true;
    }
    bool CanBrush() const {return Available() && BrushAge>=3.;}
    bool Brush(){
        if(!CanBrush())return false;
        BrushAge=0; Cooldown=.86;
        return true;
    }
    bool Sit(){
        if(!Available())return false;
        Sitting=true;
        return true;
    }
    void Leave(){Sitting=false;}
    void Advance(double Dt){
        auto SlideTo=[Dt](double T, bool Up, double Seconds){
            return std::clamp(T+(Up?Dt:-Dt)/Seconds,0.,1.);
        };
        Cooldown=std::max(0.,Cooldown-Dt);
        const double Motion=std::min(Dt,std::max(0.,.66-Cooldown));
        // Let the hand reach the object before the hinge moves.
        Lamp=std::clamp(Lamp+(Lit?Motion:-Motion)/.48,0.,1.);
        Lid=std::clamp(Lid+(TinOpen?Motion:-Motion)/.54,0.,1.);
        BrushAge=std::min(10.,BrushAge+Dt);
        Seat=SlideTo(Seat,Sitting,Sitting?.88:.42);
    }
};
}
