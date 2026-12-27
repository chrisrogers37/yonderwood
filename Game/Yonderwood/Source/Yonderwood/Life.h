#pragma once
#include "Dom/JsonObject.h"
#include "Valley.h"
#include "Garden.h"
#include "Care.h"
#include "Lunch.h"
#include "Supper.h"
#include "FamilyMemory.h"
#include "Preserves.h"
#include "Errand.h"
#include "MillVisit.h"
#include "CottageObjects.h"
#include "RoadObjects.h"
#include "PassingVisit.h"
namespace Farm
{
inline bool IsCottageObject(Aim Item)
{
    return Item==Aim::Lantern||Item==Aim::Workbox||Item==Aim::Lavender||Item==Aim::Bench;
}
enum class Sheep {Grazing,Following,Lost,Waiting,Settled};
enum class Stitch {Mending,Glance,Finish,SetDown,Rise,Walk,Blocked,Sit,Seated};

struct Controls
{
    TMap<FString,TArray<FKey>> Keys;
    float Walk=140,Run=328,Sprint=545,Rate=12,Drain=.14,Recovery=.2,Fill=1.65,Pick=.52;
    float Sensitivity=.13,Volume=.76,Interval=1.5,Music=.54;
    int Preview=-1, Assist=1, JumpHour=18;
    bool Invert=false,Stamina=true,HUD=true,ShowEnergy=true,Prompt=true,Highlight=true,Road=true,Map=false;
    void Read(const FJsonObject& Data);
};

struct Life
{
    static constexpr double StandingEyeHeight=171.;
    double Hour=16.7,Time=0,Jump=0,VZ=0,Stance=StandingEyeHeight,Breath=1,StaminaFade=0,Travel=0;
    double Contact=0,TargetTime=1,Lift=0,Inspect=0,CarryAnim=0,CanWater=0,Reach=0;
    Garden Plot;
    Care Ewe;
    Lunch Meal;
    Supper Dinner;
    FamilyMemory Memory;
    Preserves Jam;
    Errand Trip;
    MillVisit Mill;
    CottageObjects Home;
    FarmObjects Yard;
    RoadObjects Road;
    Aim Choice=Aim::None;
    double AskedAt=0,SpeechTime=0;
    FString Speaker,Words;
    double SeatYaw=0,SeatPitch=0;
    double ParcelLift=0,UnwrappedAt=0;
    double Tuck=0,Chew=0,Welcome=0,Rest=0,Gait=0;
    int Row=-1;
    double Pour=0;
    double ClockRate(double Normal)const
    {
        if(Choice==Aim::None&&SpeechTime<=0)return Normal;
        return Normal>0?1.:0.;
    }
    void AdvanceTo(double HourTo)
    {
        if(HourTo>=Garden::NextHour(Hour,Garden::Morning))
        {
            Ewe.Dawn();
            Meal.Dawn();
            Jam.Dawn();
            Trip.Dawn();
            Memory.Dawn();
            ParcelLift=0;
            Tuck=Chew=Welcome=Petting=0;
            Hint.Reset();
            HintTime=Touch=Pour=0;
            CanWater=Plot.Level();
        }
        Plot.Advance(Hour,HourTo);
        Hour=HourTo;
    }
    double DoorAngle=0,Greeting=0,Petting=0,Touch=0,HintTime=0;
    bool DoorOpen=false,MouseFill=false;
    int Greetings=0,Pats=0,Plants=0,DoorUses=0;
    FString Hint;
    FVector TouchPoint=FVector::ZeroVector;
    int Bowls[2]={0,0}; // 0 shelf, 1 hand, 2 near, 3 far
    int Invites=0,Seatings=0,Crossings=0,Harvests=0,Fills=0;
    bool Inside=false,Jog=false,Exhausted=false,Notice=false,Moving=false;
    bool Sprinting=false,Crouched=false,AtGate=false;
    double InvitationAt=0,Acknowledged=-1,SeatedAt=-1,Phase=0,Stride=0,SheepStride=0,SheepHeading=122;
    Point Animal{0,0},Woman{0,0},AimPoint{0,0};
    int Segment=0;
    TArray<Point> Hoofprints;
    Sheep Pet=Sheep::Grazing;
    Stitch WomanState=Stitch::Mending;
    Aim Looking=Aim::None,Doing=Aim::None;
    FVector Target=FVector::ZeroVector;
    int Find(int Where)const{return Bowls[0]==Where?0:(Bowls[1]==Where?1:-1);}
    double SongIn=22,SongTime=0;
    int Songs=0;
};
}
