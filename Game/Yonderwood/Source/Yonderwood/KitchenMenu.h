#pragma once
#include "CoreMinimal.h"

class AHUD;
namespace Farm
{
struct Garden;
void DrawKitchenMenu(AHUD& HUD,float Scale,float X0,float Y0,const Garden& Plot,int Selected,
                     const FString& UseKey,const FString& CloseKey);
// Centered 1280 x 720 HUD. 0..2 are fixed crop slots, 3 adds all, -2 closes, -1 misses.
int KitchenHit(double X,double Y);
}
