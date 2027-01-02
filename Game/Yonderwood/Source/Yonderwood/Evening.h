#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Life.h"
#include "Valley.h"
#include "Garden.h"
#include "FarmObjects.h"
#include "PassingVisit.h"
#include "Arms.h"
#include "BakerBehavior.h"
#include "ResidentWork.h"
#include "ResidentVisit.h"
#include "SoftCarry.h"
#include "BlanketFold.h"
#include "CarryResponse.h"
#include "Footing.h"
#include "GardenMeshes.h"
#include "GardenSelection.h"
#include "LivingCanopy.h"
#include <string_view>
#include "WeatherEndpoint.h"
#include "ValleyWeather.h"
#include "StormResponse.h"
#include "StormSound.h"
#include "WindowWind.h"
#include "Evening.generated.h"

class FJsonObject;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;
struct FInputKeyEventArgs;
struct FPortableTrial;
struct FPlaceTrial;
struct FNearbyTrial;
struct FSettlementTrial;
enum class ERoadEvent { Frame, Moved, Press, Release, Shot };
namespace Farm
{
namespace PlaceAudio { struct Playback; }
struct Clay;
double WoolClearance(UProceduralMeshComponent* Part,const FVector& Pad,const FVector& Up,
    const TArray<FVector>* Rest=nullptr);
FVector BlanketSurface(double U,double Angle);
struct BakerFrame;
struct EttaFrame;
struct FergusFrame;
struct PotterFrame;
}
UCLASS()
class AEvening : public AGameModeBase
{
    GENERATED_BODY()
public:
    AEvening();
};

UCLASS()
class AHands : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    void PointerMode(bool InMenu);
    void ClearPointer();
    bool Click=false, Drag=false, InOverlay=false, ScriptLook=false, LostWindow=false;
    bool SheepPointer=false;
    double DragLength=0;
    FVector2D DownAt=FVector2D(-1,-1), UpAt=FVector2D(-1,-1);
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    virtual void FlushPressedKeys() override;
    TSet<FKey> Held, Pressed;
    FVector2D Delta = FVector2D::ZeroVector;
    bool Down(FKey K) const { return Held.Contains(K); }
    bool Tap(FKey K) const { return Pressed.Contains(K); }
};

UCLASS()
class AFarmHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};

UCLASS()
class AWalker : public APawn
{
    GENERATED_BODY()
public:
    AWalker();
    std::string_view ClimatePlace() const;
    double ForecastHour() const;
    void RefreshForecast();
    Farm::Weather::Endpoint OutingWeather;
    bool HasCrossingWeather() const;
    const Farm::Climate::Region& ForecastRegion() const;
    const Farm::Weather::Sample& Forecast() const;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    void Play(float Dt,AHands* Hands);
    void SetUp();
    void ResetEvening();
    void BeginLadder(bool Up);
    void FollowLadder();
    void ShowHouseHands();
    FVector LadderOrigin=FVector::ZeroVector;
    double LadderHeading=0.,LadderTilt=0.,LadderStance=0.;
    void Landscape();
    void StockFarm();
    void Cottage();
    Farm::LivingCanopy CanopyDetail;
    void Grove();
    void Lakeside();
    void LayTable();
    void BuildCooking();
    void ShowCooking();
    void CookingSound();
    void KitchenInput(AHands* Hands);
    void OfferHarvest();
    void AddIngredient(int Pick);
    void ShowSupper();
    void SeatPlayer(AHands* Hands,float Dt);
    void PrepareShelf();
    void ShowShelf();
    static FVector PantrySpot(){return {162,-2984,126};}
    void PrepareLunch();
    void ShowLunch(double Bob);
    bool LunchAction(AHands* Hands,bool Activate);
    static FVector WindowParcel(){return {-380,-3243,123};}
    static FVector WindowSeeds(){return WindowParcel()+FVector(5,33,-6);}
    void Pasture();
    void DressPaddock();
    void PoseSheep(float Dt);
    void StrokeSheep(double Dt);
    void BendToSheep();
    void InterruptStroke();
    void PressWool(FName Piece,const FTransform& Palm);
    void ReleaseWool(double Weight=0.);
    FName BrushedPiece=NAME_None;
    TArray<FVector> WoolRest,WoolPressed,WoolRecovery;
    Farm::HandPose WithdrawingHand;
    FVector SheepLean=FVector::ZeroVector;
    double SheepPitch=0.;
    double StrokeStartTilt=0.;
    TArray<Farm::Point> FlowerBanks;
    bool BeyondBanks=false;
    int Butterflies=0,Fireflies=0;
    void Woodland();
    void KilnHouse();
    void Village();
    void Riverside();
    void ShowRiver();
    double RiverLevel=0;
    void Watermill();
    void PrepareMillWheel();
    void ShowMillWheel();
    void PrepareFergus();
    void BuildFergus(const FVector& Yard);
    void UpdateFergus(Farm::Point P,float Dt);
    void TalkToFergus();
    Farm::FergusFrame FergusCues() const;
    void ShowFergus(const Farm::FergusFrame& Frame);
    static FVector FergusSpot();
    void PreparePotter();
    void BuildPotter(const FVector& Yard);
    void UpdatePotter(Farm::Point P);
    Farm::ResidentVisit PotterAttention;
    void AdvancePotterAttention(double Dt);
    Farm::PotterFrame PotterCues() const;
    void ShowPotter(const Farm::PotterFrame& Frame);
    void PrepareErrand();
    void ShowErrand();
    bool InspectGift() const;
    void VisitLine(const TCHAR* Speaker,const FString& Words);
    void Talk(Farm::Aim Target);
    bool AnswerVisit(AHands* Hands,bool Press);
    static FVector CrockSpot(){return {-514,-3103,117};}
    // Anchor the kiln, character, collision, pottery and dialogue to the same yard.
    static FVector PotterYard();
    static FVector PotterSpot(){return PotterYard()+FVector(0,0,113);}
    void Flutter(float Light);
    void Barn();
    void PlantGarden();
    void BindGarden(FGardenMeshes&& Meshes);
    void SelectHarvestStem(int Type);
    UPROPERTY(Transient) FGardenMeshes GardenView;
    Farm::GardenSelection RootSelection;
    int HarvestTypeIndex=0;
    void BuildGardenPour();
    void ShowGardenPour(double TiltAmount);
    bool LakeInReach() const;
    void BendToLake();
    void BendToRow();
    void BendToHousehold();
    void ShowBucketMotion(bool Available);
    void ShowCanMotion(bool ShowCan,double Bobbing);
    void AdvanceHands(double Dt,const FVector& Head,const FVector& View);
    void ShowHousehold(double Bobbing);
    void ShowHarvest(double Bobbing);
    void FinishHarvest(int Row);
    void BuildGardenLife();
    void ShowGardenLife();
    void AdvanceGardenPour(double Dt);
    void ShowGarden();
    void ShowBasket(bool Visible,double Bob);
    void TendRow();
    FString GardenPrompt() const;
    Farm::Crop Displayed[Farm::Garden::Rows]{};
    int DisplayedWet[Farm::Garden::Rows]{};
    bool GardenReady=false;
    void WaitUntil(int Hour);
    void Horizon(float Light,const Farm::ValleySkyLight::Lighting& Illumination);
    Farm::Climate::Environment WeatherChannels() const;
    void InvalidateWeather();
    double RainExposure() const;
    void MakeRain();
    void ShowRain();
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> RainMesh;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> RainTint;
    TArray<FVector> RainPoints;
    TArray<FVector2D> RainUV;
    FVector RainEye=FVector::ZeroVector;
    double RainMotion=-1,RainAmount=0,LastSkyMs=0,LastRainMs=0;
    int32 RainNear=0,RainFar=0,RainClipped=0,SkyRefreshes=0;
    float RainLight=0,SkyLight=0,SkyVeil=0;
    Farm::Climate::Environment ValleyConditions{};
    Farm::ValleySkyLight::Cache SkyCache;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Sky;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Stars;
    UPROPERTY() TObjectPtr<class UProceduralMeshComponent> StreamLines;
    void CastAndProps();
    Farm::HandPose Poses[2];
    double CanPoseTime=-1.;
    Farm::BlanketFold FoldMotion;
    double FoldProjection=1.;
    Farm::CarryResponse CarryLag;
    Farm::SoftCarry::Cloth LastFoldBend{};
    TArray<FVector> FoldPoints,FoldNormals;
    Farm::ArmMotion ArmMotionState[2];
    UPROPERTY() TArray<TObjectPtr<class UProceduralMeshComponent>> ArmMeshes;
    void MakeArms();
    void PlaceArms();
    void Present(float Dt);
    void Weather();
    void Headwaters(FRandomStream& G);
    void ShowHeadwaters();
    void WaterMist();
    void ShowWaterMist();
    void ShowValleyBreeze();
    Farm::Storm::Response Storm;
    void ShowStormLinen();
    void ShowStormRipples(const Farm::BreezeResponse::Wind& Air,double Precipitation);
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> StormRipples;
    TArray<FVector> StormVertices;
    FVector StormRippleEye=FVector::ZeroVector, StormRippleDirection=FVector::ZeroVector;
    double StormRippleTime=-1., StormRippleRain=0.;
    FVector2D StormRippleBend=FVector2D::ZeroVector;
    int32 StormImpacts=0, StormSheltered=0, StormSections=0;
    uint64 StormSurfaceWrites=0;

    Farm::WindowWind::Mix UpdateWeatherSound(bool Paused);
    void UpdateRainSound(bool Paused,double Aperture,double DistanceCm);
    void StopRainSound();
    void ObserveStorm(FJsonObject& State) const;
    UPROPERTY() TObjectPtr<class UAudioComponent> RainVoice;
    Farm::Storm::RainLevels RainLevels;
    Farm::Storm::RainPCM RainTexture;
    int32 RainStarts=0, RainStops=0;
    TArray<FLinearColor> SkyFrom,SkyTo,SkyBlend;
    double SkySample=-100;
    void UpdateAudio(float Dt);
    void SetupAudio();
    void PreparePlaceAudio();
    void UpdatePlaceAudio(float Dt, double shoreline, const TArray<uint8>& river);
    void ObservePlaceAudio(FJsonObject& state) const;
    void Interact(AHands* H,float Dt,bool Press,bool Held);
    void Doorway();
    void HomeDetails();
    void ShowLantern();
    void ShowLavender();
    void PrepareWorkbox();
    void ShowWorkbox();
    void GardenBench();
    void GardenSpinner();
    void ShowSpinner();
    void ShowBell();
    void BridgeStones();
    void ShowStones();
    void PaddockBadge();
    void ShowBadge();
    void OakHollow();
    void ShowHollow();
    void HerbBorder();
    void ChamomileClearing();
    void ShowChamomile();
    static FVector MarigoldSpot(){return Farm::Valley::At({-1010,-5910},44);}
    static FVector YarrowSpot(){return Farm::Valley::At({-710,-6340},53);}
    static FVector ChamomileSpot(){return Farm::Valley::At({-1360,-5510},47);}
    void HerbWorkshop();
    static FVector HerbBenchSpot();
    void PrepareHerbBunch();
    void ShowHerbBunch(double Bob);
    bool SatchelInput(AHands* Hands);
    void MouseLog();
    void ShowMouseLog();
    void RoadChimes();
    void ShowChimes();
    void FruitScales();
    void ShowScales();
    void ShowWell();
    void ReedBoat();
    void ShowBoat();
    void MarketCart();
    void WaysideDetails();
    void PrepareBaker(const FVector& Spot);
    void ShowBaker(const Farm::BakerFrame& Frame);
    void PrepareKingfisher();
    void ShowKingfisher();
    void ForestLife();
    void ForestLight(float Light);
    void DressTrunk(Farm::Clay& Wood,Farm::Clay& LeavesMesh,Farm::Point Base,double Height,bool Deciduous);
    void ShowForestLife(float Dt);
    void BankLife();
    void ShowBankLife();
    void ShowChimneys();
    void MarketBreeze();
    void ShowMarketBreeze();
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> MarketFlags;
    UPROPERTY() TArray<TObjectPtr<USceneComponent>> MarketLeaves;
    void StreetLife(float Dt);
    Farm::BakerBehavior BakerState;
    Farm::Distant::ResidentAbsence BakerAway;
    Farm::PassingVisit PoolVisit;
    double BirdFlight=-1,FlockAge=-1;
    static FVector BakerSpot(){return {-13128,300,-408};}
    static FVector PerchSpot(){return {-13756,3820,-544};}
    static FVector MouseSpot(){return Farm::Valley::At({-8400,-882},78);}
    static FVector ChimeSpot(){return Farm::Valley::At({-10460,300},134);}
    static FVector ScaleSpot(){return {-12755,-1222,-444};}
    static FVector WellSpot(){return {-13751,-74,-438};}
    static FVector BoatSpot();
    static FVector SpinnerSpot(){return Farm::Valley::At({-700,-2720},133);}
    static FVector BellSpot(){return Farm::Valley::At({942,-1210})+FVector(-389,219,142);}
    static FVector StoneSpot(){return Farm::Valley::At({-5019,-882},99);}
    static FVector BadgeSpot(){return Farm::Valley::At({-665,-75},142);}
    static FVector HollowSpot(){return Farm::Valley::At({-3460,-5380})+FVector(0,86,79);}
    void RestOutside(AHands* Hands,float Dt);
    static FVector LanternSpot(){return {-511,-2880,191};}
    static FVector WorkboxSpot(){return {-286,-3351,107};}
    static FVector LavenderSpot(){return {211,-3186,204};}
    static FVector BenchSpot(){return Farm::Valley::At({-872,-3360},48);}
    void CottageSound(Farm::Aim Item);
    void PrepareEtta();
    void DressGran();
    void GreetEtta();
    void AdvanceEtta(float Dt);
    Farm::EttaFrame EttaCues() const;
    void ShowEtta(const Farm::EttaFrame& Frame,float Dt,bool Paused);
    void UpdateDoor(float Dt);
    double DoorGap(Farm::Point P,double Open)const;
    bool ClearsDoor(Farm::Point From,Farm::Point To,double Open)const;
    void MovePlayer(float Dt,AHands* H);
    void Company(float Dt);
    void AdvanceSheep(float Dt);
    void AskSheep();
    void Options(AHands* H);
    void Rehearse(AHands* Hands);
    void RecordSession() const;
    TSharedRef<FJsonObject> Snapshot() const;
    bool Action(AHands* H,const TCHAR* Bind,bool Tap=false) const;
    FString SupperCaption()const;
    FString Binding(const TCHAR* Bind)const;
    UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
    UPROPERTY() TObjectPtr<UMaterialInterface> Earth;
    UPROPERTY() TObjectPtr<UMaterialInterface> Glow;
    UPROPERTY() TObjectPtr<UMaterialInterface> Leaves;
    UPROPERTY() TObjectPtr<USceneComponent> Land;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Lit;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Wind;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Grain;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Flow;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Pool;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Handwork;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> Sun;
    UPROPERTY() TObjectPtr<class UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Fire;
    UPROPERTY() TMap<FName,TObjectPtr<USceneComponent>> Parts;
    UPROPERTY() TArray<TObjectPtr<class UAudioComponent>> Sounds;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> PlaceComponents;
    TSharedPtr<Farm::PlaceAudio::Playback> LocalSound;
    UPROPERTY() TObjectPtr<class UAudioComponent> CottageVoice;
    UPROPERTY() TObjectPtr<class UAudioComponent> HomesteadVoice;
    float CottageVoiceLeft=0;
    bool CookingVoice=false;
    float MarketGain=0,ForestGain=0;
    UPROPERTY() TArray<TObjectPtr<class USoundWaveProcedural>> Waves;
    TArray<TArray<uint8>> Samples;
    TArray<int32> Cursors;
    Farm::Controls Prefs,Defaults;
    Farm::Valley Map;
    Farm::Life Day;
    float StartHour=0,LastLog=0,Angle=0;
    int Menu=-1;
    bool Sketch=false,BindingKey=false;
    TArray<FString> OptionsList() const;
    TSharedPtr<FPlaceTrial> PlaceTrial;
    TSharedPtr<FNearbyTrial> NearScene;
    void ClearNearby();
    void ConfigureNearby(const FString& Command);
    Farm::Footing::Support NearbyFloor(Farm::Footing::XY At) const;
    double NearbyDepth(Farm::Point At) const;
    bool NearbyStep(Farm::Point From,Farm::Point To) const;
    void AimNearby(FVector Head,FVector View,FVector Pointer,bool Click);
    bool PullNearby();
    void AdvanceNearby(double Dt);
    bool PlayNearStrike(class UAudioComponent* Voice);
    void UpdateNearVoices(float Dt);
    void RecordNearby(FJsonObject& State) const;
    TSharedPtr<FSettlementTrial> RoadTrial;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    void ResetSettlement();
    void SettlementCommand(const TArray<FString>& Words,double Now);
    void SettlementInput(ERoadEvent Event,double Now);
    bool ClearSettlement(Farm::Point From,Farm::Point To) const;
    void StepSettlement(Farm::Point From,Farm::Point To);
    bool AimSettlement(FVector Head,FVector View,FVector Pointer,bool Click,bool Activate);
    bool PullSettlement();
    void AdvanceSettlement(double Dt);
    void PoseSettlement();
    void RecordSettlement(FJsonObject& State) const;
    FString Version,TestDir;
    TSharedPtr<FPortableTrial> PortableTrial;
    FVector SurveyEye=FVector::ZeroVector;
    TArray<FString> Commands;
    TArray<float> FrameMs;
    double LastPlayMs=0,LastPresentMs=0;
    double Wait=0,Elapsed=0,LastFrame=0,Walked=0;
    int32 NextCommand=0, Blocked=0;
    double Stalled=0,BestDistance=1.e10;
    bool WaitingForFrame=false;
    FString RestoredShot;
    FVector Position=FVector(-500,-2984,0);
    double Heading=180,Tilt=-7,PostY=0;
};
