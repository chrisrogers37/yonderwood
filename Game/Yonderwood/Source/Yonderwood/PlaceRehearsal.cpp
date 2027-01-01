#include "PlaceRehearsal.h"
#include "Evening.h"
#include "Clay.h"
#include "PlaceBehavior.h"
#include "PlaceExamples.h"
#include "PlaceRegistry.h"
#include "Dom/JsonObject.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Crc.h"

struct FPlaceTrial
{
    struct Bell
    {
        std::string Id;
        FVector Contact;
        double Yaw;
        TWeakObjectPtr<UProceduralMeshComponent> Body, Rope, Clapper;
    };
    explicit FPlaceTrial(Farm::FarmObjects& Hand) : Actions(Hand) {}
    Farm::Places::Registry Sites;
    Farm::Places::Behavior Actions;
    TArray<Bell> Bells;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Pieces;
    FString Last;
    int Rings=0;
    bool Linked=false;
};

namespace Farm::Places
{
namespace
{
V VectorOf(Vec P){return {P.X,P.Y,P.Z};}

// Reuse the original casting, pull and clapper without sharing transform or age.
void MountBell(AWalker& W,FPlaceTrial& Trial,const std::string& Id,V Contact,double Yaw)
{
    auto Copy=[&](FName Name,USceneComponent* Parent,V At){
        auto* Source=CastChecked<UProceduralMeshComponent>(W.Parts.FindChecked(Name).Get());
        auto* Part=NewObject<UProceduralMeshComponent>(W.Land->GetOwner());
        Part->SetupAttachment(Parent);
        Part->SetRelativeLocation(At);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetMaterial(0,Source->GetMaterial(0));
        Part->SetProcMeshSection(0,*Source->GetProcMeshSection(0));
        Part->RegisterComponent();
        Trial.Pieces.Add(Part);
        return Part;
    };
    const V Pivot=Contact+FRotator(0,Yaw,0).RotateVector({0,30,92});
    auto* Body=Copy(TEXT("YardBell"),W.Land,Pivot);
    auto* Rope=Copy(TEXT("BellCord"),Body,{0,-30,0});
    auto* Clapper=Copy(TEXT("BellClapper"),Body,{0,0,-9});
    Trial.Bells.Add(FPlaceTrial::Bell{Id,Contact,Yaw,Body,Rope,Clapper});
}

void MountPlace(AWalker& W,FPlaceTrial& Trial,const Place& Area,Clay& Mesh)
{
    // A level strip on the rehearsal lane. Host ground and blockers stay owned by Valley.
    const V Up(0,0,1);
    const Color Oak=Dye(0x75472c), Copper=Dye(0xc99051), Stone=Dye(0x988a77);
    for(const auto& Road:Area.Routes){
        for(std::size_t I=1;I<Road.Points.size();++I){
            const V From=VectorOf(Area.Pose.World(Road.Points[I-1]));
            const V To=VectorOf(Area.Pose.World(Road.Points[I]));
            const V Across=(Up^(To-From)).GetSafeNormal();
            for(double Side:{-1.,1.})
                for(double D=15;D<(To-From).Size();D+=30)
                    Mesh.Box(From+(To-From).GetSafeNormal()*D+Across*(Side*59)+Up*3,
                             {28,8,5},Stone,(To-From).Rotation());
        }
    }
    for(const Instance& Item:Area.Objects){
        const V At=VectorOf(Area.Pose.World(Item.At));
        const double Heading=Area.Pose.Heading(Item.Yaw);
        const FRotator R(0,Heading,0);
        auto Offset=[&](Vec D){return VectorOf(Area.Pose.ObjectPoint(Item.At,Item.Yaw,D));};
        if(Item.Type==Kind::Bell){
            // The cord hangs from a short side arm. Rotate its support with the socket.
            const double Yaw=Heading-180;
            MountBell(W,Trial,Join(Area.Id,Item.Id),At,Yaw);
            Mesh.Box(Offset({-40,-30,-12}),{14,14,220},Oak,R);
            Mesh.Box(Offset({-20,-30,99}),{62,13,12},Oak,R);
            Mesh.Rod(Offset({-40,-30,60}),Offset({-9,-30,95}),4,4,Oak);
            Mesh.Box(Offset({-40,-30,108}),{19,19,7},Copper,R);
            Mesh.Box(Offset({-40,-30,-106}),{22,22,28},Stone,R);
        }else if(Item.Type==Kind::GardenWell || Item.Type==Kind::DecorativeWell){
            for(int Row=0;Row<4;++Row)for(int I=0;I<14;++I){
                const double Arc=(I+.5*(Row%2))*2*UE_PI/14;
                const V Radial(FMath::Cos(Arc),FMath::Sin(Arc),0);
                Mesh.Box(At+Radial*41+Up*(8+14*Row),{16,18,13},
                         Dye((I+Row)%3?0xa99680:0x80776b),Radial.Rotation());
            }
            Mesh.Rod(At+Up*18,At+Up*42,35,35,Dye(0x244044),24);
            for(double Side:{-1.,1.})Mesh.Box(Offset({0,Side*44,90}),{9,9,92},Oak,R);
            Mesh.Rod(Offset({0,-54,124}),Offset({0,54,124}),7,7,Oak,12);
            Mesh.Rod(Offset({0,-6,124}),Offset({0,6,124}),9,9,Copper,12);
            Mesh.Rod(At+Up*42,At+Up*124,1,1,Copper);
        }else if(Item.Type==Kind::Pail){
            Mesh.Rod(At,At+Up*29,13,16,Oak,14);
            for(double Z:{6.,26.})Mesh.Rod(At+Up*Z,At+Up*(Z+3),14+.1*Z,14+.1*Z,Copper,14);
            Mesh.Rod(At+Up*29,At+Up*30,14,14,Dye(0x3a2721),14);
        }
    }
}

void RemovePieces(FPlaceTrial& Trial)
{
    for(int I=Trial.Pieces.Num()-1;I>=0;--I)
        if(auto* Part=Trial.Pieces[I].Get())Part->DestroyComponent();
    Trial.Pieces.Reset();
    Trial.Bells.Reset();
}
}

void ClearTrial(AWalker& W)
{
    if(W.PlaceTrial)RemovePieces(*W.PlaceTrial);
    W.PlaceTrial.Reset();
}

void ConfigureTrial(AWalker& W,const TArray<FString>& Words)
{
    if(W.TestDir.IsEmpty() || Words.Num()<4)return;
    const FString& Mode=Words[1];
    const bool Both=Mode==TEXT("both") || Mode==TEXT("reverse") || Mode==TEXT("move");
    if(!Both && Mode!=TEXT("home") && Mode!=TEXT("neighbor") && Mode!=TEXT("host"))return;
    auto Data=Example(Both || Mode==TEXT("home"),Both || Mode==TEXT("neighbor"),Mode==TEXT("reverse"));
    const Point Origin(FCString::Atod(*Words[2]),FCString::Atod(*Words[3]));
    Anchor(Data,{Origin.X,Origin.Y,Valley::Height(Origin)});
    for(auto& Area:Data.Places){
        if(Mode==TEXT("move") && Words.Num()==5)
            for(auto& Item:Area.Objects)
                if(Join(Area.Id,Item.Id)==TCHAR_TO_UTF8(*Words[4]))Item.At.Y+=48;
    }
    if(!W.PlaceTrial)W.PlaceTrial=MakeShared<FPlaceTrial>(W.Day.Yard);
    auto& Trial=*W.PlaceTrial;
    if(!Trial.Sites.Load(Data) || !Trial.Actions.Bind(Data)){
        UE_LOG(LogTemp,Error,TEXT("Invalid test place: %s"),UTF8_TO_TCHAR(Trial.Sites.Error().c_str()));
        ClearTrial(W);
        return;
    }
    RemovePieces(Trial);
    Trial.Linked=false;
    Clay Mesh;
    for(const auto& Area:Data.Places)MountPlace(W,Trial,Area,Mesh);
    for(const auto& Link:Data.Crossings){
        const auto* Other=Trial.Sites.Across(Link.A);
        Trial.Linked=Other && Trial.Sites.Across(*Other) && Trial.Sites.FindCrossing(Link.Id);
        const auto& Points=Trial.Sites.FindRoute(Join(Link.A.PlaceId,Link.A.RouteId))->Points;
        const auto& Pose=Trial.Sites.FindPlace(Link.A.PlaceId)->Pose;
        const V Seam=VectorOf(Pose.World(Link.A.AtEnd?Points.back():Points.front()));
        Mesh.Rod(Seam,Seam+V(0,0,5),24,24,Dye(0xa07b46),18);
        Mesh.Rod(Seam+V(0,0,5),Seam+V(0,0,6),19,19,Dye(0x416961),18);
    }
    if(!Mesh.Points.IsEmpty())Trial.Pieces.Add(Mesh.Mount(W.Land->GetOwner(),W.Lit,W.Land));
}

bool PlayTrial(AWalker& W,double Dt,bool Press)
{
    auto& Trial=*W.PlaceTrial;
    Trial.Actions.Advance(Dt);
    const V Head=W.Position+V(0,0,W.Day.Stance);
    const V Sight=FRotator(W.Tilt,W.Heading,0).Vector();
    bool Used=false;
    for(auto& Bell:Trial.Bells){
        const V Gap=Bell.Contact-Head;
        const V Front=FRotator(0,Bell.Yaw+180,0).Vector();
        if(Press && !Used && Gap.Size()<155 && (Gap.GetSafeNormal()|Sight)>.96 &&
           (-Gap.GetSafeNormal2D()|Front)>.65){
            Used=true;
            const auto& D=W.Day;
            const bool Busy=D.Touch>0 || D.Inspect>0 || D.Choice!=Aim::None || D.Pour>0 ||
                D.Gesture.Busy() || D.Bucket.Active(D.Time) ||
                D.PailHome>=0 || D.Meal.InHands() || D.Find(1)>=0 ||
                D.Road.Gesture<.9 || D.Doing!=Aim::None || D.Jump>0 || D.Ewe.Holding!=Supply::None;
            if(!Busy && Trial.Actions.Use(Bell.Id)){
                W.Day.TouchPoint=Bell.Contact;
                W.Day.Touch=.85;
                W.CottageSound(Aim::Bell);
                Trial.Last=UTF8_TO_TCHAR(Bell.Id.c_str());
                ++Trial.Rings;
            }
        }
        const double Age=Trial.Actions.BellAge(Bell.Id);
        const double T=FMath::Max(0.,Age-.39);
        const double Stroke=Ease(.18,.39,Age)*(1-Ease(2.3,2.8,Age));
        const double Swing=-28*Stroke*FMath::Exp(-2*T)*FMath::Cos(9*T);
        const double Strike=23*Stroke*FMath::Exp(-3*T)*FMath::Cos(15*T);
        Bell.Body->SetRelativeRotation(FRotator(0,Bell.Yaw,Swing));
        Bell.Rope->SetRelativeRotation(FRotator(0,0,-Swing));
        Bell.Clapper->SetRelativeRotation(FRotator(0,0,Strike));
    }
    return Used;
}

void RecordTrial(const AWalker& W,FJsonObject& State)
{
    State.SetBoolField(TEXT("place_trial"),W.PlaceTrial.IsValid());
    if(!W.PlaceTrial)return;
    const auto& Trial=*W.PlaceTrial;
    State.SetBoolField(TEXT("trial_inspecting"),W.Day.Inspect>0);
    State.SetNumberField(TEXT("places"),Trial.Bells.Num());
    State.SetBoolField(TEXT("linked"),Trial.Linked);
    State.SetStringField(TEXT("last_bell"),Trial.Last);
    State.SetNumberField(TEXT("rings"),Trial.Rings);
    for(const auto& Bell:Trial.Bells){
        const FString Key=UTF8_TO_TCHAR(Bell.Id.c_str());
        State.SetNumberField(Key,Trial.Actions.BellAge(Bell.Id));
        State.SetNumberField(Key+TEXT(".x"),Bell.Contact.X);
        State.SetNumberField(Key+TEXT(".roll"),FMath::Abs(Bell.Body->GetRelativeRotation().Roll));
    }

    // Hash numeric coordinates only, never container allocation or box padding.
    uint32 Walls=0, Trails=0, Access=0;
    for(const auto& Box:W.Map.Walls){
        const double Corners[]={Box.Min.X,Box.Min.Y,Box.Max.X,Box.Max.Y};
        Walls=FCrc::MemCrc32(Corners,sizeof Corners,Walls);
    }
    int Samples=0;
    for(const auto& Road:W.Map.Trails){
        const int Count=Road.Num();
        Trails=FCrc::MemCrc32(&Count,sizeof Count,Trails);
        Trails=FCrc::MemCrc32(Road.GetData(),Count*sizeof(Point),Trails);
        for(int I=1;I<Count;++I){
            const Point Segment=Road[I]-Road[I-1];
            const int Steps=FMath::CeilToInt(Segment.Size()/50.);
            for(int J=0;J<Steps;++J){
                const Point At=Road[I-1]+Segment*(double(J)/Steps);
                const uint8 Clear=W.Map.CanStand(At);
                Access=FCrc::MemCrc32(&Clear,sizeof Clear,Access);
                ++Samples;
            }
        }
    }
    State.SetNumberField(TEXT("original_walls"),W.Map.Walls.Num());
    State.SetNumberField(TEXT("wall_crc"),Walls);
    State.SetNumberField(TEXT("trail_crc"),Trails);
    State.SetNumberField(TEXT("access_crc"),Access);
    State.SetNumberField(TEXT("access_samples"),Samples);
}
}
