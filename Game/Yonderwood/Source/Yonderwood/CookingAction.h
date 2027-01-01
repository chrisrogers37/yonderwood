#pragma once
#include "FamilyMemory.h"
#include "Garden.h"
#include <algorithm>

namespace Farm
{
class CookingAction
{
public:
    static constexpr double AuthoredDuration=2.4;
    static constexpr double Duration=AuthoredDuration;
    static constexpr double StrokeTime(double Seconds)
    {
        return Seconds*(AuthoredDuration/Duration);
    }

    bool Active()const { return Left>0; }
    double Remaining()const { return Left; }
    double Elapsed()const { return Duration-Left; }
    double BrothTurn()const { return Turn; }
    int Mask()const { return Added; }
    int Prior()const { return PreviousRecipe; }

    bool Start(Garden& Plot,FamilyMemory& Memory,int Pick)
    {
        if(Active()||Pick<0||Pick>3)return false;

        // A repeated crop still appears in the spoonful even if the recipe is unchanged.
        const int Before=Plot.Recipe;
        int Ingredients=0;
        for(int Type=0;Type<3;++Type)
            if((Pick==3||Type==Pick)&&Plot.Produce[Type])Ingredients|=1<<Type;
        if(!Ingredients||!(Pick==3?Plot.AddToSoup():Plot.AddOne(Pick)))return false;

        Memory.RememberHarvest(Plot.FirstIngredient);
        PreviousRecipe=Before;
        Added=Ingredients;
        Left=Duration;
        return true;
    }

    void Advance(double Dt)
    {
        if(!Active()||Dt<=0)return;
        // Sample before the step and keep its full contribution on the final frame.
        const double Age=StrokeTime(Elapsed());
        Turn+=2.8*Dt*Ease(1.,1.45,Age)*(1.-Ease(1.65,AuthoredDuration,Age));
        Left=std::max(0.,Left-Dt);
    }

    // The harvest was committed on start. The broth keeps its orientation.
    void Cancel() { Left=0; }

private:
    static double Ease(double A,double B,double Value)
    {
        const double T=std::clamp((Value-A)/(B-A),0.,1.);
        return T*T*(3-2*T);
    }

    double Left=0,Turn=0;
    int Added=0,PreviousRecipe=0;
};
}
