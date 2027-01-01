#include "VillageExterior.h"
#include "Evening.h"
#include "LandscapeGrid.h"
#include "VillageContacts.h"
#include "VillageFoundation.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Farm::Village
{
void Foundation(Clay& mesh, Wall wall, const Places::Frame& pose, Color tint)
{
    const Wall seated=SeatedWall(wall,pose,[](double x,double y){
        return LandscapeGrid::Soil({x,y}).Foot.Z;
    });
    mesh.Box(Vector(seated.Center),Vector(seated.Size),tint);
}

Mounted Mount(const Site& site, Clay& shell, Clay& glass, Lamp lamp, const TCHAR* name)
{
    auto* owner=site.Land->GetOwner();
    const V origin=Vector(site.Pose.Origin);
    const FRotator rotation(0,site.Pose.Yaw,0);
    auto* outer=shell.Mount(owner,site.Grain,site.Land);
    outer->SetRelativeLocationAndRotation(origin,rotation);
    auto* panes=glass.Mount(owner,site.Glow,site.Land,false);
    panes->SetRelativeLocationAndRotation(origin,rotation);
    auto* light=NewObject<UPointLightComponent>(owner);
    light->SetupAttachment(site.Land);
    light->SetRelativeLocation(Vector(site.Pose.World(lamp.At)));
    light->SetLightColor(Dye(lamp.Hue));
    light->SetIntensity(lamp.Intensity);
    light->SetAttenuationRadius(lamp.Radius);
    light->SetCastShadows(false);
    light->RegisterComponent();
    UE_LOG(LogTemp,Display,TEXT("VillageKit %s vertices=%d triangles=%d meshes=2 lights=1"),
           name,shell.Points.Num()+glass.Points.Num(),(shell.Indices.Num()+glass.Indices.Num())/3);
    return {outer,panes,light};
}

template<size_t N>
void Register(Valley& map, const Places::Frame& pose, const std::array<Footprint,N>& blocks)
{
    for(const auto& local:blocks){
        const auto world=WorldBlock(pose,local);
        map.Block({world.Center.X,world.Center.Y},world.Width,world.Depth);
    }
}

void RegisterWheel(Valley& map)
{
    Register(map,MillFrame,WheelBlocks());
}
}

void AWalker::KilnHouse()
{
    Farm::Village::BuildPottery({Land,Grain,Glow,Farm::Village::PotteryFrame,Map.Seed});
    Farm::Village::Register(Map,Farm::Village::PotteryFrame,Farm::Village::PotteryBlocks());
}

void AWalker::Watermill()
{
    Farm::Village::BuildMill({Land,Grain,Glow,Farm::Village::MillFrame,Map.Seed});
    Farm::Village::Register(Map,Farm::Village::MillFrame,Farm::Village::MillBlocks());
}

FVector AWalker::PotterYard()
{
    return Farm::Village::Vector(Farm::Village::PotteryFrame.World(Farm::Village::PotterYard));
}

FVector AWalker::FergusSpot()
{
    return Farm::Village::Vector(Farm::Village::MillFrame.World(Farm::Village::FergusContact));
}
