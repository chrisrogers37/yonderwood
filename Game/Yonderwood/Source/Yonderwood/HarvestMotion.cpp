#include "HarvestMotion.h"
#include "Evening.h"
#include "Clay.h"
#include "GardenMeshes.h"
#include "ProceduralMeshComponent.h"
#include "Camera/CameraComponent.h"

using namespace Farm;

void AWalker::BendToRow()
{
    // Frame the selected plant even at the far end of reach. Keep the
    // player's aim and feet intact and derive each frame from the clock.
    const auto& Pull=Day.Gesture;
    const V Center=Harvest::Center(Pull.Index,Pull.Destination);
    const double Bend=Ease(0.,.32,Pull.Age)*(1.-Ease(.54,Pull.Duration(),Pull.Age));
    const FRotator Low(-34,Heading,0);
    const V GripPoint=Center+V(0,0,Harvest::Radius(Pull.Index)+Harvest::Neck);
    const V Near=GripPoint-Low.RotateVector({69,4,-3});
    Eye->SetWorldLocationAndRotation(FMath::Lerp(Position+V(0,0,Day.Stance),Near,Bend),
        FRotator(FMath::Lerp(Tilt,Low.Pitch,Bend),Heading,0));
}

void AWalker::ShowHarvest(double Bobbing)
{
    const auto& Pull=Day.Gesture;
    const double T=Pull.Age;
    const bool Active=Pull.Kind==Handling::Harvest;
    // The gesture loses its row on interruption, before the last stem is hidden.
    auto* Stem=GardenView.Crops[HarvestTypeIndex].Stem.Get();
    if(!Active&&!Stem->IsVisible())return;
    const int Type=Active?Pull.Index%3:-1;
    const V Base=Active?Harvest::Center(Pull.Index,Pull.Destination):V::ZeroVector;
    for(int I=0;I<3;++I){
        const bool Held=Type==I&&T<.94;
        GardenView.Crops[I].Bulb->SetVisibility(Held);
        GardenView.Crops[I].Stem->SetVisibility(Held);
    }
    for(int I=0;I<9;++I){
        auto* Soil=GardenView.Crumbs[I].Get();
        const double Age=T-Pull.Contact()-.053-.009*I;
        const double Z=3.+(66.+7.*(I%3))*Age-490.*Age*Age;
        const bool Falling=Active&&Age>=0&&Z>0.;
        Soil->SetVisibility(Falling);
        if(Falling){
            const V Dir=FRotator(0,I*137.51,0).Vector();
            const V Ground=Base-V(0,0,.48*Harvest::Radius(Type));
            Soil->SetWorldLocation(Ground+Dir*(4.+Age*(40.+I*2))+V(0,0,Z));
        }
    }
    if(!Active)return;

    const auto& View=Eye->GetComponentTransform();
    const double Reach=Ease(.02,.29,T),Curl=Ease(.22,.35,T)*(1.-Ease(.805,.935,T));
    const double Yield=Ease(.27,Pull.Contact(),T)*(1.-Ease(.47,.62,T));
    const double Lift=Ease(Pull.Contact(),.67,T),Place=Ease(.64,.9,T);
    // Keep the palm on the stems until the fingers are nearly open.
    const double LetGo=Ease(.91,Pull.Duration(),T);
    const V Basket(58,-19,-14.+Bobbing-30.*(1.-Ease(.53,.8,T)));
    if(T>.53){
        ShowBasket(true,Bobbing);
        GardenView.Basket->SetRelativeLocation(Basket);
        GardenView.Crops[Type].Picked->SetVisibility(T>=.91);
        Poses[0]={Grip::Basket,Basket+V(-5.3,-10.2,-.26),FRotator(0,6.,0)};
    }

    // The crown stays buried as the stems give. The first movement out
    // of the soil is vertical, before the wrist sweeps left to the trug.
    const double R=Harvest::Radius(Type);
    const V Rising=Base+V(0,0,15.*Ease(Pull.Contact(),.56,T));
    const V Raised=FMath::Lerp(View.InverseTransformPosition(Rising),V(58,8,-5),Lift);
    const V Center=FMath::Lerp(Raised,Basket+V(0,0,6),Place)+V(0,0,6.*FMath::Sin(UE_PI*Place));
    const FQuat WorldTilt=FRotator(0,Heading,0).Quaternion()*FRotator(24.*Yield,0,-10.*Yield).Quaternion();
    const FQuat Upright=View.GetRotation().Inverse()*WorldTilt;
    const FQuat Axis=FQuat::Slerp(Upright,FRotator(12.-27.*Place,0,9.*Place).Quaternion(),Lift);
    const double Scale=1.-.54*Ease(.7,.91,T);
    const V Crown=Center+FQuat::Slerp(View.GetRotation().Inverse(),Axis,Lift).GetAxisZ()*(Scale*R);
    const double StemScale=1.-.65*Ease(.91,.94,T);
    const V Pinch=Crown+Axis.GetAxisZ()*(StemScale*Harvest::Neck);
    auto* Bulb=GardenView.Crops[Type].Bulb.Get();
    Bulb->SetWorldLocationAndRotation(View.TransformPosition(Center),
        FQuat::Slerp(FQuat::Identity,View.GetRotation()*Axis,Lift));
    Bulb->SetWorldScale3D(V(Scale));
    Stem->SetWorldLocationAndRotation(View.TransformPosition(Pinch),
        View.GetRotation()*Axis*FRotator(0,Harvest::Yaw(Pull.Destination)-Heading,0).Quaternion());
    // Keep the full grip diameter until the fingers have let go.
    Stem->SetWorldScale3D(V(StemScale));

    const FRotator Wrist=(Axis*FRotator(0,-22.-20.*Place,0).Quaternion()).Rotator();
    const V Palm=Pinch-Wrist.RotateVector(StirAnchor);
    const V Start(31,29,-32),End(34,25,-36);
    Poses[1]={Grip::Stalk,FMath::Lerp(FMath::Lerp(Start,Palm,Reach),End,LetGo),Wrist,Curl,Yield};
}
