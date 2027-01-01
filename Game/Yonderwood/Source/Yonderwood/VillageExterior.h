#pragma once

#include "Clay.h"
#include "VillagePlans.h"

class UPointLightComponent;

namespace Farm { struct Valley; }

namespace Farm::Village
{
inline V Vector(Places::Vec p) { return {p.X,p.Y,p.Z}; }

// Synchronous construction only. The scene owns the returned components.
// Residents, collisions and the animated wheel outlive any visual replacement.
struct Site
{
    USceneComponent* Land;
    UMaterialInterface* Grain;
    UMaterialInterface* Glow;
    Places::Frame Pose;
    int Seed;
};

struct Mounted
{
    UProceduralMeshComponent* Shell;
    UProceduralMeshComponent* Glass;
    UPointLightComponent* Light;
};

struct Lamp
{
    Places::Vec At;
    uint32 Hue;
    float Radius, Intensity;
};

void Foundation(Clay& mesh, Wall wall, const Places::Frame& pose, Color tint);
Mounted Mount(const Site& site, Clay& shell, Clay& glass, Lamp lamp, const TCHAR* name);
Mounted BuildPottery(const Site& site);
Mounted BuildMill(const Site& site);
void RegisterWheel(Valley& map);
}
