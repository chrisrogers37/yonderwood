#include "Evening.h"
#include "PortableRehearsal.h"
#include "Clay.h"
#include "Stock.h"
#include "RigidCarry.h"
#include "HandContact.h"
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

void AWalker::ShowBucketMotion(bool Available)
{
    const auto& D=Day;
    const auto& Motion=D.Bucket;
    const auto F=Motion.At(D.Time,D.PailFull());
    constexpr double PailClearance=55.; // 51 cm end board plus room for the foot
    const bool Outgoing=Motion.Busy(D.Time);
    const int Home=Outgoing?Motion.Home:D.PailHome;
    // Transfer to the stationary pail on contact, while the hand is
    // still closed. Both meshes use the same world grip and pin heights.
    const bool Landed=Outgoing&&F.Ground>=1.;
    for(int I=0;I<2;++I){
        auto* Yard=Parts.FindChecked(StockPart(TEXT("YardPail"),I)).Get();
        const auto Rest=D.Pails.At[I];
        const V Base=PortableTrial&&I==0&&Rest.Yard==PailPlacement::Well ?
            Portable::RestPoint(*this) : Valley::At(PailSpot(Rest),PailHeight(Rest));
        if(!Yard->GetRelativeLocation().Equals(Base,.001))Yard->SetRelativeLocation(Base);
        const bool Parked=Home!=I||Landed;
        if(Yard->IsVisible()!=Parked)Yard->SetVisibility(Parked,true);
        // Propagating visibility to the bail also affects its sibling water.
        auto* RestWater=Parts.FindChecked(StockPart(TEXT("RestWater"),I)).Get();
        const bool Filled=Parked&&D.Pails.Full[I];
        if(RestWater->IsVisible()!=Filled)RestWater->SetVisibility(Filled);
        // Only the destination fills. The source pail may be from the other yard.
        const double Level=Outgoing&&Motion.Trough==I?Motion.Fill(D.Time):(D.TroughFull[I]?1.:0.);
        Parts.FindChecked(StockPart(TEXT("TroughWater"),I))->SetRelativeLocation(
            Valley::At(TroughSpot(I),24.+20.*Level));
    }
    auto* Bail=Parts.FindChecked(TEXT("HeldPail")).Get();
    auto* Staves=Parts.FindChecked(TEXT("PailStaves")).Get();
    auto* Water=Parts.FindChecked(TEXT("PailWater")).Get();
    auto* Stream=Parts.FindChecked(TEXT("PailStream")).Get();
    Bail->SetVisibility(Available&&!Landed);
    Staves->SetVisibility(Available&&!Landed);
    Water->SetVisibility(Available&&!Landed&&F.Water>.01);
    Stream->SetVisibility(Available&&F.Stream>.01);
    const auto Response=RigidCarry::At(CarryLag,{D.Time,Position.X,Position.Y,Heading},
                                       D.Travel,Home,F,Available);
    if(!Available)return;

    // Lift at the wood grip. A loaded pail hangs lower, slows the arm's
    // swing and steadies against camera pitch. Keep the fingers on the
    // same axis as the bail throughout the wrist turn.
    const auto& Weight=Response.Weight;
    const double Swing=Weight.Swing,Bob=Weight.Bob;
    const double Breath=FMath::Sin(2.7*D.Time);
    const double Brace=FMath::Clamp(-Tilt,-18.,32.);
    V Rod(60.+1.6*Swing+7.*F.Dip+Response.Forward,
        26.+1.2*Weight.Side-15.*F.Dip-10.*F.Lift+Response.Right,
        -8.6+.7*Bob+.36*Breath-Weight.Load+F.HandleHeight()-10.*F.Dip);
    FQuat SwingAxis=FRotator(Brace-3.*Swing-6.*F.Dip,0,0).Quaternion()*
        FRotator(0,-8.-23.*F.Lift,2.1*Swing+.6*Breath).Quaternion();
    const V GripPoint(0,0,48);
    const FQuat Reverse=D.PailReversed?FQuat(V::UpVector,UE_PI):FQuat::Identity;
    V Scale(.75);
    double InView=1.;
    if(Outgoing&&Motion.Trough>=0){
        // With a low eye the carry pose can already be below the rim.
        // Take up the extra lift while tipping, before reaching across.
        const auto& Camera=Eye->GetComponentTransform();
        const V Foot=Camera.TransformPosition(Rod-SwingAxis.RotateVector(GripPoint*Scale));
        const double Gap=Valley::At(TroughSpot(Motion.Trough)).Z+PailClearance-Foot.Z;
        Rod+=Camera.InverseTransformVectorNoScale(V::UpVector)*
            (FMath::Max(0.,Gap)*Ease(0.,.32,D.Time-Motion.Start));
    }
    if(F.Ground>0.){
        // The two meshes share the same origin, pins and bail. Match the
        // actual yard transform, including the slope beneath the pasture.
        const auto* Yard=Parts.FindChecked(StockPart(TEXT("YardPail"),Home)).Get();
        const auto Source=Yard->GetComponentTransform().GetRelativeTransform(Eye->GetComponentTransform());
        const V YardRod=Source.TransformPosition(GripPoint);
        // If the player turns away, bring the pail up from below the
        // frame instead of sweeping it through the eye from behind.
        const double Facing=Ease(.15,.45,YardRod.GetSafeNormal().X);
        InView=1.-F.Ground*(1.-Facing);
        const V Start=FMath::Lerp(V(60.,26.,-98.),YardRod,Facing);
        const double Travel=F.PickupBlend(Start.X,Rod.X);
        const V Carried=Rod;
        Rod=FMath::Lerp(Start,Rod,Travel);
        Rod.Z+=Weight.Rise;
        Scale=FMath::Lerp(Source.GetScale3D(),Scale,Travel);
        SwingAxis=FQuat::Slerp(SwingAxis,Source.GetRotation()*Reverse,Facing*F.Ground);

        if(Outgoing){
            // Approach the spot above the end board. The last few inches
            // of downward travel overlap the reach, rounding the corner.
            // Use world up and ease in projection, as on the way up.
            const auto& Camera=Eye->GetComponentTransform();
            const auto Slot=D.Pails.At[Home];
            const double Safe=Slot.Yard==PailPlacement::Well?Yard->GetComponentLocation().Z+18.:
                Valley::At(TroughSpot(Slot.Yard)).Z+PailClearance;
            const double Clearance=FMath::Max(0.,Safe-Yard->GetComponentLocation().Z);
            const V Raised=YardRod+Camera.InverseTransformVectorNoScale(V::UpVector)*
                (Clearance*(1.-F.Down));
            const double Blend=BucketMotion::Frame::CarryWeight(Raised.X,Carried.X,F.Across);
            const V Route=FMath::Lerp(Raised,Carried,Blend);
            Rod=FMath::Lerp(Rod,Route,Facing);
            Scale=FMath::Lerp(Scale,V(1.-.25*Blend),Facing);
        }
    }else Rod.Z+=2.9*F.Settle;
    Bail->SetRelativeTransform(FTransform(SwingAxis,Rod-SwingAxis.RotateVector(GripPoint*Scale),Scale));

    // Hold the cylinder until the load is resting. Let the fingers open
    // there, then pull the empty palm below the frame. Match distant
    // handles on their camera ray within the shorter view arm's reach.
    const double Reach=F.Approach*InView;
    if(Reach>.001||!Outgoing){
        const V Pad=Rod.GetClampedToMaxSize(89.);
        const auto Hold=HandleGrip::Pail(Pad,SwingAxis.GetAxisY(),F.Ground);
        const double Effort=(.22+.53*F.Water+.2*F.Lift)*F.Curl*(1.-.88*F.Ground);
        Poses[1]=OnHandle(Hold,F.Curl,Effort);
        const double TurnWeight=F.Wrist*InView;
        if(TurnWeight<1.){
            const V StartPad(57,34,-48);
            const auto Free=OnHandle(HandleGrip::Solve(StartPad,V::RightVector),0.,0.);
            const FQuat GripFacing=Poses[1].Facing.Quaternion();
            // Show the spread of the fingers as the wrist turns onto an
            // end-on bail. A crosswise grip needs no extra extension.
            const double Extension=F.Extension*InView*(1.-FMath::Abs(GripFacing.GetAxisZ().Y));
            const FQuat Open=FQuat::Slerp(Free.Facing.Quaternion(),GripFacing,TurnWeight)*
                FQuat(V::UpVector,FMath::DegreesToRadians(Extension));
            // Rotate around the contact pad so the last part of the turn
            // cannot pull the fingers off the handle's sight ray.
            Poses[1].At=FMath::Lerp(StartPad,Pad,Reach)-Open.RotateVector(HandleGrip::Anchor<V>());
            Poses[1].Facing=Open.Rotator();
        }
    }else Poses[1]={};

    // The pail swings independently around its pins. Slide the free
    // palm under the base before lifting the heel to pour.
    const V Pins(0,0,25);
    const FQuat Turn=FRotator(-86.*F.Tip-16.*F.Dip+1.8*Bob,0,0).Quaternion();
    // The staves repeat every half-turn. Keep the water, spout and
    // supporting palm in the same frame as the moving bail.
    const V Pivot=Pins-Turn.RotateVector(Pins);
    Staves->SetRelativeLocationAndRotation(Pivot,Turn);
    if(F.Support>0.){
        const FTransform Body=FTransform(Turn,Pivot)*Bail->GetRelativeTransform();
        // Keep the pad against the foot as it rolls up. Lighten the
        // forearm as the water leaves, without sliding the fingers off.
        const V Palm=Body.GetLocation()+Body.GetRotation().RotateVector(CradlePalm)+
            V(-12,-16,-24)*(1.-F.Support);
        const FQuat Face=Body.GetRotation()*FRotator(0,CradleYaw,0).Quaternion();
        Poses[0]={Grip::Cradle,Palm,Face.Rotator(),F.Support,
            F.Support*(.28+.46*F.Water+.16*F.Tip)};
    }

    if(Water->IsVisible()){
        // Level the water within the stave walls and let the meniscus
        // lag a step as the pail moves. Keep both edges inside the rim.
        const V Up=(Bail->GetComponentQuat()*Turn).UnrotateVector(V::UpVector);
        const auto Disk=Response.Surface(Up.X,Up.Y,Up.Z,F.Water);
        const V Slope(Disk.SlopeX,Disk.SlopeY,0.);
        const FQuat Plane=FQuat::FindBetweenNormals(V::UpVector,(V::UpVector+Slope).GetSafeNormal());
        Water->SetRelativeLocationAndRotation(V(0,0,Disk.Level),Plane);
        Water->SetRelativeScale3D({Disk.Radius,Disk.Radius,1.});
    }
    if(Stream->IsVisible()){
        const V Lip=Staves->GetComponentTransform().TransformPosition(V(17,0,30));
        const V Target=Parts.FindChecked(StockPart(TEXT("TroughWater"),Motion.Trough))->GetComponentLocation();
        // Tip across the body into the open half of the trough. Keep
        // the end of the arc inside the boards on a side approach too.
        const V RightOfView=Eye->GetRightVector();
        const V Landing=Target-V(38.*RightOfView.X,12.*RightOfView.Y,0.);
        const V Delta=Landing-Lip;
        const double FlowScale=F.Stream*BucketMotion::Reach(Delta.Size2D(),-Delta.Z);
        if(FlowScale<=.01){Stream->SetVisibility(false);return;}
        // Follow the leading edge down to the water, then let the last
        // drops fall clear of the lip. Match the unit arc in Barn.cpp.
        auto Fall=[](double T){return T*(.21+.79*T);};
        const V Start=Lip+V(Delta.X*F.Tail,Delta.Y*F.Tail,Delta.Z*Fall(F.Tail));
        Stream->SetWorldLocationAndRotation(Start,FRotator(0,Delta.Rotation().Yaw,0));
        Stream->SetWorldScale3D({Delta.Size2D()*(F.Head-F.Tail),3.*FlowScale,
            -Delta.Z*(Fall(F.Head)-Fall(F.Tail))});
    }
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
    const double Bob=Day.Feet.ViewZ-Day.Feet.Z+Day.StepsTaken.Eye(Day.Feet);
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
