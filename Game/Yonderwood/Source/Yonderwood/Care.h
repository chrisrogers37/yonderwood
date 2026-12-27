#pragma once
#include <algorithm>

namespace Farm
{
enum class Supply { None, Hay, Blanket };

// The rack refills at dawn. A missed visit never erases familiarity.
struct Care
{
    Supply Holding=Supply::None;
    bool Fed=false, Warm=false, Familiar=false, Welcomed=false;
    double QuietSeconds=0;

    bool Available(Supply Item)const
    {
        return (Item==Supply::Hay&&!Fed)||(Item==Supply::Blanket&&!Warm);
    }
    void Take(Supply Item)
    {
        if(Available(Item))Holding=Holding==Item?Supply::None:Item;
    }
    void Leave(){Holding=Supply::None;}
    Supply Offer()
    {
        Supply Gift=Holding;
        Leave();
        if(!Available(Gift))return Supply::None;
        if(Gift==Supply::Hay)Fed=true;
        else Warm=true;
        return Gift;
    }
    void Dawn()
    {
        Familiar|=Warm;
        Welcomed=Fed=Warm=false;
        QuietSeconds=Relaxed=Cheek=0;
        Leave();
    }
    bool Visit()
    {
        if(!Familiar||Welcomed)return false;
        Welcomed=true;
        return true;
    }

    // Sample the active outing clock, which stops for menus and map previews.
    // Each uninterrupted pause together gets one slow turn, even on a revisit.
    void KeepCompany(double Time,double Distance,bool Still)
    {
        const double Dt=Time-LastSample;
        if(Dt<=0)return;
        LastSample=Time;
        QuietSeconds=Still&&Distance<230.&&Holding==Supply::None?QuietSeconds+Dt:0.;
        const double Settle=std::clamp((QuietSeconds-1.25)/1.25,0.,1.);
        const double Turn=Familiar&&!Warm?
            std::clamp(std::min((QuietSeconds-2.25)/.75,5.5-QuietSeconds),0.,1.):0.;
        // A step or a stroke interrupts the wait immediately. Let her head
        // ease back over the same interval that a stroke takes to reach her.
        Relaxed=std::max(Settle,Relaxed-Dt/.32);
        Cheek=std::max(Turn,Cheek-Dt/.32);
    }
    double AtEase()const{return Relaxed;}
    double OfferCheek()const{return Cheek;}
private:
    double LastSample=0,Relaxed=0,Cheek=0;
};
}
