#include "Arms.h"
#include "Evening.h"
#include "FingerMotion.h"
#include "HandleFingers.h"
#include "HandSleeve.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;
using namespace Farm::Hands;

namespace
{
// Coordinates are right-handed before Mirror. The cradle opens upward,
// so the index and thumb will lie on the outside of the left palm.
void ServingFingers(Clay& M,const Anatomy& Shape,bool Under,double Curl)
{
    struct Arc { V Proximal,Middle,Tip; };
    // The foot is 7.81 cm along the left hand. Keep the middle two pads
    // underneath it and turn the outer pads up around its curved edge.
    const Arc Foot[]={
        {{7.48,3.67,1.28},{9.79,4.26,1.49},{11.96,5.18,2.46}},
        {{7.86,1.25,1.04},{10.38,1.52,1.25},{12.77,1.83,1.77}},
        {{7.61,-1.08,1.05},{9.92,-1.26,1.22},{12.14,-1.54,1.53}},
        {{6.69,-3.41,1.11},{8.58,-3.92,1.44},{10.33,-4.74,2.01}}
    };
    // On the right the index just clears the lip. Progressively shorter
    // radii under the flared side bring the little finger in furthest.
    const Arc Wall[]={
        {{7.73,.03,2.67},{10.05,-.53,2.96},{12.12,-1.85,3.02}},
        {{7.52,-1.44,1.02},{9.99,-2.14,1.2},{11.96,-3.62,1.23}},
        {{7.03,-2.83,-.51},{9.11,-3.64,-.55},{10.98,-4.82,-.42}},
        {{5.99,-3.99,-2.06},{7.73,-4.42,-2.08},{9.58,-5.28,-1.94}}
    };
    for(int I=0;I<4;++I){
        const Arc& A=Under?Foot[I]:Wall[I];
        double Y=(I-1.5)*2.02,R=1.02-.052*I;
        V Root=Shape.Turn({2.34-.042*Sq(Y),Y,-.021*Sq(Y)});
        V Knuckle=Shape.Turn({4.45-.064*Sq(Y)-.094*Y,Y,-.21-.029*Sq(Y)});
        Joint Finger[]={{Root,R*1.26},{Knuckle,R*1.09},{A.Proximal,R*.97},
                        {A.Middle,R*.85},{A.Tip,R*.79}};
        // Keep a slight bend between joints even before contact. Ease
        // the leading fingers apart a little as they withdraw.
        double EaseOut=1.-Ease(.045*I,.86+.045*I,Curl);
        for(int J=2;J<=4;++J){
            double F=(J-1)/3.;
            V Relax=Under?V(.24,(1.5-I)*.46,-1.55):V(.81,1.68+.47*I,.38-.19*I);
            Finger[J].Center+=Relax*(F*EaseOut);
        }
        Digit(M,Finger,Shape.Turn(V(0,1,0)));
    }
    // Broad thenar pad buried in the palm and a short distal joint.
    // The right nail faces upward over the painted edge. The left thumb
    // stays below the decoration, balancing the side against the palm.
    double Open=1.-Ease(.23,.98,Curl);
    Joint Thumb[]={{Shape.Turn({-3.6,-1.38,-.61}),1.22},
        {Under?V(-2.23,2.62,1.05):V(-2.28,.46,2.28),1.92},
        {Under?V(-.83,4.44,2.18):V(-1.47,.53,3.74),1.52},
        {Under?V(.81,5.81,3.68):V(.14,-.54,4.98),1.21},
        {Under?V(2.98,6.37,4.67):V(2.62,-1.82,5.09),1.04}};
    V Away=Under?V(.85,-.33,-2.16):V(.43,1.91,.64);
    Thumb[3].Center+=Away*(Open*.43);
    Thumb[4].Center+=Away*Open;
    Digit(M,Thumb,Under?V(-.47,.72,-.45):V(.33,.89,-.42),&Shape);
}

void Fingers(Clay& M,const Anatomy& Shape,Grip Style,double Closure,
             HandleFingers::Profile Support=HandleFingers::Profile::Bail)
{
    if(Style==Grip::Handle){
        for(int I=0;I<5;++I){
            Joint Bones[5];
            const V Width=HandleFingers::Pose(Bones,I,Closure,Support);
            Digit(M,Bones,Width,I==4?&Shape:nullptr);
        }
        return;
    }
    if(Shape.Serving){
        ServingFingers(M,Shape,Style==Grip::Cradle,Closure);
        return;
    }
    const bool Reach=Style==Grip::Reach;
    const bool Stroke=Style==Grip::Stroke;
    const bool Hay=Style==Grip::Hay;
    const bool Shaft=Wraps(Style);
    const double Radius=Style==Grip::Latch?2.:StirRadius;
    const V Axis=StirAnchor;
    const bool Bowl=Style==Grip::Bowl;
    const bool Cloth=Style==Grip::Cloth;
    const bool Pinch=Style==Grip::Bite||Style==Grip::Pick;
    const bool Dip=Style==Grip::Dip;
    const V Side=Shape.Turn({0,1,0});
    for(int I=0;I<4;++I){
        double Lengths[]={.96,1.,.927,.761};
        double L=Lengths[I],Y=(I-1.5)*2.08,R=1.04-.054*I;
        V Base(3.34-.67*Sq(Y/4)-.13*Y,Y,.12-.068*Y*Y);
        double Curl=Reach?.24+.058*I:Hay?1.35:Pinch?.61+.13*I:.71+.084*I;
        double Spread=Reach?Y*.185:Y*.024;
        auto Segment=[&](double Len,double Flex){
            return V(FMath::Cos(Flex),Spread,-FMath::Sin(Flex))*Len*L;
        };
        V A=Base+Segment(1.35,.02);
        V B=A+Segment(3.32,Curl*.51-.14);
        V C=B+Segment(2.42,Curl*1.09);
        V D=C+Segment(2.52,Curl*1.57);
        if(Stroke){
            // Settle the pads in sequence around the rounded fleece.
            // Preserve bone lengths as the slight fan closes on contact.
            constexpr double Delay[]={.16,0.,.08,.24};
            const double Settle=Ease(Delay[I],.76+Delay[I],Closure);
            const double Fan=Y*(.067-.029*Settle);
            auto Link=[&](double Length,double Angle){
                return V(FMath::Cos(Angle),Fan,-FMath::Sin(Angle)).GetSafeNormal()*(Length*L);
            };
            // Level the undersides of the knuckles, then let the shorter
            // fingers bend a little more to meet the same shallow slope.
            Base.Z=-.24-.06*I;
            A=V(Base.X+1.35*L,Y,-1.55+.94*1.02*R);
            B=A+Link(3.32,(.02+.05*Settle)/L);
            C=B+Link(2.42,(.085+.075*Settle)/L);
            D=C+Link(2.52,(.14+.094*Settle)/L);
        }
        if(Hay){
            // The handle runs vertically between the palm and fingertips.
            A=V(4.4,Y,.01);
            B=V(6.38,Y*.97,-1.95);
            C=V(5.75,Y*.93,-4.72);
            D=V(3.25+(1-L)*4,Y*.88,-5.68);
        }
        if(Cloth||Style==Grip::Basket){
            // Wrap under the base, with shorter fingers carrying less load.
            double Lower=Cloth?.35:1.02;
            B=A+Segment(3.25,Lower*.28);
            C=B+Segment(2.41,Lower*.82);
            D=C+Segment(2.5,Lower*1.32);
        }
        if(Dip){
            // Pinch the far edge with the index finger. Fold the other
            // three toward the palm to keep them above the broth.
            B=V(7.65-.58*I,Y,-.95+.21*I);
            C=V(8.25-1.32*I,Y,-3.1+.37*I);
            D=V(6.87-1.48*I,Y,-4.65+.69*I);
        }
        Joint Finger[]={{Shape.Turn(Base),R*1.14},{Shape.Turn(A),R*1.02},
            {Shape.Turn(B),R*.96},{Shape.Turn(C),R*.87},{Shape.Turn(D),R*.8}};
        if(Shaft){
            // The index guides the shaft from above. The little finger
            // meets it lower down and reaches less far around the back.
            const double Rise[]={3.16,.97,-1.04,-2.88};
            const double Fan[]={.29,.02,-.06,-.33};
            const double Hook[]={.08,-.24,-.05,.48};
            double Z=Rise[I],Extra=Radius-StirRadius;
            Finger[1].Center=Axis+V(.47+Fan[I],2.91,Z);
            if(Style==Grip::Latch){
                Finger[0].Center.Y+=.88;
                Finger[1].Center.Y+=.72;
            }
            if(Style==Grip::Stalk){
                // Gather the loose stalks with the two leading fingers.
                Finger[1].Center.Z+=.28*Fan[I];
                Z+=.9*Fan[I];
            }
            Finger[2].Center=Axis+V(2.28+1.15*Extra-.065*I,.91+Fan[I],Z+.18-.13*I);
            Finger[3].Center=Axis+V(1.33+.85*Extra+Hook[I],-1.77-.74*Extra,Z-.12*I);
            Finger[4].Center=Axis+V(-1.13+Hook[I]+.71*Extra,-1.73-Extra+.063*I,Z-.34+.12*I);
        }
        if(Bowl){
            // Trace the taper outside the ceramic, from rim to foot.
            double Z=3.02-1.84*I;
            Finger[2].Center={7.3-(1-L)*2,-1.55-1.06*I,Z};
            Finger[3].Center={9.5-(1-L)*4,-2.95-1.28*I,Z-.18};
            Finger[4].Center={11.1-(1-L)*4,-4.76-1.49*I,Z-.35+.22*I};
        }
        if((Shaft||Bowl)&&Closure<1.)Release(Finger,I,Closure,Style==Grip::Latch);
        Digit(M,Finger,Side);
    }
    // Oppose the thumb to the fingers. Its nail faces out from the grip.
    V A=Shape.Turn({-3.7,-1.52,-.35});
    V B=Shape.Turn({-2.5,-3.6,-1.1});
    V C=Shape.Turn({-.32,-5.3,-1.45});
    V D=Shape.Turn({2.28,-6.32,-1.47});
    V E=Shape.Turn({4.45,-6.81,-1.43});
    if(Shaft){
        double Gap=Radius-StirRadius,Open=Style==Grip::Latch?0.:1.-Ease(.12,.98,Closure);
        B={-2.62,-.62,2.83};
        C=Axis+V(-4.38,.31,3.84+Open);
        D=Axis+V(-2.75-Gap,-.71,3.16+1.74*Open);
        E=Axis+V(-1.73-1.03*Gap,-.55,1.22+3.5*Open);
        D.Y-=1.72*Open;
        E.Y-=3.5*Open;
        if(Style==Grip::Latch&&Closure<1.)RelaxLatchThumb(B,C,D,E,Closure);
    }else if(Stroke){
        // Let the thumb trail the fingers without pinching the fleece.
        const double Settle=Ease(.18,1.,Closure);
        B={-2.42,-3.22,-.73};
        C={-.32,-4.76,-.89};
        D={2.15,-5.81+.21*Settle,-.85-.36*Settle};
        E={4.52,-6.22+.54*Settle,-.98-.86*Settle};
    }else if(Bowl){
        B={-2.45,.55,3.15};C={-1.64,-.71,5.15};D={.32,-1.4,6.8};E={2.65,-1.85,7.23};
        D.Y+=2.*(1.-Closure);E+=V(-.8,3.,1.1)*(1.-Closure);
    }else if(Cloth||Style==Grip::Basket){
        B={-2.44,1.18,2.42};C={-1.33,.2,4.26};D={.52,-1.7,4.86};E={2.77,-3.72,4.54};
    }else if(Hay){
        B={-2.6,-.51,3.32};C={-.76,-2.75,4.01};D={1.7,-4.7,3.47};E={3.6,-5.26,1.95};
    }else if(Dip){
        C={-.45,-5.2,.35};D={1.52,-6.,-1.13};E={2.65,-5.31,-3.15};
    }else if(Pinch){
        C={-.5,-3.12,3.44};D={1.64,-5.2,3.05};E={3.81,-6.42,1.7};
    }
    Joint Thumb[]={{A,1.08},{B,1.83},{C,1.62},{D,1.3},{E,1.12}};
    Digit(M,Thumb,Shaft?V(.81,-.11,.58).GetSafeNormal():V(.21,1.,Stroke?-.78:Reach?.22:-.43).GetSafeNormal(),&Shape);
}

void Mirror(Clay& M)
{
    for(V& P:M.Points)P.Y=-P.Y;
    for(V& N:M.Normals)N.Y=-N.Y;
    for(int I=0;I<M.Indices.Num();I+=3)Swap(M.Indices[I],M.Indices[I+1]);
}

UProceduralMeshComponent* MakeArm(AActor* Owner,UMaterialInterface* Material,USceneComponent* Eye,
    Grip Style,bool Left,ArmMotion::Rig& Rig)
{
    Clay M;
    Anatomy Shape(Style);
    if(Style==Grip::Stroke){
        // Facing supplies the fleece normal. Articulate supplies the wrist bend.
        Shape.Roll=0.;
        Shape.Bend=V::ZeroVector;
    }
    Forearm(M,Shape);
    Sleeve(M,Shape);
    Fingers(M,Shape,Style,1.);
    if(Left)Mirror(M);
    auto* Arm=M.Mount(Owner,Material,Eye,false,true);
    Arm->SetVisibility(false);
    if(BlueBowl(Style)||Wraps(Style)||Style==Grip::Bowl||Style==Grip::Stroke){
        Rig.Held={MoveTemp(M.Points),MoveTemp(M.Normals)};
        auto Bake=[&](double Curl,HandleFingers::Profile Support){
            Clay Digits;
            Fingers(Digits,Shape,Style,Curl,Support);
            if(Left)Mirror(Digits);
            check(Digits.Points.Num()==5*DigitCount);
            return ArmMotion::Frame{MoveTemp(Digits.Points),MoveTemp(Digits.Normals)};
        };
        // Between widely spaced poses the pads cut across the inside of
        // their arc. Keep shorter arcs for the tight latch and stem grips.
        const int Steps=(Style==Grip::Latch||Style==Grip::Stalk)?10:(Style==Grip::Stroke||Style==Grip::Handle)?8:BlueBowl(Style)?4:0;
        auto SampleArc=[&](HandleFingers::Profile Support,int Intervals){
            auto& Keys=Rig.Samples(Support);
            Keys.Reserve(Intervals+1);
            for(int I=0;I<=Intervals;++I)
                Keys.Add(Bake(Intervals?double(I)/Intervals:1.,Support));
        };
        if(Steps)SampleArc(HandleFingers::Profile::Bail,Steps);
        if(Style==Grip::Handle){
            SampleArc(HandleFingers::Profile::Rung,Steps);
            // The can is already held when it comes into view.
            if(!Left)SampleArc(HandleFingers::Profile::Upright,0);
        }
    }
    return Arm;
}

// Pose in component space. Keep the grip registered to the tool while
// steering the elbow outboard and the upper arm back under the shoulder.
void Articulate(UProceduralMeshComponent& Mesh,ArmMotion& Motion,const HandPose& Pose,bool Left)
{
    auto& Rig=Motion.Shapes[int(Pose.Style)];
    if(Rig.Held.Points.IsEmpty())return;
    const double Curl=FMath::Clamp(Pose.Curl,0.,1.);
    const double Load=FMath::Clamp(Pose.Load,-1.,1.);
    const double Side=Left?-1.:1.;
    const V Shoulder(-12.,Side*24.,-33.);
    V ToShoulder=Pose.Facing.UnrotateVector(Shoulder-Pose.At);
    if(Pose.Support==Rig.LastSupport&&Rig.LastShoulder.Equals(ToShoulder,.075)&&FMath::Abs(Load-Rig.LastLoad)<.005&&
        FMath::Abs(Curl-Rig.LastCurl)<.002)return;
    Rig.LastSupport=Pose.Support;
    Rig.LastShoulder=ToShoulder;
    Rig.LastLoad=Load;
    Rig.LastCurl=Curl;

    const bool Serving=BlueBowl(Pose.Style);
    const bool Stirring=Pose.Style==Grip::Stir;
    const bool Stroking=Pose.Style==Grip::Stroke;
    const V Wrist(Serving?-9.:Stroking?-7.5:-6.,0.,0.),Back(-1.,0.,0.);
    const V Swing=Pose.Facing.UnrotateVector(V(0,Side*(17.+Load*4.),-20.+Load*5.));
    V Target=ToShoulder-Wrist+Swing;
    if(Serving){
        // As the palm nears the shelf, guide the cuff upward relative
        // to the level board. The elbow can drop once the bowl clears.
        Target.Y*=Left?.76:.68;
        Target.Z*=.68;
        const double Clearance=Ease(.08,.94,-Load);
        Target.Z=FMath::Lerp(Target.Z,FMath::Max(Target.Z,.32*Target.Size2D()),Clearance);
        Target.X=FMath::Min(Target.X,-1.54*FMath::Sqrt(Sq(Target.Y)+Sq(Target.Z))-1.);
    }
    if(Stroking){
        // Float the cuff clear of the fleece. Allow more wrist extension
        // than sideways deviation as the palm turns over the shoulder.
        Target=ToShoulder-Wrist+Pose.Facing.UnrotateVector(V(0.,12.,-9.+4.*Load));
        const double Reach=FMath::Max(12.,-Target.X);
        const double Sideways=.37*Reach;
        Target.Y*=Sideways/FMath::Sqrt(Sq(Sideways)+Sq(Target.Y));
        Target.Z=FMath::Max(.14*Reach,Target.Z);
        auto Aim=[&](double Y){
            const double Backward=FMath::Max(Reach,1.38*FMath::Sqrt(Sq(Y)+Sq(Target.Z)));
            return V(-Backward,Y,Target.Z);
        };
        // At eye level the cuff can hide the entire palm. Project its near
        // edge onto the plane across the sightline and swing the elbow out
        // while the cuff (6.5 cm radius) overlaps the hand (4.5 cm).
        const V Sight=Pose.Facing.UnrotateVector(Pose.At).GetSafeNormal();
        const V Cuff=Wrist+Aim(Target.Y).GetSafeNormal()*(21.5+Wrist.X);
        const double Gap=V::VectorPlaneProject(Cuff,Sight).Size();
        const double Outward=1.-Ease(7.,13.,Gap);
        Target=Aim(FMath::Lerp(Target.Y,.44*Reach,Outward));
    }else if(Stirring||Pose.Style==Grip::Handle){
        // When stirring, lead with the elbow. Let it travel outward on the
        // sweep without folding the hand back when the handle passes near us.
        // Drop the elbow under the returning handle instead of passing
        // the forearm across the middle of the kettle.
        if(Stirring)Target=ToShoulder-Wrist+Pose.Facing.UnrotateVector(V(0.,13.+4.*Load,-18.+2.*Load));
        // Let the elbow take up the remaining angle on all round grips,
        // including the free hand reaching for the next rung.
        const double Across=FMath::Sqrt(Sq(Target.Y)+Sq(Target.Z));
        const double Reach=FMath::Max(12.,-Target.X);
        const double Travel=Reach*FMath::Tan(FMath::DegreesToRadians(22.));
        const double Yield=Travel/FMath::Sqrt(Sq(Travel)+Sq(Across));
        Target=V(-Reach,Target.Y*Yield,Target.Z*Yield);
    }else{
        Target.X=FMath::Min(Target.X,-.58*FMath::Sqrt(Sq(Target.Y)+Sq(Target.Z))-1.);
    }
    const FQuat Bend=FQuat::FindBetweenNormals(Back,Target.GetSafeNormal());
    const V Bent=Bend.RotateVector(Back);
    Rig.ForearmBack=Bent;
    const V ElbowPoint=Wrist+Bent*(35.+Wrist.X);
    V Upper=ToShoulder-ElbowPoint;
    Upper.X=FMath::Min(-4.,Upper.X);
    const FQuat Lift=FQuat::FindBetweenNormals(Back,Upper.GetSafeNormal());
    auto& Out=Motion.Output;
    const int Num=Rig.Held.Points.Num(),Body=Num-5*DigitCount;
    Out.Points.SetNumUninitialized(Num);
    Out.Normals.SetNumUninitialized(Num);
    for(int K=0;K<Body;++K){
        V P=Rig.Held.Points[K],N=Rig.Held.Normals[K];
        const double D=-P.X;
        if(D>3.){
            const double Flex=Ease(3.,12.,D),Turn=Ease(28.,43.,D);
            // Compress the linen on the inside of the turning elbow.
            double Fold=Ease(20.,25.,D)*(1.-Ease(34.,41.,D));
            P.Z*=1.+.042*Fold*Load;
            P.X+=Fold*.085*Load*P.Y;
            V Fore=Wrist+Bend.RotateVector(P-Wrist);
            V UpperSleeve=ElbowPoint+Lift.RotateVector(P+V(35,0,0));
            if(Serving||Stirring||Stroking||Pose.Style==Grip::Handle){
                // Integrate the turning tangent around the wrist. The
                // midpoint must match the pivot used for the rigid arm.
                const double End=-2.*Wrist.X-3.;
                if(D<End){
                    double U=(D-3.)/(End-3.);
                    FQuat JointTurn=FQuat::Slerp(FQuat::Identity,Bend,U);
                    V Centre=Back*3.+FMath::Lerp(Back,Bent,.5*U)*(D-3.);
                    P=Centre+JointTurn.RotateVector(V(0,P.Y,P.Z));
                    N=JointTurn.RotateVector(N);
                }else{
                    P=FMath::Lerp(Fore,UpperSleeve,Turn);
                    N=FMath::Lerp(Bend.RotateVector(N),Lift.RotateVector(N),Turn).GetSafeNormal();
                }
            }else{
                P=FMath::Lerp(P,FMath::Lerp(Fore,UpperSleeve,Turn),Flex);
                N=FMath::Lerp(N,FMath::Lerp(Bend.RotateVector(N),Lift.RotateVector(N),Turn),Flex).GetSafeNormal();
            }
        }
        Out.Points[K]=P;
        Out.Normals[K]=N;
    }
    const auto& Keys=Rig.Samples(Pose.Support);
    const int Steps=FMath::Max(0,Keys.Num()-1);
    const double Sampled=Curl*Steps;
    const int Lower=FMath::FloorToInt(Sampled);
    const auto& Start=Keys.IsEmpty()?Rig.Held:Keys[Lower];
    const auto& End=Lower<Steps?Keys[Lower+1]:Start;
    const double T=Sampled-Lower;
    for(int I=0;I<5;++I){
        // A small readjustment about the haft as the stroke reverses.
        const double Pressure=Pose.Style==Grip::Stir?Load*Curl*(I==4?-.085:.091-.035*I):0.;
        FQuat Twist(V::UpVector,Pressure);
        for(int J=0;J<DigitCount;++J){
            const int K=I*DigitCount+J,Index=Body+K;
            const int Sample=Keys.IsEmpty()?Index:K;
            V P=FMath::Lerp(Start.Points[Sample],End.Points[Sample],T);
            V N=FMath::Lerp(Start.Normals[Sample],End.Normals[Sample],T).GetSafeNormal();
            if(Pressure!=0.){
                double W=Ease(0.,20.,J/DigitSides);
                P=FMath::Lerp(P,StirAnchor+Twist.RotateVector(P-StirAnchor),W);
                N=FMath::Lerp(N,Twist.RotateVector(N),W).GetSafeNormal();
            }
            Out.Points[Index]=P;
            Out.Normals[Index]=N;
        }
    }
    Mesh.UpdateMeshSection(0,Out.Points,Out.Normals,{},{},{});
}
}

bool Farm::StrokeNails(UProceduralMeshComponent& Arm,FVector (&World)[4])
{
    auto* Section=Arm.GetProcMeshSection(0);
    if(!Section||Section->ProcVertexBuffer.Num()<5*DigitCount)return false;
    const auto& Vertices=Section->ProcVertexBuffer;
    // Digit appends eight rows of eleven vertices. Sample the centre
    // of the sixth row on the plate, away from both cuticle and edge.
    static_assert(NailCount==8*11);
    constexpr int NailPoint=DigitSkin+5*11+5;
    for(int I=0;I<4;++I){
        const int First=Vertices.Num()-(5-I)*DigitCount;
        World[I]=Arm.GetComponentTransform().TransformPosition(Vertices[First+NailPoint].Position);
    }
    return true;
}

Farm::HandleMeasurements Farm::MeasureHandle(UProceduralMeshComponent& Arm,bool Left)
{
    // Check the finished pose, including the interpolated rings between
    // joints. Prop position and orientation are checked independently.
    auto* Section=Arm.GetProcMeshSection(0);
    if(!Section||Section->ProcVertexBuffer.Num()<(PalmSection*ArmSubsteps+1)*ArmSides+5*DigitCount)return {};
    const auto& Vertices=Section->ProcVertexBuffer;
    const V Bar=HandleGrip::Anchor<V>(Left?-1.:1.);
    // Opposite skin vertices move together as the forearm rotates. Taking
    // their separation measures real thickness even with an edge-on hand.
    auto Diameter=[&](int Row,int Angle){
        const int A=Row*ArmSubsteps*ArmSides+Angle;
        return V::Distance(Vertices[A].Position,Vertices[A+ArmSides/2].Position);
    };
    HandleMeasurements Result;
    Result.WristWidth=Diameter(WristSection,0);
    Result.WristDepth=Diameter(WristSection,ArmSides/4);
    Result.PalmWidth=Diameter(PalmSection,0);
    const int Thumb=Vertices.Num()-DigitCount;
    auto Centre=[&](int Row){
        const int A=Thumb+Row*DigitSides;
        return (Vertices[A].Position+Vertices[A+DigitSides/2].Position)*.5;
    };
    const V Tip=Centre(DigitRows);
    Result.ThumbHeight=Tip.Z-Bar.Z;
    Result.ThumbDrop=-(Tip-Centre(3*DigitRows/4)).GetSafeNormal().Z;
    const V Nail=Vertices[Thumb+DigitSkin+4*11+5].Position;
    Result.NailOut=(Nail-Centre(35)).GetSafeNormal()|(Nail-Bar).GetSafeNormal2D();
    double Worst=0.;
    for(int I=0;I<5;++I){
        const int First=Vertices.Num()-(5-I)*DigitCount;
        double Gap=UE_BIG_NUMBER;
        for(int J=0;J<DigitSkin;++J){
            const V Offset=Vertices[First+J].Position-Bar;
            Gap=FMath::Min(Gap,Offset.Size2D()-HandleGrip::Radius);
        }
        Worst=FMath::Max(Worst,FMath::Abs(Gap));
    }
    Result.SurfaceError=Worst;
    return Result;
}

double Farm::StirSurfaceError(UProceduralMeshComponent& Arm,const FTransform& Spoon)
{
    auto* Section=Arm.GetProcMeshSection(0);
    if(!Section||Section->ProcVertexBuffer.Num()<5*DigitCount)return UE_BIG_NUMBER;
    const auto& Vertices=Section->ProcVertexBuffer;
    const FTransform Local=Arm.GetComponentTransform().GetRelativeTransform(Spoon);
    double Worst=0.;
    for(int I=0;I<5;++I){
        int First=Vertices.Num()-(5-I)*DigitCount;
        double Gap=UE_BIG_NUMBER;
        for(int J=0;J<DigitSkin;++J){
            V P=Local.TransformPosition(Vertices[First+J].Position);
            if(FMath::Abs(P.Z-StirHeight)<=6.)Gap=FMath::Min(Gap,P.Size2D()-StirRadius);
        }
        Worst=FMath::Max(Worst,FMath::Abs(Gap));
    }
    return Worst;
}

void AWalker::MakeArms()
{
    // Cache only grips used by each hand. No mesh reconstruction per tick.
    ArmMeshes.SetNum(int(Grip::Count)*2);
    for(int I=0;I<2;++I){
        for(int J=1;J<int(Grip::Count);++J){
            Grip Style=Grip(J);
            if(I==0&&Style!=Grip::Handle&&Style!=Grip::Reach&&Style!=Grip::Cradle&&Style!=Grip::Basket&&Style!=Grip::Cloth&&Style!=Grip::Bowl&&Style!=Grip::Hay)continue;
            if(I==1&&(Style==Grip::Cradle||Style==Grip::Basket))continue;
            ArmMeshes[I*int(Grip::Count)+J]=MakeArm(Land->GetOwner(),Handwork,Eye,Style,I==0,ArmMotionState[I].Shapes[J]);
        }
    }
}

void AWalker::PlaceArms()
{
    for(int I=0;I<2;++I){
        const auto& Pose=Poses[I];
        for(int J=1;J<int(Grip::Count);++J){
            auto* Arm=ArmMeshes[I*int(Grip::Count)+J].Get();
            if(!Arm)continue;
            bool Visible=J==int(Pose.Style);
            if(Visible){
                Arm->SetRelativeLocationAndRotation(Pose.At,Pose.Facing);
                Articulate(*Arm,ArmMotionState[I],Pose,I==0);
            }
            if(Arm->IsVisible()!=Visible)Arm->SetVisibility(Visible);
        }
    }
}
