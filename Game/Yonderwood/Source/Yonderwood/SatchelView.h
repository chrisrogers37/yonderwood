#pragma once
#include "CoreMinimal.h"

class AHUD;
namespace Farm
{
struct PackList;
void DrawSatchel(AHUD& HUD,float Scale,float X0,float Y0,const PackList& List,int Selected,
                 const FString& UseKey,const FString& CloseKey,int SeedType);
// Coordinates in the centered 1280 x 720 HUD. -1 miss, -2 close, -3 inspect.
int SatchelHit(double X,double Y,int Count);
}
