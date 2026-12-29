#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"

using namespace Farm;
namespace
{
// Match the pond in Landscape and the rolled lip in Characters (cm).
constexpr double PondZ=70.,DipDepth=7.,DipPitch=-49.;
const V DipOffset(53.,7.,-75.);

Point ScoopPoint(Point Feet,Point Forward)
{
    // Follow the player's aim in deep water. Along the bank, seek enough
    // depth for the low edge of the tilted base, including bed tessellation.
    Point P=Feet+Forward*58.;
    for(int I=0;I<6;++I){
        const double Remaining=Valley::Lake(P)+88.;
        if(Remaining<=.05)break;
        // The shoreline is irregular. Move down the local slope rather
        // than taking a long diagonal step towards the lake centre.
        const Point X(8.,0.),Y(0.,8.);
        const Point Slope=Point(Valley::Lake(P+X)-Valley::Lake(P-X),
            Valley::Lake(P+Y)-Valley::Lake(P-Y))/16.;
        P-=Slope*(Remaining/FMath::Max(.1,Slope.SizeSquared()));
    }
    return P;
}
}

bool AWalker::LakeInReach() const
{
    // Reject a long lunge across dry ground, including a backwards dip.
    const FRotator Facing(0,Heading,0);
    const Point P=ScoopPoint(XY(Position),XY(Facing.Vector()));
    return (P-XY(Position+Facing.RotateVector(DipOffset))).Size()<125.;
}

void AWalker::BendToLake()
{
    // Absolute pose so even paused frames can be presented repeatedly.
    // Keep locomotion and the player's actual look direction unchanged.
    const FRotator Facing(0,Heading,0);
    const Point P=ScoopPoint(XY(Position),XY(Facing.Vector()));
    const V Target=V(P,PondZ-DipDepth)-Facing.RotateVector(DipOffset);
    // During release the player can already be looking back up the bank.
    const V Low=Position+(Target-Position).GetClampedToMaxSize2D(125.);
    const double Bob=Day.Moving?FMath::Sin(Day.Travel*.065)*1.28:0.;
    const double Bend=Ease(0.,1.,Day.CanDip);
    Eye->SetWorldLocationAndRotation(FMath::Lerp(Position+V(0,0,Day.Stance+Bob),Low,Bend),
        FRotator(FMath::Lerp(Tilt,DipPitch,Bend),Heading,0));
}

void AWalker::ShowCanMotion(bool ShowCan,double Bobbing)
{
    const auto& D=Day;
    auto* Can=Parts.FindChecked(TEXT("Can")).Get();
    auto* Fill=Parts.FindChecked(TEXT("Fill")).Get();
    auto* Glints=Parts.FindChecked(TEXT("CanGlints")).Get();
    Can->SetVisibility(ShowCan);
    Fill->SetVisibility(ShowCan&&D.CanWater>.01);
    Glints->SetVisibility(Fill->IsVisible());
    if(!ShowCan){
        CanPoseTime=-1.;
        ShowGardenPour(0.);
        return;
    }

    // Lead a resumed pass from its first remaining column. Keep the
    // spray, hand and rose dependent on this single final transform.
    const double Age=1.2-D.Pour;
    const double Pour=Ease(0.,.24,Age)*Ease(0.,.24,D.Pour);
    const double Sweep=Ease(.16,1.04,Age);
    const double Fraction=FMath::Lerp(double(D.PourStart)/(Garden::Columns-1),1.,Sweep);
    const double Across=Eye->GetRightVector().X*(1.-2.*Fraction);
    const double Lift=35.+1.2*FMath::Sin(UE_PI*Sweep);
    const double Weight=D.CanWater*(1.-Pour);
    const double Dip=Ease(0.,1.,D.CanDip);
    const double Heave=FMath::Sin(UE_PI*Dip);
    const double Offset=9.*(1.-Ease(0.,.32,D.Inspect));
    // Ease sideways with the lift. Crossing the aim boundary alone
    // should never move the handle. Brace a loaded can against pitch.
    const double Brace=FMath::Clamp(-Tilt,-18.,21.)*Weight;
    const V Carry(62.+5.*Pour,15.+(16.+12.*Across)*Pour,
        -30.-Offset+Bobbing+Lift*Pour-Weight*(2.+6.*Heave));
    const FRotator Turn(3.*Pour+Brace,(28.+15.*Across)*Pour,-(29.+5.*Sweep)*Pour);
    // Roll the open side into the lake, keeping the grip high. Right
    // the vessel early on the way back and bring its load in close.
    const double Rock=FMath::Sin(8.*D.Time);
    const FQuat Scoop=FRotator(-DipPitch,0,0).Quaternion()*FRotator(0,-18,-49.+Rock).Quaternion();
    const double Roll=Ease(.20+.23*D.CanWater,1.,D.CanDip);
    V At=FMath::Lerp(Carry,FRotator(-DipPitch,0,0).RotateVector(DipOffset),Dip);
    At.X-=Weight*Heave*9.;
    // The stalk hand exits below the basket. Bring the can and the
    // gripping hand back together, yielding to an immediate pour or dip.
    const double Recover=1.-Ease(0.,.36,D.Time-D.HarvestEndedAt);
    At+=V(0.,7.,-46.)*(Recover*(1.-FMath::Max(Pour,Dip)));
    FQuat Rotation=FQuat::Slerp(Turn.Quaternion(),Scoop,Roll);
    // A cancelled pour clears its timer immediately. Bound translation
    // and turn together from the last presented pose, including a restart
    // mid-return. Leave the lake contact path absolute. The .36 s
    // harvest lift peaks below this limit at 194 cm/s.
    if(CanPoseTime>=0.&&D.Time>=CanPoseTime&&Dip==0.){
        const double Dt=D.Time-CanPoseTime;
        const FTransform Previous=Can->GetRelativeTransform();
        const double MoveTime=V::Dist(Previous.GetLocation(),At)/205.;
        const double TurnTime=Previous.GetRotation().AngularDistance(Rotation)/5.;
        const double Duration=FMath::Max(MoveTime,TurnTime);
        const double Step=Duration>Dt?Dt/Duration:1.;
        At=FMath::Lerp(Previous.GetLocation(),At,Step);
        Rotation=FQuat::Slerp(Previous.GetRotation(),Rotation,Step);
    }
    CanPoseTime=D.Time;
    Can->SetRelativeLocationAndRotation(At,Rotation);
    ShowGardenPour(Pour);

    // A shallow disk tilts towards gravity. Limit its edge excursion at
    // both ends of the cylinder so waves never cross the rim or the base.
    if(Fill->IsVisible()){
        const V Up=Can->GetComponentQuat().UnrotateVector(V::UpVector);
        // At the lake the pond itself fills the open side. Ease the
        // disk under that surface, then right it with the lifted load.
        // The local slope of a horizontal plane is Up.xy / Up.z.
        const double Immersed=Ease(.60,1.,D.CanDip);
        const double Vertical=FMath::Max(.5,Up.Z);
        const double LakeLevel=(DipDepth-.75)/Vertical;
        const double Level=FMath::Lerp(2.+16.*D.CanWater,LakeLevel,Immersed);
        const double WaveHeight=(1.-Immersed)*(.012+.09*Heave+.055*Pour+.045*FMath::Abs(Bobbing));
        V Normal(Up.X/Vertical+WaveHeight*Rock,Up.Y/Vertical+WaveHeight*FMath::Cos(10.*D.Time),0);
        // Shorten the downslope diameter under water so the steep
        // section can stay horizontal without piercing the tin bottom.
        const double Limit=FMath::Min(Level-2.,20.-Level)/10.8;
        const double Width=FMath::Lerp(1.,FMath::Min(1.,Limit/FMath::Max(.001,Normal.Size())),Immersed);
        Normal=Normal.GetClampedToMaxSize(Limit/Width);
        Normal.Z=1.;
        // Stretch down the slope to keep the projection circular. The
        // highlights ride the plane independently of its steepest axis.
        const V Horizontal=V::UpVector^Normal;
        const FQuat Plane=Horizontal.IsNearlyZero()?FQuat::Identity:
            FRotationMatrix::MakeFromZY(Normal,Horizontal).ToQuat();
        Fill->SetRelativeLocationAndRotation(V(0,0,Level),Plane);
        Fill->SetRelativeScale3D({Width*Normal.Size(),1.,.2});
        const FQuat Surface=FQuat::FindBetweenNormals(V::UpVector,Normal.GetSafeNormal());
        Glints->SetRelativeScale3D(V(FMath::Min(1.,Width*Normal.Size())));
        Glints->SetWorldLocationAndRotation(Fill->GetComponentLocation()+Fill->GetUpVector()*.3,
            Can->GetComponentQuat()*Surface*FRotator(0,18.*Rock,0).Quaternion());
    }
}
