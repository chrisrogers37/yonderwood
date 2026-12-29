#pragma once
#include <algorithm>

namespace Farm
{
// The invitation belongs to the two place settings. Only the player's
// decision to join her serves the food. A return visit keeps that meal.
struct Supper
{
    enum class Broth { None, Onion, Garden };
    Broth Dish=Broth::None;
    int Recipe=0; // Frozen at first serving.
    static constexpr double SitSeconds=.85, StandSeconds=.42, Duration=4.4;
    double Elapsed=0, Blend=0;
    bool Seated=false;
    bool Served()const{return Dish!=Broth::None;}
    bool FromGarden()const{return Dish==Broth::Garden;}
    bool Finished()const{return Elapsed>=Duration;}

    bool Join(bool GrannyReady)
    {
        if(!GrannyReady||Seated||Blend>0)return false;
        Seated=true;
        return true;
    }
    void Stand()
    {
        Seated=false;
        if(Served())Elapsed=Duration;
    }
    void Advance(double Dt,bool Vegetables)
    {
        if(!Seated){
            Blend=std::max(0.,Blend-Dt/StandSeconds);
            return;
        }
        const double ToChair=(1.-Blend)*SitSeconds;
        if(Dt<ToChair){
            Blend+=Dt/SitSeconds;
            return;
        }
        Blend=1;
        if(!Served())Dish=Vegetables?Broth::Garden:Broth::Onion;
        Elapsed=std::min(Duration,Elapsed+(Dt-ToChair));
    }
};
}
