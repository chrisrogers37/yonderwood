#pragma once

namespace Farm
{
// The bush can ripen again while the basket is full. One batch travels
// from the shelf to lunch independently of both.
struct Preserves
{
    bool Ripe()const{return FruitOnBush;}
    bool Holding()const{return FullBasket;}
    bool CanPick()const{return Ripe() && !Holding();}
    bool Pick()
    {
        if(!CanPick())return false;
        FruitOnBush=false;
        FullBasket=true;
        return true;
    }
    bool LeaveFruit()
    {
        if(!Holding() || Batch!=Stage::Empty)return false;
        FullBasket=false;
        Batch=Stage::Overnight;
        return true;
    }
    bool Waiting()const{return Batch==Stage::Overnight;}
    bool Ready()const{return Batch==Stage::Shelf;}
    bool TakeJar()
    {
        if(!Ready())return false;
        Batch=Stage::Pack;
        return true;
    }
    bool Packed()const{return Batch==Stage::Pack;}
    bool EatJam()
    {
        if(!Packed())return false;
        Batch=Stage::Eating;
        return true;
    }
    bool OnBread()const{return Packed() || Batch==Stage::Eating;}
    void FinishMeal()
    {
        if(Batch==Stage::Eating)Batch=Stage::Empty;
    }
    void Dawn()
    {
        FruitOnBush=true;
        FinishMeal();
        if(Waiting())Batch=Stage::Shelf;
    }

private:
    enum class Stage { Empty, Overnight, Shelf, Pack, Eating };
    Stage Batch=Stage::Empty;
    bool FruitOnBush=true;
    bool FullBasket=false;
};
}
