#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"

using namespace Farm;
namespace
{
V BowlRest(const Valley& MapData,int Index,int Where)
{
    return Where==0?V(MapData.Shelf+Point(Index?23.:-23.,-7.),MapData.ShelfZ)
                   :V(MapData.Places[Where-2],MapData.TableZ+1.);
}

// Keep the initial face of the door throughout the press. The door may
// already be swinging away from the player as the fingers uncurl.
FTransform DoorAtReach(const USceneComponent& Door,const HandAction& Act,bool DoorOpen)
{
    const bool StartedOpen=DoorOpen!=Act.Committed;
    return FTransform(FRotator(0,StartedOpen?-98.:0.,0),Door.GetComponentLocation());
}

V HandlePoint(const FTransform& Door,V Feet)
{
    return {Door.InverseTransformPosition(Feet).X>0?15.:-15.,-10.,0.};
}
}

void AWalker::BendToHousehold()
{
    const auto& Act=Day.Gesture;
    const double T=Act.Age;
    const bool Door=Act.Kind==Handling::Latch;
    V Target;
    if(Door){
        const auto Start=DoorAtReach(*Parts.FindChecked(TEXT("FrontDoor")),Act,Day.DoorOpen);
        Target=Start.TransformPosition(V(0,120,135)+HandlePoint(Start,Position));
    }else{
        const bool Taking=Act.Kind==Handling::Take;
        const double Contact=Act.Contact();
        const V Head=Position+V(0,0,Day.Stance);
        Target=BowlRest(Map,Act.Index,Taking?0:Act.Destination)+V(0,0,5);
        const V Delta=Target-Head;
        // Let the shoulders follow the reach. Rise slightly from a crouch
        // to see over the edge. Leave the player's new look free on pickup.
        const double Start=Taking?0.:.05;
        const double Finish=Taking?Contact+.06:Contact;
        const double Bend=Ease(Start,Finish,T)*(1.-Ease(Contact+.06,Act.Duration(),T));
        const FRotator Aim(Tilt,Heading,0);
        const FRotator Turn=(Delta.Rotation()-Day.HandView.Rotation()).GetNormalized();
        const double Focus=1.-Ease(.015,.42,1.-(Aim.Vector()|Day.HandView));
        V Lean=Delta.GetSafeNormal()*FMath::Clamp(Delta.Size()-65.,0.,130.);
        Lean.Z=FMath::Max(Lean.Z,Target.Z+23.-Head.Z);
        const FRotator Correction=((Delta-Lean).Rotation()-Delta.Rotation()).GetNormalized();
        Eye->SetWorldLocationAndRotation(Head+Lean*(Bend*Focus),
            Aim+(Turn*.65+Correction)*(Bend*Focus));
        return;
    }
    // A short lean at the edge of reach. Always derive it from the feet
    // so a paused frame cannot compound the motion or move the player.
    const V Head=Position+V(0,0,Day.Stance);
    const V Delta=Target-Head;
    const double Bend=Ease(0.,.12,T)*(1.-Ease(Act.Contact()+.045,Act.Duration(),T));
    const V Lean=Delta.GetSafeNormal()*FMath::Clamp(Delta.Size()-63.,0.,128.);
    const FRotator Aim(Tilt,Heading,0);
    const FRotator Turn=(Delta.Rotation()-Aim).GetNormalized();
    Eye->SetWorldLocationAndRotation(Head+Lean*Bend,Aim+Turn*(.76*Bend));
}

void AWalker::ShowHousehold(double Bobbing)
{
    const auto& Act=Day.Gesture;
    const auto& Cam=Eye->GetComponentTransform();
    const double T=Act.Age;
    const bool Door=Act.Kind==Handling::Latch;
    const bool Taking=Act.Kind==Handling::Take;
    const double Approach=Door?Ease(0.,.115,T):0.;
    const double Reach=Approach*(1.-Ease(.26,.40,T));
    const double Press=Door?Ease(.13,Act.Contact(),T)*(1.-Ease(.265,.395,T)):0.;
    auto* Lever=Parts.FindChecked(TEXT("DoorLatch")).Get();
    Lever->SetRelativeRotation(FRotator(0,0,-29.*Press));

    for(int I=0;I<2;++I){
        auto* Item=Parts.FindChecked(I?TEXT("Bowl1"):TEXT("Bowl0")).Get();
        const bool Transfer=Act.Bowl()&&Act.Index==I;
        if(!Transfer&&Day.Bowls[I]!=1){
            Item->SetWorldLocationAndRotation(BowlRest(Map,I,Day.Bowls[I]),FRotator::ZeroRotator);
            continue;
        }
        // Run the same handoff in reverse on return. Zero is the instant
        // the rim takes the load, one is a settled two-handed carry.
        const double Contact=Act.Contact();
        const double Phase=!Transfer?1.:Taking?(T-Contact)/(Act.Duration()-Contact):(Contact-T)/Contact;
        const double Empty=Taking?T/Contact:(Act.Duration()-T)/(Act.Duration()-Contact);
        const double Close=Transfer?Ease(.62,1.,Empty):1.;
        // Even a quick turn must pick up the foot first. AdvanceHands
        // already shortens the follow-through when leaving the shelf.
        const double Draw=Ease(.12,.80,Phase);
        const double Up=Ease(0.,.35,Phase);
        const double Under=Ease(.24,.64,Phase);
        const double Share=Ease(.49,.66,Phase);
        const double Settle=Ease(.52,1.,Phase);
        const auto View=Cam.Rotator();
        const FRotator Carry(FMath::Clamp(View.Pitch,-46.,12.),View.Yaw,0);
        V Center=Cam.GetLocation()+Carry.RotateVector({48.-8.*Reach,-3.5-15.*Reach,-16.+.4*Bobbing-5.*Reach});
        Center.Z=FMath::Max(Center.Z,Map.TableZ+11.);
        const double ClearY=Map.Shelf.Y-59.;
        // Shelf extends 95 cm right of its marker and 36 cm toward us.
        // Allow 15 cm around the bowl for its 12.3 cm lip and tilt.
        const double UnderShelf=(1.-Ease(120.,141.,FMath::Abs(Center.X-Map.Shelf.X)))*
            (1.-Ease(Map.ShelfZ+7.,Map.ShelfZ+13.,Center.Z));
        Center.Y=FMath::Lerp(Center.Y,FMath::Min(Center.Y,ClearY),UnderShelf);
        double Yaw=View.Yaw;
        if(Transfer){
            const V Rest=BowlRest(Map,I,Taking?0:Act.Destination);
            const FRotator Toward=(Rest-Cam.GetLocation()).Rotation();
            // While the right hand alone bears the weight, rock the foot
            // clear and draw it toward the chest before changing support.
            Yaw+=FMath::FindDeltaAngleDegrees(View.Yaw,Toward.Yaw)*(1.-Draw);
            const V High=Rest+V(0,0,13.*Up)-FRotator(0,Yaw,0).Vector()*(8.*Ease(.11,.46,Phase));
            const V Hold=Center;
            Center=FMath::Lerp(High,Hold,Draw);
            Center.Z=FMath::Lerp(High.Z,Hold.Z,Settle);
            if(Act.Kind!=Handling::Set){
                // Fade inside the carry margins so both paths agree at Phase 1.
                const double Board=Ease(ClearY,ClearY+8.,Center.Y)*
                    (1.-Ease(110.,120.,FMath::Abs(Center.X-Map.Shelf.X)));
                Center.Z=FMath::Lerp(Center.Z,FMath::Max(Center.Z,Rest.Z+7.*Up),Board);
            }
        }

        // Lift level before tipping the 5.6 cm foot. Level it again
        // before landing on the flat centre of the trencher or shelf.
        const double Tip=Ease(.05,.27,Phase)*(1.-Ease(.29,.64,Phase));
        const double Rock=FMath::Sin(UE_PI*Settle);
        const FRotator Bowl(3.*Tip-1.8*Rock,Yaw-9.*Up+5.*Settle,-8.*Tip+2.*Rock+.65*Bobbing*Settle);
        Item->SetWorldLocationAndRotation(Center,Bowl);
        const FQuat Local=Cam.InverseTransformRotation(Bowl.Quaternion());
        const V Foot=Cam.InverseTransformPosition(Center);

        // Lead with an open, slightly pronated hand. Sweep above the
        // board, then close the thumb over the lip without moving it.
        const double Arrive=Transfer?Ease(.02,.82,Empty):1.;
        const double Open=1.-Close;
        const V GripAt=Foot+Local.RotateVector(RimPalm+V(-2.*Open,4.*Open,2.5*Open));
        const V Arc=Cam.InverseTransformVectorNoScale(V(0,0,48.*Arrive*(1.-Arrive)));
        V Palm=FMath::Lerp(V(24,27,-34),GripAt,Arrive)+Arc;
        if(Arrive<1.){
            // Approach from above even if the first-person view starts
            // below the shelf. Keep the open little finger clear.
            V Hand=Cam.TransformPosition(Palm);
            const double Floor=Center.Z+4.9+3.*Open;
            Hand.Z=FMath::Max(Hand.Z,Floor-65.*(1.-Ease(.0,.34,Arrive)));
            Palm=Cam.InverseTransformPosition(Hand);
        }
        const auto Wrist=Local*FRotator(-7.*Open,-11.*Open,-18.*Open).Quaternion();
        const double Load=-1.+1.95*Up-.75*Share;
        Poses[1]={Grip::Rim,Palm,Wrist.Rotator(),Close,Load};

        // The second hand waits below the frame until there is room
        // under the foot. Slide palm first, then flex up into the weight.
        if(Phase>.24){
            const FQuat Inward=Local*FRotator(0,CradleYaw,0).Quaternion();
            const double Slip=1.-Under;
            const double Back=38.*Slip;
            const V Support=Foot+Local.RotateVector(CradlePalm)+Inward.RotateVector({-Back,0.,-1.3*(1.-Share)});
            const auto Facing=Inward*FRotator(5.*Slip,0,-17.*Slip).Quaternion();
            Poses[0]={Grip::Cradle,Support,Facing.Rotator(),Ease(.42,.65,Phase),-1.+1.8*Share};
        }
    }

    const double Away=Ease(.30,.44,T);
    const double OnLatch=Approach*(1.-Away);
    if(OnLatch<=0.)return;
    const auto Start=DoorAtReach(*Parts.FindChecked(TEXT("FrontDoor")),Act,Day.DoorOpen);
    const V GripPoint=HandlePoint(Start,Position);
    const auto& Pivot=Lever->GetComponentTransform();
    // Rotate the hand's local +Z along the iron, palm over the bar.
    const auto Hand=Pivot.GetRotation()*FRotator(0,GripPoint.X>0?180.:0.,-90.).Quaternion();
    const auto Facing=Cam.InverseTransformRotation(Hand);
    const V At=Cam.InverseTransformPosition(Pivot.TransformPosition(GripPoint))-Facing.RotateVector(StirAnchor);
    // Follow the bar through the press and uncurl before pulling away.
    const double Curl=Ease(.05,.18,T)*(1.-Ease(Act.Contact(),.33,T));
    const V From=Day.Find(1)>=0?Poses[1].At:V(26,29,-38);
    // Lead the retreat with the wrist. The fingertips dip a beat later
    // about the wrist pivot as the elbow draws out and down.
    const double Arc=4.*Away*(1.-Away);
    const auto Return=Facing*FRotator(0,-13.*Ease(.315,.44,T),0).Quaternion();
    const V Wrist(-6.,0.,0.);
    const V Palm=FMath::Lerp(From,At,OnLatch)+V(-2.,3.,-4.)*Arc
        +Facing.RotateVector(Wrist)-Return.RotateVector(Wrist);
    Poses[1]={Grip::Latch,Palm,Return.Rotator(),Curl,Press};
}
