#pragma once
#include "FarmObjects.h"
#include <cmath>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace Farm::Nearby
{
// Relative roll in degrees, matching the casting, cord and clapper in Barn.cpp.
struct BellMotion
{
    double Swing, Cord, Clapper;
};

class Bells
{
    std::unordered_set<std::string> Registered;
    std::unordered_map<std::string,double> Active;

public:
    static constexpr double Contact=.39;

    // Pass the full key from the place registry, never the local object name.
    bool Register(const std::string& Id){
        return !Id.empty() && Registered.insert(Id).second;
    }
    bool Unregister(const std::string& Id){
        Active.erase(Id); // Cancel even an imminent contact before an ID can return.
        return Registered.erase(Id)!=0;
    }
    double Age(const std::string& Id) const {
        const auto It=Active.find(Id);
        return It==Active.end()?10.:It->second;
    }
    bool CanRing(const std::string& Id,const FarmObjects& Yard) const {
        if(!Registered.count(Id))return false;
        auto Rules=Yard;
        Rules.BellAge=Age(Id);
        return Rules.CanUse(Aim::Bell);
    }
    bool Ring(const std::string& Id,FarmObjects& Yard){
        if(!Registered.count(Id))return false;
        // Use the original hand and cooldown rules without resetting the native bell.
        auto Rules=Yard;
        Rules.BellAge=Age(Id);
        if(!Rules.Use(Aim::Bell))return false;
        Active[Id]=Rules.BellAge;
        Yard.Last=Rules.Last;
        Yard.Gesture=Rules.Gesture;
        return true;
    }

    // Call alongside Yard.Advance with the same active seconds. The shared
    // hand lock lasts longer than the pull, so at most one strike is pending.
    // Play the returned instance's sound from contact, skipping the lead-in.
    std::string Advance(double Dt){
        std::string Sound;
        if(!(Dt>0) || !std::isfinite(Dt))return Sound;
        for(auto It=Active.begin();It!=Active.end();){
            double& Seconds=It->second;
            const double Previous=Seconds;
            Seconds+=Dt;
            if(Previous<Contact && Seconds>=Contact)Sound=It->first;
            if(Seconds>=10.)It=Active.erase(It);
            else ++It;
        }
        return Sound;
    }

    BellMotion Motion(const std::string& Id) const {
        const double Seconds=Age(Id);
        if(Seconds<=.18 || Seconds>=2.8)return {};
        const auto Smooth=[](double T){return T*T*(3-2*T);};
        const double T=std::max(0.,Seconds-Contact);
        const double Stroke=Seconds<Contact?Smooth((Seconds-.18)/(Contact-.18)):
                            Seconds>2.3?Smooth((2.8-Seconds)/.5):1.;
        const double Swing=-28*Stroke*std::exp(-2*T)*std::cos(9*T);
        const double Strike=23*Stroke*std::exp(-3*T)*std::cos(15*T);
        const double Sway=4*Stroke*std::exp(-1.6*T)*std::sin(6*T);
        return {Swing,Sway-Swing,Strike};
    }
};
}
