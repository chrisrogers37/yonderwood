#include "SheepStroke.h"
#include "Evening.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"

using namespace Farm;

namespace
{
using V=FVector;
constexpr double PalmDepth=1.7;
constexpr double BlanketYield=.65;

// After a turn, return the hand from its last screen position. Following
// the original world target would swing the whole forearm across the view.
const V Rest(30.,31.,-37.);
const FQuat RestRotation=FRotator(-17.,-30.,-16.).Quaternion();

bool FacingCrown(const V& Offset,double Heading)
{
    return (Offset.GetSafeNormal2D()|FRotator(0,Heading,0).Vector())>.77;
}
}

// Signed distance from the palm pad to the outermost curl under it.
// A negative sample indicates compression.
double Farm::WoolClearance(UProceduralMeshComponent* Part,const FVector& Pad,const FVector& Up,
    const TArray<FVector>* RestPoints)
{
    if(!Part||!Part->IsVisible())return 100.;
    const auto* Mesh=Part->GetProcMeshSection(0);
    if(!Mesh)return 100.;
    const auto& World=Part->GetComponentTransform();
    const FVector From=World.InverseTransformPosition(Pad+Up*12.);
    const FVector To=World.InverseTransformPosition(Pad-Up*20.);
    const auto& Index=Mesh->ProcIndexBuffer;
    const auto& Vertex=Mesh->ProcVertexBuffer;
    auto PointAt=[&](int I)->const FVector&{
        return RestPoints?(*RestPoints)[I]:Vertex[I].Position;
    };
    FVector Hit,Normal;
    double Gap=100.;
    for(int I=0;I+2<Index.Num();I+=3){
        // Reject remote curls before doing the triangle intersection.
        if(FVector::DistSquared(From,PointAt(Index[I]))>60.*60.)continue;
        if(FMath::SegmentTriangleIntersection(From,To,PointAt(Index[I]),
            PointAt(Index[I+1]),PointAt(Index[I+2]),Hit,Normal))
            Gap=FMath::Min(Gap,(Pad-World.TransformPosition(Hit))|Up);
    }
    return Gap;
}

void AWalker::ReleaseWool(double Weight)
{
    if(BrushedPiece.IsNone())return;
    auto* Mesh=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(BrushedPiece).Get());
    if(Weight>0.){
        WoolRecovery.SetNumUninitialized(WoolRest.Num());
        for(int I=0;I<WoolRest.Num();++I)
            WoolRecovery[I]=FMath::Lerp(WoolRest[I],WoolPressed[I],Weight);
        Mesh->UpdateMeshSection(0,WoolRecovery,{},{},{},{});
    }else{
        Mesh->UpdateMeshSection(0,WoolRest,{},{},{},{});
        BrushedPiece=NAME_None;
    }
}

void AWalker::PressWool(FName Piece,const FTransform& Palm)
{
    auto* Mesh=CastChecked<UProceduralMeshComponent>(Parts.FindChecked(Piece).Get());
    if(Piece!=BrushedPiece){
        ReleaseWool();
        BrushedPiece=Piece;
        const auto& Points=Mesh->GetProcMeshSection(0)->ProcVertexBuffer;
        WoolRest.Reset(Points.Num());
        for(const auto& Vertex:Points)WoolRest.Add(Vertex.Position);
        WoolPressed.SetNumUninitialized(WoolRest.Num());
    }
    // Every frame starts from the original curls. This keeps them springy
    // on a second pass, through a pause, and when the player turns away.
    const FTransform InHand=Mesh->GetComponentTransform().GetRelativeTransform(Palm);
    const FVector Up=InHand.InverseTransformVector(FVector::UpVector);
    const double Sink=Piece==TEXT("Cover")?
        BlanketYield*SheepStroke::At(SheepStroke::Duration-Day.StrokeLeft).Press:0.;
    for(int I=0;I<WoolRest.Num();++I){
        const FVector Point=InHand.TransformPosition(WoolRest[I]);
        double Depth=SheepStroke::Compression(Point.X,Point.Y,Point.Z);
        if(Sink>0.){
            // The weave pulls neighbouring folds down with the palm.
            // Fade through the depth too, leaving the hanging hem alone.
            const double Radius=Sq((Point.X-3.)/22.)+Sq(Point.Y/16.)+Sq(Point.Z/12.);
            Depth=FMath::Max(Depth,Sink*(1.-Ease(0.,1.,Radius)));
        }
        WoolPressed[I]=WoolRest[I]-Up*Depth;
    }
    Mesh->UpdateMeshSection(0,WoolPressed,{},{},{},{});
}

void AWalker::InterruptStroke()
{
    if(Day.StrokeLeft<=0||Day.Withdrawing)return;
    WithdrawingHand=Poses[1];
    Day.Withdrawing=true;
    Day.Touch=Day.StrokeLeft=SheepStroke::Withdraw;
}

void AWalker::BendToSheep()
{
    const V Start(0.,0.,Day.Stance);
    double Weight=1.;
    if(Day.Withdrawing){
        Weight=Ease(0.,SheepStroke::Withdraw,Day.StrokeLeft);
    }else{
        // The palm needs room below the viewer, especially at a crouch.
        // Lean in from the waist without translating the feet. Ease back
        // to the player's current look direction, including any turn.
        const auto Motion=SheepStroke::At(SheepStroke::Duration-Day.StrokeLeft);
        const V Root=Valley::At(Day.Animal,-18.*Day.Rest);
        const bool Crown=FacingCrown(Position-Root,Day.SheepHeading);
        const V Centre=Root+(Crown?FRotator(0.,Day.SheepHeading,0.).RotateVector({51.,0.,101.}):
            V(0.,0.,Day.Ewe.Warm?98.:86.));
        const V Delta=Centre-Position-Start;
        const double Forward=FMath::Clamp(Delta.Size2D()-(Crown?74.:85.),0.,88.);
        V Offset=Delta.GetSafeNormal2D()*Forward;
        Offset.Z=FMath::Clamp(Delta.Z+63.,-38.,68.);
        SheepLean=Offset*Motion.Lean;
        const double AimPitch=(Delta-Offset).Rotation().Pitch;
        SheepPitch=FMath::Clamp(AimPitch-StrokeStartTilt,-35.,12.)*Motion.Lean;
    }
    Eye->SetRelativeLocation(Start+SheepLean*Weight);
    Eye->SetWorldRotation(FRotator(FMath::Clamp(Tilt+SheepPitch*Weight,-86.,86.),Heading,0.));
}

void AWalker::StrokeSheep(double Dt)
{
    auto& D=Day;
    if(D.Withdrawing){
        const double Return=Ease(0.,SheepStroke::Withdraw,D.StrokeLeft);
        ReleaseWool(Return);
        Poses[1]={Grip::Stroke,FMath::Lerp(Rest,WithdrawingHand.At,Return),
            FQuat::Slerp(RestRotation,WithdrawingHand.Facing.Quaternion(),Return).Rotator(),
            FMath::Lerp(.25,WithdrawingHand.Curl,Return),WithdrawingHand.Load*Return};
        return;
    }

    const auto Motion=SheepStroke::At(SheepStroke::Duration-D.StrokeLeft);
    const auto& Body=Parts.FindChecked(TEXT("Sheep"))->GetComponentTransform();
    const bool Crown=FacingCrown(Position-Body.GetLocation(),D.SheepHeading);
    const auto& Surface=Crown?Parts.FindChecked(TEXT("Muzzle"))->GetComponentTransform():Body;
    const auto& Cam=Eye->GetComponentTransform();
    const V Toward=Surface.InverseTransformVectorNoScale(Position-Body.GetLocation()).GetSafeNormal2D();

    // The crown moves with her nod. From beside her, follow the curve of
    // the shoulder and back. Use the outer curls, not the centre of the body.
    const V Radii=Crown?V(17.,16.,9.):V(54.,34.,37.);
    const V Centre=Crown?V(0.,0.,12.):V(0.,0.,56.);
    const V Across(Toward.Y,-Toward.X,0.);
    const double Along=Motion.Travel*(Crown?.55:1.);
    const double Near=Crown?2.:10.+4.*Motion.Press;
    V Offset=Toward*Near+Across*Along;
    const V Unit=Offset/Radii;
    Offset.Z=Radii.Z*FMath::Sqrt(FMath::Max(0.,1.-Unit.SizeSquared2D()));
    V Local=Centre+Offset;
    V Outward=(Offset/(Radii*Radii)).GetSafeNormal();
    const bool Covered=D.Ewe.Warm&&!Crown;
    if(Covered){
        const double U=(Offset.X+42.)/73.;
        const double DrapeAngle=FMath::Asin(Offset.Y/41.);
        Local=BlanketSurface(U,DrapeAngle);
        // Average over a palm width so small folds don't whip the wrist.
        const V X=BlanketSurface(U+.055,DrapeAngle)-BlanketSurface(U-.055,DrapeAngle);
        const V Y=BlanketSurface(U,DrapeAngle+.10)-BlanketSurface(U,DrapeAngle-.10);
        Outward=(X^Y).GetSafeNormal();
    }
    const V Normal=Surface.TransformVectorNoScale(Outward);
    V Contact=Surface.TransformPosition(Local);
    const FName Piece=Covered?TEXT("Cover"):Crown?TEXT("Muzzle"):TEXT("Fleece");
    if(!Covered){
        // Follow actual tufts, smoothing the surface over time instead
        // of snapping the palm up and down at every little ridge.
        auto* Wool=Cast<UProceduralMeshComponent>(Parts.FindChecked(Piece).Get());
        const double Gap=WoolClearance(Wool,Contact,Normal,Piece==BrushedPiece?&WoolRest:nullptr);
        const double Correction=FMath::Abs(Gap)<8.?-Gap:0.;
        D.WoolOffset=FMath::FInterpTo(D.WoolOffset,Correction,Dt,18.);
        Contact+=Normal*D.WoolOffset;
    }
    Contact-=Normal*((Covered?BlanketYield:.42)*Motion.Press);
    D.StrokePatch=Contact;
    D.StrokeNormal=Normal;
    D.StrokeTravel=Along;

    // Set the broad pad down first. The fingers point diagonally across
    // the wool and curl a little more as the hand slows to change direction.
    const V Up=Cam.InverseTransformVectorNoScale(Normal);
    const V End=Cam.InverseTransformPosition(Contact+Normal*PalmDepth);
    const V Reach=End-V(-12.,30.,-25.);
    const V Tangent=V::VectorPlaneProject(Reach,Up).GetSafeNormal();
    const V Direction=Tangent.IsNearlyZero()?V::RightVector:Tangent;
    const FQuat Facing=FRotationMatrix::MakeFromZX(Up,Direction).ToQuat();
    const double T=Motion.Reach;
    const V Arc(1.,5.,12.);
    const V Palm=FMath::Lerp(Rest,End,T)+Arc*(4.*T*(1.-T));
    Poses[1]={Grip::Stroke,Palm,FQuat::Slerp(RestRotation,Facing,T).Rotator(),Motion.Curl,Motion.Load};
    if(T>.84)PressWool(Piece,FTransform(Poses[1].Facing,Palm)*Cam);
    else ReleaseWool();
}
