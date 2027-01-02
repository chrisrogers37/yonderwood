#include "Evening.h"
#include "ClimateFile.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "Misc/App.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInterface.h"
#include "Dom/JsonObject.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

AEvening::AEvening()
{
    DefaultPawnClass=AWalker::StaticClass();
    PlayerControllerClass=AHands::StaticClass();
    HUDClass=AFarmHUD::StaticClass();
}
void AHands::BeginPlay()
{
    Super::BeginPlay();
    if(!IsLocalController())return;
#if PLATFORM_MAC && !WITH_EDITOR
    // The display can stop pacing the renderer. Bound live frames without
    // changing the simulation clock, fixed-step walks or saved settings.
    if(GEngine && !FApp::UseFixedTimeStep())
    {
        constexpr float CeilingHz=120.f;
        const float Limit=GEngine->GetMaxFPS();
        if(Limit<=0.f || Limit>CeilingHz)GEngine->SetMaxFPS(CeilingHz);
        UE_LOG(LogTemp,Display,TEXT("Mac live frame limit %.2f Hz (startup %.2f)"),GEngine->GetMaxFPS(),Limit);
    }
#endif
    PointerMode(false);
    if(FSlateApplication::IsInitialized() && !FParse::Param(FCommandLine::Get(),TEXT("Rehearsal")))
    {
        FSlateApplication::Get().OnApplicationActivationStateChanged().AddWeakLambda(this,[this](bool Active){
            if(!Active){LostWindow=true; FlushPressedKeys();}
        });
    }
}
void AHands::ClearPointer()
{
    Click=false; Drag=false; DragLength=0;
    Held.Remove(EKeys::LeftMouseButton);
    Delta=FVector2D::ZeroVector;
}
void AHands::PointerMode(bool InMenu)
{
    InOverlay=InMenu;
    ClearPointer();
    SetShowMouseCursor(true);
    // Slate returns the pointer to macOS on mouse-up. Never request a
    // permanent lock, including when resuming or switching applications.
    FInputModeGameAndUI Mode;
    Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
    Mode.SetHideCursorDuringCapture(!InMenu);
    SetInputMode(Mode);
}
bool AHands::InputKey(const FInputKeyEventArgs& Args)
{
    static const bool Testing=FParse::Param(FCommandLine::Get(),TEXT("Rehearsal"));
    if(Testing && !Args.IsSimulatedInput())return false;
    if(!Testing && Args.Event==IE_Axis && (GetWorld()->TimeSeconds<.35 || FMath::Abs(Args.AmountDepressed)>245))return false;
    if(Args.Event==IE_Pressed||Args.Event==IE_DoubleClick)
    {
        Held.Add(Args.Key); Pressed.Add(Args.Key);
        if(Args.Key==EKeys::LeftMouseButton)
        {
            SheepPointer=false; Drag=false; DragLength=0;
            float X,Y;
            if(!Testing)DownAt=GetMousePosition(X,Y)?FVector2D(X,Y):FVector2D(-1,-1);
            UpAt=DownAt;
        }
    }
    if(Args.Event==IE_Released && Args.Key==EKeys::LeftMouseButton)
    {
        Click=Down(EKeys::LeftMouseButton)&&!Drag;
        if(Click&&InOverlay&&!Testing){
            float X,Y;
            UpAt=GetMousePosition(X,Y)?FVector2D(X,Y):FVector2D(-1,-1);
        }
        Drag=false;
    }
    if(Args.Event==IE_Released)Held.Remove(Args.Key);
    if(Args.Event==IE_Axis && (Args.Key==EKeys::MouseX||Args.Key==EKeys::MouseY))
    {
        if(!ScriptLook)
        {
            if(InOverlay||!Down(EKeys::LeftMouseButton))return false;
            DragLength+=FMath::Abs(Args.AmountDepressed);
            if(DragLength<4)return false;
            Drag=true;
        }
        if(Args.Key==EKeys::MouseX)Delta.X+=Args.AmountDepressed;
        else Delta.Y+=Args.AmountDepressed;
    }
    return Super::InputKey(Args);
}
AWalker::AWalker()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eye->SetupAttachment(GetRootComponent());
    Eye->SetFieldOfView(88);
    Eye->bConstrainAspectRatio=false;
    Eye->PostProcessSettings.bOverride_AutoExposureMethod=true;
    Eye->PostProcessSettings.AutoExposureMethod=AEM_Manual;
    Eye->PostProcessSettings.bOverride_AutoExposureApplyPhysicalCameraExposure=true;
    Eye->PostProcessSettings.AutoExposureApplyPhysicalCameraExposure=false;
    Eye->PostProcessSettings.bOverride_AutoExposureBias=true;
    Eye->PostProcessSettings.AutoExposureBias=0;
}
void AWalker::BeginPlay()
{
    Super::BeginPlay();
    Farm::Climate::PackagedCatalog();
    const FString Tuning=FPaths::ProjectContentDir()/TEXT("Tuning/farm.json");
    FString Source;
    TSharedPtr<FJsonObject> Data;
    if(!FFileHelper::LoadFileToString(Source,*Tuning) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source),Data))
        UE_LOG(LogTemp,Fatal,TEXT("Missing farm data at %s"),*Tuning);
    Version=Data->GetStringField(TEXT("build"));
    PostY=Data->GetNumberField(TEXT("propY"));
    Map.Read(*Data);
    Defaults.Read(*Data);
    Prefs=Defaults;
    StartHour=Data->GetNumberField(TEXT("startHour"));
    Earth=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Earth.M_Earth"));
    Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Light.M_Light"));
    Leaves=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Leaves.M_Leaves"));
    if(!Earth||!Glow||!Leaves)UE_LOG(LogTemp,Fatal,TEXT("Farm materials missing"));
    auto* World=GetWorld();
    AActor* Anchor=World->SpawnActor<AActor>();
    Land=NewObject<USceneComponent>(Anchor);
    Anchor->SetRootComponent(Land); Land->RegisterComponent();
    if(FParse::Value(FCommandLine::Get(),TEXT("YWTest="),TestDir))
    {
        if(!FFileHelper::LoadFileToStringArray(Commands,*(TestDir/TEXT("walk.txt"))))
        {
            UE_LOG(LogTemp,Error,TEXT("The rehearsal script was unavailable"));
            FPlatformMisc::RequestExit(false);
        }
        Wait=0.5;
    }
    UE_LOG(LogTemp,Display,TEXT("YONDERWOOD %s / %s"),*Version,*World->GetMapName());
    SetUp();
    SetActorLocation(Position);
    Eye->SetRelativeLocation(FVector(0,0,Day.Stance));
    Eye->SetWorldRotation(FRotator(Tilt,Heading,0));
    ShowRain();
    if(TestDir.IsEmpty())RecordSession();
}
void AWalker::Tick(float Delta)
{
    Super::Tick(Delta);
    auto* Hands=Cast<AHands>(GetController());
    if(!Hands)return;
    if(!TestDir.IsEmpty())Rehearse(Hands);
    const double PlayStart=TestDir.IsEmpty()?0.:FPlatformTime::Seconds();
    const float Dt=FMath::Min(Delta,0.08f);
    Elapsed+=Dt;
    Wait-=Dt;
    Day.PresentationStep=0.;
    if(Hands->LostWindow){
        Hands->LostWindow=false;
        Sketch=false; BindingKey=false; Day.PackOpen=Day.KitchenOpen=false;
        if(Menu<0)Menu=0;
    }else Play(Dt,Hands);
    const bool Overlay=Menu>=0||Sketch||Day.PackOpen||Day.KitchenOpen;
    if(Overlay)Day.SheepInput.Cancel();
    if(Hands->InOverlay!=Overlay)Hands->PointerMode(Overlay);
    SetActorLocation(Position);
    Eye->SetWorldRotation(FRotator(Tilt,Heading,0));
    if(Day.Gesture.Kind==Farm::Handling::Harvest)BendToRow();
    else if(Day.Gesture.Bowl()||Day.Gesture.Kind==Farm::Handling::Latch)BendToHousehold();
    else if(Day.CanDip>0)BendToLake();
    else if(Day.StrokeLeft>0)BendToSheep();
    else if(Day.HearthLean>0.){
        // From a crouch the eye is level with the lip. Rise on the knees
        // and look down into the pot. Leave stance, aim and feet alone.
        const FVector ToPot=FVector(-6.,-3272.,124.)-Position-FVector(0.,0.,Day.Stance);
        const double Range=ToPot.Size2D();
        const double Weight=Farm::Ease(0.,1.,Day.HearthLean);
        const double Low=FMath::Clamp((Farm::Life::StandingEyeHeight-Day.Stance)/65.,0.,1.);
        // Bring the shoulder forward with the hand on longer reaches.
        // The lower sight line needs a little more room over the lip.
        const double WorkingRange=FMath::Lerp(98.,80.,Low);
        const double Lean=FMath::Clamp(Range-WorkingRange,0.,82.);
        // Kneeling at the right jamb puts the head in the path of the
        // returning handle. Lean toward the open centre, keeping the
        // same distance to the pot and the same point under the reticle.
        const double Side=FMath::RadiansToDegrees(FMath::Atan2(-ToPot.X,-ToPot.Y));
        const double TurnIn=FMath::Clamp(Side-28.,0.,26.)*Low*Weight;
        const FVector Toward=ToPot.GetSafeNormal2D();
        const FVector Offset=Toward*Range-Toward.RotateAngleAxis(TurnIn,FVector::UpVector)*(Range-Lean*Weight)
            +FVector(0.,0.,48.*Low*Weight);
        Eye->SetRelativeLocation(FVector(0.,0.,Day.Stance)+Offset);
        // Preserve the player's original sight line if they stand up or
        // kneel partway through. Release the pitch and lean together.
        const FVector Initial=ToPot+FVector(0.,0.,Day.Stance-Day.HearthStartHeight);
        const double Reference=FMath::Lerp(ToPot.Rotation().Pitch,Initial.Rotation().Pitch,Weight);
        const double Correction=(ToPot-Offset).Rotation().Pitch-Reference;
        Eye->SetWorldRotation(FRotator(FMath::Clamp(Tilt+Correction,-86.,86.),Heading+TurnIn,0.));
    }
    const double DrawStart=TestDir.IsEmpty()?0.:FPlatformTime::Seconds();
    Present(Day.PresentationStep);
    if(!TestDir.IsEmpty()){
        // The test-only overhead view leaves the pawn and all input on foot.
        if(SurveyEye.Z>0.)
            Eye->SetWorldLocationAndRotation(SurveyEye,FRotator(-90.,-90.,0.));
    }
    // The camera now includes head bob, seated poses, leaning and survey.
    const double RainStart=TestDir.IsEmpty()?0.:FPlatformTime::Seconds();
    ShowRain();
    if(!TestDir.IsEmpty()){
        LastRainMs=1000.*(FPlatformTime::Seconds()-RainStart);
        LastPlayMs=1000.*(DrawStart-PlayStart);
        LastPresentMs=1000.*(FPlatformTime::Seconds()-DrawStart);
    }
    if(TestDir.IsEmpty() && Elapsed>LastLog+10){LastLog=Elapsed; RecordSession();}
    Hands->Click=false;
    Hands->Pressed.Reset();
    Hands->Delta=FVector2D::ZeroVector;
}

void AHands::FlushPressedKeys()
{
    Super::FlushPressedKeys();
    if(!FParse::Param(FCommandLine::Get(),TEXT("Rehearsal")))
    {
        Held.Reset(); Pressed.Reset(); ClearPointer();
    }
}
void AWalker::RecordSession() const
{
    FString Text;
    FJsonSerializer::Serialize(Snapshot(),TJsonWriterFactory<>::Create(&Text));
    FFileHelper::SaveStringToFile(Text,*(FPaths::ProjectSavedDir()/TEXT("LastEvening.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}
