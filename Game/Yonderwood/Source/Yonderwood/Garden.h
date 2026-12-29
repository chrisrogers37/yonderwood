#pragma once
#include <cmath>

namespace Farm
{
enum class Crop { Dry, Wet, Ripe, Bare };
enum class Tending { NeedsWater, Watered, AlreadyWet, Picked, Sown };

// Session state only. A day boundary belongs to the interval (old, new].
// Neither real-time pauses nor preview lighting advance this clock.
struct Garden
{
    static constexpr int Rows=8, Columns=7, Capacity=2, Morning=7;
    static constexpr int FullCan=Capacity*Columns;
    Crop Beds[Rows]{};
    int Produce[3]{};
    int LastHarvest=-1;
    int Recipe=0, FirstIngredient=-1;
    int Pours=0, Bunches=0, Shared=0, Watered=0, Sown=0;

private:
    int Units=0, Sections[Rows]{};
    void Share(int Type,int Count)
    {
        if(FirstIngredient<0)FirstIngredient=Type;
        Recipe|=1<<Type;
        Produce[Type]-=Count;
        Bunches-=Count;
        Shared+=Count;
    }

public:
    int WaterLeft()const { return Units; }
    int WetCount(int Row)const { return Sections[Row]; }
    bool Fill()
    {
        if(Units==FullCan)return false;
        Units=FullCan;
        Pours=Capacity;
        return true;
    }
    double Level()const { return double(Units)/FullCan; }
    bool WetNext(int Row)
    {
        if(!Units || Beds[Row]!=Crop::Dry)return false;
        --Units;
        Pours=(Units+Columns-1)/Columns;
        if(++Sections[Row]==Columns){
            Beds[Row]=Crop::Wet;
            ++Watered;
        }
        return true;
    }
    static double NextHour(double Now, int Hour)
    {
        return 24.*(std::floor((Now-Hour)/24.)+1)+Hour;
    }
    void Advance(double From,double To)
    {
        if(To<NextHour(From,Morning))return;
        for(auto& Bed:Beds)if(Bed==Crop::Wet)Bed=Crop::Ripe;
    }
    Tending Use(int Row)
    {
        auto& Bed=Beds[Row];
        switch(Bed)
        {
        case Crop::Dry:
            if(Units<Columns-WetCount(Row))return Tending::NeedsWater;
            for(int Section=WetCount(Row);Section<Columns;++Section)WetNext(Row);
            return Tending::Watered;
        case Crop::Wet:
            return Tending::AlreadyWet;
        case Crop::Ripe:
            LastHarvest=Row;
            ++Produce[Row%3];
            ++Bunches;
            Sections[Row]=0;
            Bed=Crop::Bare;
            return Tending::Picked;
        case Crop::Bare:
            ++Sown;
            Sections[Row]=0;
            Bed=Crop::Dry;
            return Tending::Sown;
        }
        return Tending::NeedsWater;
    }
    bool AddOne(int Type)
    {
        if(Type<0 || Type>=3 || !Produce[Type])return false;
        Share(Type,1);
        // The in-hand preview uses LastHarvest % 3. Keep the actual row
        // while possible, then point it at a type still in the satchel.
        if(LastHarvest<0 || !Produce[LastHarvest%3]){
            LastHarvest=-1;
            for(int I=0;I<3;++I)if(Produce[I]){LastHarvest=I;break;}
        }
        return true;
    }
    bool AddToSoup()
    {
        if(!Bunches)return false;
        LastHarvest=-1;
        for(int I=0;I<3;++I)if(Produce[I])Share(I,Produce[I]);
        return true;
    }
};
}
