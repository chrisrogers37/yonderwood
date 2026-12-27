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
    Crop Beds[Rows]{};
    int LastHarvest=-1;
    int Pours=0, Bunches=0, Shared=0, Watered=0, Sown=0;

    bool Fill()
    {
        if(Pours==Capacity)return false;
        Pours=Capacity;
        return true;
    }
    double Level()const { return double(Pours)/Capacity; }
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
            if(!Pours)return Tending::NeedsWater;
            --Pours;
            ++Watered;
            Bed=Crop::Wet;
            return Tending::Watered;
        case Crop::Wet:
            return Tending::AlreadyWet;
        case Crop::Ripe:
            LastHarvest=Row;
            ++Bunches;
            Bed=Crop::Bare;
            return Tending::Picked;
        case Crop::Bare:
            ++Sown;
            Bed=Crop::Dry;
            return Tending::Sown;
        }
        return Tending::NeedsWater;
    }
    bool AddToSoup()
    {
        if(!Bunches)return false;
        LastHarvest=-1;
        Shared+=Bunches;
        Bunches=0;
        return true;
    }
};
}
