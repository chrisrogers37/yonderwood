#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Valley.h"
#include "Footfall.h"
#include "RiverCrossings.h"
#include "Footing.h"
#include "Garden.h"
#include "GardenDawn.h"
#include "DawnSchedule.h"
#include "OutingClock.h"
#include "HandAction.h"
#include "Care.h"
#include "BucketMotion.h"
#include "PailPlacement.h"
#include "LoftMotion.h"
#include "HomesteadSound.h"
#include "SheepPress.h"
#include "SheepFollow.h"
#include "SheepStroke.h"
#include "Lunch.h"
#include "Supper.h"
#include "FamilyMemory.h"
#include "CookingAction.h"
#include "Preserves.h"
#include "Errand.h"
#include "MillVisit.h"
#include "CottageObjects.h"
#include "FarmObjects.h"
#include "ObjectOffer.h"
#include "PailOffer.h"
#include "RoadObjects.h"
#include "PassingVisit.h"
#include "Satchel.h"

class FJsonObject;

namespace Farm
{
inline bool IsCottageObject(Aim Item)
{
    return Item==Aim::Lantern||Item==Aim::Workbox||Item==Aim::Lavender||Item==Aim::Bench;
}
enum class Stitch {Mending,Glance,Finish,SetDown,Rise,Walk,Blocked,Sit,Seated};

struct Controls
{
    TMap<FString,TArray<FKey>> Keys;
    float Walk=328,Run=452,Sprint=630,Rate=12,Drain=.14,Recovery=.2,Fill=1.65,Pick=.52;
    float Sensitivity=.13,Volume=.76,Interval=1.5,Music=.54;
    int Preview=-1, Assist=1, JumpHour=18;
    bool Invert=false,Stamina=true,HUD=true,ShowEnergy=true,Prompt=true,Highlight=true,Road=true,Map=false;
    void Read(const FJsonObject& Data);
};

struct Life
{
    static constexpr double StandingEyeHeight=171.;
    double Hour=16.7,Time=0,Jump=0,VZ=0,Stance=StandingEyeHeight,Breath=1,StaminaFade=0,Travel=0;
    double Contact=0,TargetTime=1,Lift=0,Inspect=0,CanDip=0,CanWater=0,Reach=0;
    HandAction Gesture;
    double HarvestEndedAt=-1.;
    FVector HandTarget=FVector::ZeroVector,HandView=FVector::ForwardVector;
    Garden Plot;
    Distant::DawnSchedule Dawns{Hour};
    Distant::WorldSum WorldDelta;
    double PresentationStep=0.;
    bool RefreshBeds=true;
    uint64 GardenUpdates=0,BakerUpdates=0;
    // Ingredient selection pauses time. Only confirmation changes the pot.
    bool KitchenOpen=false;
    int KitchenPick=0;
    CookingAction Cooking;
    double HearthLean=0,HearthStartHeight=StandingEyeHeight;
    Care Ewe;
    TSet<int> ClosedShutters;
    LoftMotion Loft;
    HomesteadSound Foley;
    Footing::State Feet;
    Footfall StepsTaken;
    River::Traversal Stream;
    void SetFooting(Point P,bool LoftFloor=false)
    {
        const Footing::XY At{P.X,P.Y};
        Feet=Footing::Spawn(At,LoftFloor?Footing::Support{344.,-1,1}:Valley::Ground(At));
        Feet.Time=Time;
        StepsTaken={};
        Stream={};
        Jump=VZ=Travel=0.;
        Foley.StepEnd=0.;
    }
    double ShutterStart=-10.;
    int ShutterIndex=-1;
    BucketMotion Bucket;
    PailPlacement Pails;
    double WoolTakenAt=-1.,WoolReturnedAt=-1.;
    bool WoolReturnFlip=false;
    double WoolSide=1.;
    int PailHome=-1;
    bool PailReversed=false;
    bool TroughFull[2]={false,false};
    bool PailFull()const{return PailHome>=0&&Pails.Full[PailHome];}
    Lunch Meal;
    Supper Dinner;
    FamilyMemory Memory;
    Preserves Jam;
    Errand Trip;
    HerbBundle Herbs;
    Pocket Selected=Pocket::None;
    Pocket Preview=Pocket::None;
    bool PackOpen=false;
    PackList Contents()const;
    bool Showing(Pocket Item)const{return Inspect>0&&(Preview==Pocket::None||Preview==Item);}
    int InspectedCrop()const
    {
        if(Inspect<=0||Plot.Bunches==0)return -1;
        return Preview==Pocket::None?Plot.LastHarvest%3:HarvestType(Preview);
    }
    MillVisit Mill;
    CottageObjects Home;
    FarmObjects Yard;
    bool NearBell=false, NearBellBlocked=false;
    RoadObjects Road;
    Aim Choice=Aim::None;
    double AskedAt=0,SpeechTime=0;
    FString Speaker,Words;
    double SeatYaw=0,SeatPitch=0;
    double ParcelLift=0,UnwrappedAt=0;
    double Tuck=0,Chew=0,Welcome=0,Rest=0,Gait=0,GrazeBlend=1.;
    int Row=-1;
    // Row under the pointer can change independently of the active sweep.
    int PourRow=-1,PourStart=0,PourColumn=0;
    double Pour=0;
    double PourPosition()const
    {
        // Lead-in and settling leave a 0.72 second sweep between them.
        const double T=FMath::Clamp((1.2-Pour-.24)/.72,0.,1.);
        return PourStart+T*(Garden::Columns-1-PourStart);
    }
    double ClockRate(double Normal)const
    {
        return Distant::WorldRate(Normal,Choice!=Aim::None||SpeechTime>0);
    }
    void AdvanceTo(double HourTo)
    {
        WorldDelta={};
        SetWorldHour(HourTo);
    }
    void AdvanceBy(double WorldHours)
    {
        if(WorldHours>0.)SetWorldHour(WorldDelta.Add(Hour,WorldHours));
    }
    void SetWorldHour(double HourTo)
    {
        // One recipient owns the original homestead and its once-per-day resets.
        const bool Advanced=Dawns.AdvanceTo(HourTo,[this](Distant::DawnEvent Event){
            Distant::ApplyGardenDawn(Plot,Event.DueSecond);
            RefreshBeds=true;
            SheepInput.Cancel();
            Roam.Dawn();
            StrokeLeft=0;
            Ewe.Dawn();
            WoolReturnedAt=-1.;
            WoolReturnFlip=false;
            Foley={};
            TroughFull[0]=TroughFull[1]=false;
            Bucket={};
            Pails={};
            PailHome=-1;
            Meal.Dawn();
            Jam.Dawn();
            Trip.Dawn();
            Memory.Dawn();
            ParcelLift=0;
            Tuck=Chew=Welcome=Petting=0;
            Hint.Reset();
            // Let the camera return to the player's stance on resume.
            HintTime=Touch=Pour=0;
            Cooking.Cancel();
            Gesture={};
            HarvestEndedAt=-1.;
            Doing=Aim::None;
            MouseFill=false;
            Contact=Lift=CanDip=Reach=0;
            PourRow=-1;
            CanWater=Plot.Level();
        });
        if(Advanced)Hour=HourTo;
    }
    double DoorAngle=0,Greeting=0,Petting=0,Touch=0,HintTime=0;
    bool DoorOpen=false,MouseFill=false;
    int Greetings=0,Pats=0,Plants=0,DoorUses=0;
    FString Hint,ShutterHint;
    int ShutterStarts=0;
    const FString& CurrentHint() const {return ShutterHint.IsEmpty()?Hint:ShutterHint;}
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
    SheepPress SheepInput;
    PastureRoam Roam;
    double StrokeLeft=0.;
    bool Withdrawing=false;
    FVector StrokePatch=FVector::ZeroVector;
    FVector StrokeNormal=FVector::UpVector;
    double StrokeTravel=0.,WoolOffset=0.;
    bool CanAskSheep()const
    {
        return !Inside&&!AtGate&&(Pet==Sheep::Following||Pet==Sheep::Staying||Pet==Sheep::Roaming)&&
            Ewe.Holding==Supply::None&&!Gesture.Busy()&&Doing==Aim::None&&Pour<=0&&
            !Meal.InHands()&&Find(1)<0;
    }
    Stitch WomanState=Stitch::Mending;
    Aim Looking=Aim::None,Doing=Aim::None;
    bool HatchClickOnly=false;
    FVector Target=FVector::ZeroVector;
    int Find(int Where)const{return Bowls[0]==Where?0:(Bowls[1]==Where?1:-1);}
    // A target can remain in view during a reach or cooldown. Both the input
    // handler and HUD ask about that same target, without consuming the action.
    ObjectOffer Offer()const
    {
        const bool Busy=Touch>0 || Gesture.Busy() || Doing!=Aim::None || Pour>0 ||
            Choice!=Aim::None || Jump>0 || Inspect>0 ||
            Ewe.Holding!=Supply::None || Meal.InHands() || Find(1)>=0;
        // A second tap on the source queues a return after the lift. It must
        // never transfer the pail to a different support in mid-reach.
        const bool ReturnHere=(Looking==Aim::Pail&&Row==PailHome)||
            (Looking==Aim::PailRest&&PailHome>=0&&Pails.At[PailHome].Yard==PailPlacement::Well);
        const bool LiftingHere=ReturnHere&&Bucket.Kind==BucketMotion::Action::Lift;
        const auto Pail=DecidePailOffer(Looking,Row,PailHome,PailFull(),
            Looking==Aim::Trough&&Row>=0&&Row<2&&TroughFull[Row],Pails.Occupant(PailHome),
            Busy||Lift>0||CanDip>0||Bucket.ReturnQueued||(Bucket.Active(Time)&&!LiftingHere));
        if(Pail.Managed)return Pail;
        if(Looking==Aim::Bell && NearBell){
            const bool ready=!NearBellBlocked && !Busy && PailHome<0 && Yard.Gesture>=.9;
            return {true,ready,ready?"Ring the yard bell":""};
        }
        return DecideOffer(Looking,Home,Yard,Moving,Crouched,Busy||PailHome>=0);
    }
    double SongIn=22,SongTime=0;
    int Songs=0;
};
}
