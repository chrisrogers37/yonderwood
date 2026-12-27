#pragma once

namespace Farm
{
// One packet per outing. Only a successful addition to the soup counts.
struct FamilyMemory
{
    void RememberHarvest()
    {
        if(State==Stage::Unshared)State=Stage::Overnight;
    }
    void Dawn()
    {
        if(Pending())State=Stage::Board;
    }
    bool Pending()const{return State==Stage::Overnight;}
    bool Ready()const{return State==Stage::Board;}
    bool Take()
    {
        if(!Ready())return false;
        State=Stage::Pack;
        return true;
    }
    bool Kept()const{return State==Stage::Pack;}

private:
    enum class Stage { Unshared, Overnight, Board, Pack };
    Stage State=Stage::Unshared;
};
}
