#include "NearbyTrial.h"
#include "Evening.h"
#include "Clay.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include <limits>

// The rehearsal owns its meshes and voices. Ordinary outings never allocate one.
struct FNearbyTrial
{
    using Mesh=TWeakObjectPtr<UProceduralMeshComponent>;
    struct Rig
    {
        Mesh Body, Cord, Clapper, Frame;
        TWeakObjectPtr<UAudioComponent> Voice;
        int Strikes=0, Plays=0;
        void Release()
        {
            if(Voice.IsValid()){Voice->Stop();Voice->DestroyComponent();}
            for(auto part:{Clapper,Cord,Body,Frame})if(part.IsValid())part->DestroyComponent();
        }
    };
    Farm::Nearby::Trial Scene;
    Farm::Nearby::Hit Focus;
    std::string Reaching;
    Rig Rigs[2];
    Mesh Ground;
    int Comparisons=0, Differences=0;
};

namespace
{
using namespace Farm;
V NearVector(Places::Vec p){return {p.X,p.Y,p.Z};}
Places::Vec NearPoint(V p){return {p.X,p.Y,p.Z};}

void MountNearBell(AWalker& w,FNearbyTrial& test,int i)
{
    auto& rig=test.Rigs[i];
    const auto pose=test.Scene.Sockets[i].Pose;
    auto at=[&](double x,double y,double z){return NearVector(pose.World({x,y,z}));};
    auto copy=[&](FName name,USceneComponent* parent,FVector offset){
        auto* source=CastChecked<UProceduralMeshComponent>(w.Parts.FindChecked(name).Get());
        auto* part=NewObject<UProceduralMeshComponent>(w.Land->GetOwner());
        part->SetupAttachment(parent);
        part->SetRelativeLocation(offset);
        part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        part->SetCanEverAffectNavigation(false);
        part->SetMaterial(0,source->GetMaterial(0));
        part->SetProcMeshSection(0,*source->GetProcMeshSection(0));
        part->RegisterComponent();
        return part;
    };
    rig.Body=copy(TEXT("YardBell"),w.Land,at(0,30,92));
    rig.Body->SetRelativeRotation(FRotator(0,pose.Yaw,0));
    rig.Cord=copy(TEXT("BellCord"),rig.Body.Get(),{0,-30,0});
    rig.Clapper=copy(TEXT("BellClapper"),rig.Body.Get(),{0,0,-9});
    const FRotator yaw(0,pose.Yaw,0);
    const auto oak=Dye(0x74452c),iron=Dye(0x433a35);
    Clay wood;
    wood.Joinery=true;
    wood.Box(NearVector(test.Scene.Post(i).Origin),NearVector(test.Scene.PostHalf)*2,oak,yaw);
    wood.Box(at(31,30,105),{82,14,10},oak,yaw);
    wood.Rod(at(53,30,51),at(24,30,102),4,4,oak);
    wood.Rod(at(54,30,92),at(0,30,92),3.4,2.8,iron,12);
    for(double z:{-109.,-91.,87.})wood.Box(at(54,30,z),{17,17,4},iron,yaw);
    wood.Box(at(54,30,112),{21,21,6},Dye(i?0x456888:0x993e27),yaw);
    for(int j=0;j<5;++j)
        wood.Box(at(45,30,25+j*2.6),{2,16,2.4},Dye(i?0x356477:0xaa5138),yaw);
    rig.Frame=wood.Mount(w.Land->GetOwner(),w.Grain,w.Land);
    if(w.CottageVoice){
        auto* voice=NewObject<UAudioComponent>(&w);
        voice->bAutoActivate=false;
        voice->bAllowSpatialization=true;
        voice->SetupAttachment(rig.Body.Get());
        voice->RegisterComponent();
        rig.Voice=voice;
    }
}

void MountNearGround(AWalker& w,FNearbyTrial& test)
{
    Clay mesh;
    for(const auto& patch:test.Scene.Floors){
        auto at=[&](double x,double y){
            return NearVector(patch.Pose.World({x,y,patch.Z+patch.SlopeX*x+patch.SlopeY*y}));
        };
        const bool boards=patch.Material==1;
        const auto b=patch.Local;
        const int nx=boards?21:12,ny=boards?1:10;
        FRandomStream variation(794+patch.Region);
        for(int i=0;i<nx;++i)for(int j=0;j<ny;++j){
            auto p=[&](int x,int y){
                return at(FMath::Lerp(b.MinX,b.MaxX,double(x)/nx),FMath::Lerp(b.MinY,b.MaxY,double(y)/ny));
            };
            const auto color=boards?0x976f4e:patch.Material==2?0x958770:patch.WaterZ?0xb7a072:0x829052;
            mesh.Quad(p(i,j),p(i+1,j),p(i+1,j+1),p(i,j+1),Dye(color,variation.FRandRange(.86f,1.12f)));
        }
        const V corners[]={at(b.MinX,b.MinY),at(b.MaxX,b.MinY),at(b.MaxX,b.MaxY),at(b.MinX,b.MaxY)};
        for(int edge=0;edge<4;++edge){
            const V a=corners[edge],c=corners[(edge+1)%4],drop(0,0,boards?10:72);
            mesh.Quad(a,a-drop,c-drop,c,Dye(boards?0x643f29:0x817157));
        }
        if(boards){
            for(double x:{260.,440.,630.})for(double y:{442.,518.}){
                const V p=at(x,y);
                mesh.Rod(p-V(0,0,130),p-V(0,0,1),7,6,Dye(0x674127));
            }
        }
    }
    test.Ground=mesh.Mount(w.Land->GetOwner(),w.Lit,w.Land);
}

// Measure the highest rendered triangle at the foot independently of Patch::Sample.
// Mesh collision is disabled. Reject risers and the underside of the pier.
double VisibleFloor(const FNearbyTrial& test,FVector foot)
{
    double best=-1.e8;
    if(!test.Ground.IsValid())return best;
    const auto* section=test.Ground->GetProcMeshSection(0);
    if(!section)return best;
    const auto transform=test.Ground->GetComponentTransform();
    auto vertex=[&](int j){
        return transform.TransformPosition(section->ProcVertexBuffer[section->ProcIndexBuffer[j]].Position);
    };
    for(int i=0;i+2<section->ProcIndexBuffer.Num();i+=3){
        const V a=vertex(i),u=vertex(i+1)-a,v=vertex(i+2)-a,d=foot-a;
        const double det=u.X*v.Y-v.X*u.Y;
        if(FMath::Abs(det)<1.e-6)continue;
        const double x=(d.X*v.Y-d.Y*v.X)/det,y=(u.X*d.Y-u.Y*d.X)/det;
        if(x>=-1.e-6 && y>=-1.e-6 && x+y<=1.000001)
            best=FMath::Max(best,a.Z+x*u.Z+y*v.Z);
    }
    return best;
}

void CompareNearWalls(const Valley& valley,FNearbyTrial& test)
{
    FRandomStream random(31179);
    for(int j=0;j<2048;++j){
        Point p(random.FRandRange(-15535.f,7935.f),random.FRandRange(-11935.f,11935.f));
        if(j<valley.Walls.Num())p=valley.Walls[j].Max+Point(18,0);
        for(double r:{18.,26.}){
            bool blocked=false;
            for(const auto& wall:valley.Walls)
                if(wall.ComputeSquaredDistanceToPoint(p)<r*r){blocked=true;break;}
            ++test.Comparisons;
            if(valley.WallIndex.Blocked(p.X,p.Y,r)!=blocked)++test.Differences;
        }
    }
}
}

void AWalker::ClearNearby()
{
    if(!NearScene)return;
    for(auto& rig:NearScene->Rigs)rig.Release();
    if(NearScene->Ground.IsValid())NearScene->Ground->DestroyComponent();
    NearScene.Reset();
}

void AWalker::ConfigureNearby(const FString& command)
{
    if(TestDir.IsEmpty())return;
    if(command==TEXT("start") && !NearScene){
        auto test=MakeShared<FNearbyTrial>();
        // A removable island in the lake, 46 cm above the existing water.
        const Farm::Places::Frame frame{{3020,7690,116},0};
        if(!test->Scene.Start(frame))return;
        NearScene=test;
        MountNearGround(*this,*test);
        for(int i=0;i<2;++i)MountNearBell(*this,*test,i);
        CompareNearWalls(Map,*test);
        Position=NearVector(frame.World({500,0,0}));
        const Farm::Footing::XY at{Position.X,Position.Y};
        Day.Feet=Farm::Footing::Spawn(at,NearbyFloor(at));
        Day.Feet.Time=Day.Time;
        Day.Inside=false;
    }else if(command==TEXT("remove") && NearScene && NearScene->Scene.Remove(0)){
        auto& test=*NearScene;
        if(test.Reaching==test.Scene.Ids[0]){
            Day.Touch=0;
            test.Reaching.clear();
        }
        test.Focus={};
        test.Rigs[0].Release();
    }
}

Farm::Footing::Support AWalker::NearbyFloor(Farm::Footing::XY point) const
{
    auto floor=NearScene->Scene.World.Ground(point.X,point.Y);
    return floor?floor->Floor:Farm::Footing::Support{std::numeric_limits<double>::quiet_NaN(),-1,0};
}

double AWalker::NearbyDepth(Farm::Point point) const
{
    auto floor=NearScene->Scene.World.Ground(point.X,point.Y);
    return floor?floor->Depth:1000.;
}

bool AWalker::NearbyStep(Farm::Point from,Farm::Point to) const
{
    return NearbyDepth(to)<=39 && NearScene->Scene.World.Clear({from.X,from.Y},{to.X,to.Y},26.);
}

void AWalker::AimNearby(FVector head,FVector view,FVector pointer,bool click)
{
    auto& test=*NearScene;
    test.Focus=test.Scene.World.Pick({NearPoint(head),NearPoint(view),NearPoint(pointer),click});
    if(!test.Focus || Day.Jump>0 || Day.Inspect>0){test.Focus={};return;}
    Day.Looking=Farm::Aim::Bell;
    Day.Target=NearVector(test.Focus.Spot);
    Day.NearBellBlocked=!test.Scene.World.Ready(test.Focus,Day.Yard);
}

bool AWalker::PullNearby()
{
    auto& test=*NearScene;
    if(!test.Scene.World.Ring(test.Focus,Day.Yard))return false;
    test.Reaching=test.Focus.Id;
    Day.NearBellBlocked=true;
    return true;
}

void AWalker::AdvanceNearby(double dt)
{
    auto& test=*NearScene;
    auto& world=test.Scene.World;
    const auto strike=world.Advance(dt);
    for(int i=0;i<2;++i){
        auto& rig=test.Rigs[i];
        if(!rig.Body.IsValid())continue;
        const auto& id=test.Scene.Ids[i];
        const auto roll=world.Instances().Motion(id);
        rig.Body->SetRelativeRotation(FRotator(0,test.Scene.Sockets[i].Pose.Yaw,roll.Swing));
        rig.Cord->SetRelativeRotation(FRotator(0,0,roll.Cord));
        rig.Clapper->SetRelativeRotation(FRotator(0,0,roll.Clapper));
        if(id==strike){
            ++rig.Strikes;
            if(rig.Voice.IsValid() && PlayNearStrike(rig.Voice.Get()))++rig.Plays;
        }
    }
}

void AWalker::UpdateNearVoices(float dt)
{
    for(int i=0;i<2;++i){
        auto& voice=NearScene->Rigs[i].Voice;
        if(!voice.IsValid())continue;
        const double age=NearScene->Scene.World.Instances().Age(NearScene->Scene.Ids[i]);
        if(age>=2.8 || Prefs.Volume<=0)voice->Stop();
        else{voice->SetVolumeMultiplier(Prefs.Volume);voice->SetPaused(dt==0);}
    }
}

void AWalker::RecordNearby(FJsonObject& state) const
{
    state.SetBoolField(TEXT("near_active"),NearScene.IsValid());
    if(!NearScene)return;
    const auto& test=*NearScene;
    const auto floor=NearbyFloor({Position.X,Position.Y});
    state.SetNumberField(TEXT("near_comparisons"),test.Comparisons);
    state.SetNumberField(TEXT("near_differences"),test.Differences);
    state.SetNumberField(TEXT("near_gap"),FMath::Abs(Position.Z-VisibleFloor(test,Position)));
    state.SetNumberField(TEXT("near_region"),floor.Region);
    state.SetNumberField(TEXT("near_depth"),NearbyDepth(Farm::XY(Position)));
    state.SetStringField(TEXT("near_focus"),UTF8_TO_TCHAR(test.Focus.Id.c_str()));
    for(int i=0;i<2;++i){
        const auto& rig=test.Rigs[i];
        const FString prefix=i?TEXT("near_away_"):TEXT("near_home_");
        state.SetNumberField(prefix+TEXT("age"),test.Scene.World.Instances().Age(test.Scene.Ids[i]));
        state.SetNumberField(prefix+TEXT("strikes"),rig.Strikes);
        state.SetNumberField(prefix+TEXT("plays"),rig.Plays);
        state.SetBoolField(prefix+TEXT("sounding"),rig.Voice.IsValid() && rig.Voice->IsPlaying());
        state.SetNumberField(prefix+TEXT("roll"),rig.Body.IsValid()?rig.Body->GetRelativeRotation().Roll:0.);
    }
}
