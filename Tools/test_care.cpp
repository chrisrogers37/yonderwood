#include "../Game/Yonderwood/Source/Yonderwood/Care.h"
#include <cassert>
#include <initializer_list>

static void QuietVisits()
{
    using namespace Farm;
    Care ewe;
    ewe.KeepCompany(4.,230.,true); // just outside
    assert(ewe.QuietSeconds==0);
    ewe.KeepCompany(7.,170.,false); // still approaching
    assert(ewe.QuietSeconds==0 && ewe.AtEase()==0);
    ewe.KeepCompany(8.,170.,true);
    assert(ewe.AtEase()==0);
    ewe.KeepCompany(9.,170.,true);
    assert(ewe.AtEase()>0 && ewe.AtEase()<1);
    ewe.KeepCompany(10.,170.,true);
    assert(ewe.AtEase()==1 && ewe.OfferCheek()==0 && !ewe.Visit());
    ewe.Take(Supply::Blanket);
    ewe.KeepCompany(11.,170.,true);
    assert(ewe.QuietSeconds==0 && ewe.AtEase()==0);
    assert(ewe.Offer()==Supply::Blanket);
    ewe.Dawn();
    for(int i=0;i<10;i++)ewe.Dawn();
    assert(ewe.Familiar && ewe.Visit() && !ewe.Visit());

    // The welcome takes priority. A paused clock cannot advance the gesture.
    ewe.KeepCompany(15.,180.,false);
    ewe.KeepCompany(17.5,180.,true);
    const double partial=ewe.OfferCheek();
    assert(ewe.AtEase()==1 && partial>0 && partial<1);
    for(int i=0;i<200;i++)ewe.KeepCompany(17.5,180.,true);
    assert(ewe.QuietSeconds==2.5 && ewe.OfferCheek()==partial);
    ewe.KeepCompany(18.5,180.,true);
    assert(ewe.OfferCheek()==1);
    ewe.KeepCompany(20.5,180.,true);
    assert(ewe.OfferCheek()==0);
    ewe.KeepCompany(60.,180.,true);
    assert(ewe.AtEase()==1 && ewe.OfferCheek()==0 && !ewe.Visit());

    // Coming back can invite the cheek again without a second daily welcome.
    ewe.KeepCompany(65.,400.,true);
    assert(ewe.QuietSeconds==0 && ewe.AtEase()==0);
    for(int fps:{24,60,120}){
        Care sampled=ewe;
        for(int i=1;i<=6*fps;i++){
            sampled.KeepCompany(65.+double(i)/fps,170.,true);
            if(i==5*fps/2)assert(sampled.OfferCheek()==partial);
            if(i==4*fps)assert(sampled.OfferCheek()==1);
        }
        assert(sampled.AtEase()==1 && sampled.OfferCheek()==0);
    }
    ewe.KeepCompany(68.5,170.,true);
    assert(ewe.AtEase()==1 && ewe.OfferCheek()==1 && !ewe.Visit());
    ewe.KeepCompany(68.6,170.,false); // a stroke interrupts smoothly
    assert(ewe.QuietSeconds==0 && ewe.OfferCheek()>0 && ewe.OfferCheek()<1);
    ewe.KeepCompany(68.9,170.,false);
    assert(ewe.AtEase()==0 && ewe.OfferCheek()==0);
    ewe.Take(Supply::Blanket);
    assert(ewe.Offer()==Supply::Blanket);
    ewe.KeepCompany(72.,170.,true);
    assert(ewe.Warm && ewe.AtEase()==1 && ewe.OfferCheek()==0);
    ewe.Dawn();
    assert(ewe.QuietSeconds==0 && ewe.AtEase()==0 && ewe.Visit());
    ewe.KeepCompany(76.,170.,true);
    assert(ewe.OfferCheek()==1);
    ewe=Care{};
    assert(!ewe.Familiar && ewe.QuietSeconds==0 && ewe.AtEase()==0 && ewe.OfferCheek()==0);
}

int main()
{
    using namespace Farm;
    QuietVisits();
    Care c;
    assert(!c.Visit() && c.Offer()==Supply::None);
    c.Take(Supply::Hay);
    c.Take(Supply::Blanket);
    assert(c.Holding==Supply::Blanket);
    c.Take(Supply::Blanket);
    assert(c.Holding==Supply::None);
    c.Take(Supply::Hay);
    c.Leave();
    assert(!c.Fed && c.Offer()==Supply::None);
    c.Take(Supply::Hay);
    assert(c.Offer()==Supply::Hay && c.Fed && !c.Warm);
    c.Take(Supply::Hay);
    assert(c.Offer()==Supply::None);
    c.Dawn();
    assert(!c.Fed && !c.Visit());
    c.Take(Supply::Blanket);
    assert(c.Offer()==Supply::Blanket && !c.Fed && c.Warm && !c.Visit());
    c.Take(Supply::Hay);
    c.Take(Supply::Blanket);
    assert(c.Holding==Supply::Hay);
    c.Dawn();
    assert(!c.Warm && c.Holding==Supply::None && c.Visit() && !c.Visit());
    c.Dawn();
    c.Dawn();
    assert(c.Visit() && !c.Visit());
    for(int i=0;i<100;++i){
        c.Dawn();
        for(Supply item:{Supply::Blanket,Supply::Hay}){
            c.Take(item);
            assert(c.Offer()==item);
            assert(c.Offer()==Supply::None);
        }
        assert(c.Fed && c.Warm && c.Visit() && !c.Visit());
    }
    c=Care{};
    assert(!c.Warm && !c.Fed && !c.Visit());
}
