#include "Arms.h"
#include "Evening.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// Longitudinal rings share their vertices. Compute normals after shaping
// so that a forearm catches a continuous highlight through the wrist.
template<class Section>
void Loft(Clay& M,int Rows,int Sides,Section Ring)
{
    const int Start=M.Points.Num();
    auto Id=[&](int I,int J){return Start+I*Sides+(J+Sides)%Sides;};
    for(int I=0;I<=Rows;++I)for(int J=0;J<Sides;++J){
        auto [P,C]=Ring(I,J*(2.*UE_PI/Sides));
        M.Add(P,V::ZeroVector,C);
        if(!I)continue;
        int A=Id(I-1,J),B=Id(I-1,J+1);
        M.Face(A,B,B+Sides);
        M.Face(A,B+Sides,A+Sides);
    }
    // Close the ends even where one section is tucked into another.
    for(int J=1;J+1<Sides;++J){
        M.Face(Id(0,0),Id(0,J+1),Id(0,J));
        M.Face(Id(Rows,0),Id(Rows,J),Id(Rows,J+1));
    }
    for(int I=0;I<=Rows;++I)for(int J=0;J<Sides;++J){
        V Across=M.Points[Id(I,J+1)]-M.Points[Id(I,J-1)];
        V Along=M.Points[Id(FMath::Min(I+1,Rows),J)]-M.Points[Id(FMath::Max(I-1,0),J)];
        M.Normals[Id(I,J)]=(Across^Along).GetSafeNormal();
    }
}
struct Sample { V P; Color C; };

Color Skin(float Shade,double Flush=0)
{
    return Surface(FMath::Lerp(Dye(0xb67951),Dye(0xbf7654),float(Flush))*Shade,.85f);
}

struct Joint { V Center; double Radius; };

// Each phalanx has its own direction. Interpolate through the knuckles,
// round off the finger pad and lay the nail over the distal joint.
void Digit(Clay& M,const Joint (&Bones)[5],V WidthAxis,bool Thumb=false)
{
    auto At=[&](double T){
        T=FMath::Clamp(T,0.,4.);
        int I=FMath::Min(3,int(T));
        V A=Bones[I].Center,B=Bones[I+1].Center;
        V Da=(B-Bones[FMath::Max(0,I-1)].Center)*.5;
        V Db=(Bones[FMath::Min(4,I+2)].Center-A)*.5;
        return FMath::CubicInterp(A,Da,B,Db,T-I);
    };
    auto Radius=[&](double T){
        int I=FMath::Min(3,int(T));
        double R=FMath::Lerp(Bones[I].Radius,Bones[I+1].Radius,Ease(I,I+1,T));
        if(T>3.48)R*=FMath::Sqrt(FMath::Max(.003,1.-Sq((T-3.48)/.52)));
        return R;
    };
    auto SurfacePoint=[&](double T,double A,double Relief){
        V Axis=(At(T+.012)-At(T-.012)).GetSafeNormal();
        V High=(Axis^WidthAxis).GetSafeNormal();
        V Across=High^Axis;
        double R=Radius(T)+Relief;
        return At(T)+Across*(R*FMath::Cos(A))+High*(R*.94*FMath::Sin(A));
    };
    Loft(M,40,16,[&](int I,double A){
        double T=I*.1;
        double Fold=FMath::Exp(-Sq((T-1.91)*14))+FMath::Exp(-Sq((T-2.94)*15));
        double Knuckle=FMath::Exp(-Sq((T-2.)*4))+.53*FMath::Exp(-Sq((T-3.)*5));
        double Back=FMath::Sin(A);
        double Light=.83+.13*Back+.07*Knuckle-.18*Fold+.08*Ease(.4,1.6,T);
        return Sample{SurfacePoint(T,A,.065*Knuckle-.031*Fold),Skin(Light,.28+.56*Knuckle)};
    });
    const int Base=M.Points.Num();
    for(int I=0;I<=7;++I)for(int J=-5;J<=5;++J){
        double F=I/7.,U=J/5.;
        double T=FMath::Lerp(Thumb?3.03:3.09,3.79,F)+(.07-.16*F)*Sq(U);
        double A=UE_PI*.5+U*.68;
        auto Hue=FMath::Lerp(Dye(0xd39775),Dye(0xe9bc95),float(Ease(.76,1.,F)));
        int K=M.Add(SurfacePoint(T,A,.055),(SurfacePoint(T,A,.5)-At(T)).GetSafeNormal(),
                    Surface(Hue*float(1.-.18*Sq(U)-.18*(1.-Ease(0,.18,F))),.85f));
        if(I&&J>-5){M.Face(K-12,K-11,K);M.Face(K-12,K,K-1);}
    }
    check(M.Points.Num()==Base+88);
}

struct Anatomy
{
    double Roll;
    V Bend;
    explicit Anatomy(Grip Style)
    {
        // In a right hand the thumb lies on the negative Y side of a
        // palm facing down. Rotate the palm into the grip, then mirror.
        Roll=Style==Grip::Reach?9.:Style==Grip::Pick?39.:Style==Grip::Handle?90.:
            Style==Grip::Hay?82.:Style==Grip::Dip?23.:Style==Grip::Bite?62.:Style==Grip::Bowl?99.:
            Style==Grip::Cloth?131.:126.;
        Bend=Style==Grip::Handle?V(0,.52,-.67):Style==Grip::Reach||Style==Grip::Pick?
            V(0,.32,-.68):(Style==Grip::Bite||Style==Grip::Dip)?V(0,.48,-.4):V(0,.34,-.51);
    }
    V Turn(V P,double Fraction=1.)const
    {
        return FRotator(0,0,Roll*Fraction).RotateVector(P);
    }
    V Offset(double X)const
    {
        // The forearm approaches the wrist at an angle. The last few
        // centimetres flatten out into the back of the hand.
        double D=FMath::Max(0.,-X-3.);
        double Sweep=D<11.?D*D/22.:D-5.5;
        return V(X,0,0)+Bend*Sweep;
    }
    V Around(double X,double Width,double Depth)const
    {
        V Along=(Offset(X+.1)-Offset(X-.1)).GetSafeNormal();
        V Cross=V::UpVector^Along;
        Cross.Normalize();
        V Radius=Turn({0,Width,Depth},.64+.36*Ease(-25.,-6.,X));
        return Offset(X)+Cross*Radius.Y+(Along^Cross)*Radius.Z;
    }
};

void Forearm(Clay& M,const Anatomy& Shape)
{
    struct Profile { double X,W,H; };
    // Distances from palm centre, in cm. Allow for the heavier outer
    // muscle below the rolled shirt, the styloid and the heel of the hand.
    constexpr Profile Form[]={
        {-25,5.54,5.04},{-22,5.64,5.05},{-19,5.36,4.64},{-15,4.68,3.92},
        {-11,3.85,3.02},{-8.4,3.32,2.50},{-7.2,3.22,2.28},{-6,3.17,2.24},
        {-4.4,3.49,2.15},{-2.5,4.23,2.11},{-.2,4.56,1.98},{2.,4.54,1.77},
        {3.7,4.22,1.49},{4.56,3.77,.84},{4.86,3.37,.13}};
    constexpr int Count=UE_ARRAY_COUNT(Form)-1;
    Loft(M,Count*4,44,[&](int I,double A){
        int K=FMath::Min(Count-1,I/4);
        double F=.25*I-K,X=FMath::Lerp(Form[K].X,Form[K+1].X,F);
        auto Contour=[&](double Profile::*Field){
            auto Value=[&](int N){return Form[FMath::Clamp(N,0,Count)].*Field;};
            return FMath::CubicInterp(Value(K),.5*(Value(K+1)-Value(K-1)),
                Value(K+1),.5*(Value(K+2)-Value(K)),F);
        };
        double C=FMath::Cos(A),S=FMath::Sin(A),Palm=Ease(-6,1,X);
        double W=Contour(&Profile::W)*C*(1+.21*Palm*S*S);
        double H=Contour(&Profile::H)*S*(1+.34*Palm*C*C);
        double Muscle=FMath::Exp(-Sq((X+17)*.145));
        W-=.32*Muscle;
        H+=.34*Muscle*FMath::Cos(2*A+.15*X);
        double Tendons=Ease(-12.,-2.,X)*Ease(0.,1.35,4.9-X)*FMath::Max(0.,S);
        double Ridge=.5+.5*FMath::Cos((W*3.04+.14*X)*(.84+.16*Palm)+UE_PI);
        H+=Tendons*(.15+.25*Ease(1.,3.4,X))*Ridge*Ridge;
        H+=.19*FMath::Exp(-Sq((X+7.4)*1.6))*FMath::Max(.0,C);
        double Vein=Ease(-22.,-14.,X)*(1.-Ease(-7.,1.,X))*FMath::Exp(-Sq((W-1.12-.51*FMath::Sin(.51*X))*4.));
        H+=.088*Vein*FMath::Max(0.,S);
        double Crease=FMath::Exp(-Sq((X+5.88+.27*C)*4.))*FMath::Max(0.,-S);
        H+=.1*Crease;
        double Shade=.91+.082*S+.065*Ridge*Tendons+.04*Muscle-.08*Vein-.125*Crease;
        Shade+=.024*FMath::Sin(X*1.37+3*A)*FMath::Sin(7*A-X*.8);
        Shade*=.72+.28*Ease(-22.,-19.,X);
        V P=Shape.Around(X,W,H);
        P.X-=Palm*(.67*Sq(C)+.32*C);
        return Sample{P,Skin(Shade,.58*Ease(.4,4.2,X))};
    });
    // Soft folds with a narrow selvedge. The sleeve continues past the
    // elbow, outside the camera, even when the arm reaches forward.
    struct Fold { double X,Radius; uint32 Color; };
    constexpr Fold Shirt[]={
        {-78,10.2,0x35483e},{-49,9.7,0x465d47},{-37,8.6,0x586746},
        {-32,7.6,0x48573f},{-30.6,8.3,0x61704f},{-29.4,8.1,0x556749},
        {-28,7.4,0x44543d},{-27.4,7.1,0x374535},{-27.1,7.8,0xa48461},
        {-26.5,8.35,0xd6bc91},{-25,8.29,0xd7bb91},{-24.6,8.02,0x84694d},
        {-24.3,8.23,0xc0a37e},{-23.9,8.45,0xe3cfab},{-23.55,8.43,0x4c6870},
        {-23.21,8.4,0x3e595c},{-22.94,8.37,0xdec59f},{-22.6,8.29,0x436065},
        {-22.36,8.22,0x455e60},{-21.9,8.20,0xdfc69e},{-21.4,8.03,0xe8d5af},
        {-21.08,7.65,0xb49b73},{-21.16,6.85,0x806647},{-21.86,4.6,0x543c2e}};
    Loft(M,UE_ARRAY_COUNT(Shirt)-1,52,[&](int I,double A){
        auto R=Shirt[I];
        double Crease=.22*FMath::Cos(5*A+R.X*.22)+.16*FMath::Sin(8*A-.075*R.X);
        double X=R.X+.62*FMath::Sin(2*A+.3)+.32*FMath::Sin(4*A);
        double Size=R.Radius+Crease*(I<8?1.45:.63);
        V P=Shape.Around(X,Size*FMath::Cos(A),.89*Size*FMath::Sin(A));
        return Sample{P,Surface(Dye(R.Color,.96+.24*Crease),.1f)};
    });
}

void Fingers(Clay& M,const Anatomy& Shape,Grip Style)
{
    const bool Reach=Style==Grip::Reach;
    const bool Handle=Style==Grip::Handle||Style==Grip::Hay;
    const bool Bowl=Style==Grip::Bowl;
    const bool Cloth=Style==Grip::Cloth;
    const bool Pinch=Style==Grip::Bite||Style==Grip::Pick;
    const bool Dip=Style==Grip::Dip;
    const V Side=Shape.Turn({0,1,0});
    for(int I=0;I<4;++I){
        double Lengths[]={.96,1.,.927,.761};
        double L=Lengths[I],Y=(I-1.5)*2.08,R=1.04-.054*I;
        V Base(3.34-.67*Sq(Y/4)-.13*Y,Y,.12-.068*Y*Y);
        double Curl=Reach?.24+.058*I:Handle?1.35:Pinch?.61+.13*I:.71+.084*I;
        double Spread=Reach?Y*.185:Y*.024;
        auto Segment=[&](double Len,double Flex){
            return V(FMath::Cos(Flex),Spread,-FMath::Sin(Flex))*Len*L;
        };
        V A=Base+Segment(1.35,.02);
        V B=A+Segment(3.32,Curl*.51-.14);
        V C=B+Segment(2.42,Curl*1.09);
        V D=C+Segment(2.52,Curl*1.57);
        if(Handle){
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
        if(Bowl){
            // Trace the taper outside the ceramic, from rim to foot.
            double Z=2.77-2.02*I;
            Finger[2].Center={7.3-(1-L)*2,-1.13-.83*I,Z};
            Finger[3].Center={9.5-(1-L)*4,-2.6-1.05*I,Z-.18};
            Finger[4].Center={11.1-(1-L)*4,-4.25-1.22*I,Z-.55};
        }
        Digit(M,Finger,Side);
    }
    // Oppose the thumb to the fingers. Its nail faces out from the grip.
    V A=Shape.Turn({-3.7,-1.52,-.35});
    V B=Shape.Turn({-2.5,-3.6,-1.1});
    V C=Shape.Turn({-.32,-5.3,-1.45});
    V D=Shape.Turn({2.28,-6.32,-1.47});
    V E=Shape.Turn({4.45,-6.81,-1.43});
    if(Bowl){
        B={-2.45,.55,3.15};C={-1.64,-.71,5.15};D={.32,-1.4,6.8};E={2.65,-1.85,7.23};
    }else if(Cloth||Style==Grip::Basket){
        B={-2.44,1.18,2.42};C={-1.33,.2,4.26};D={.52,-1.7,4.86};E={2.77,-3.72,4.54};
    }else if(Handle){
        B={-2.6,-.51,3.32};C={-.76,-2.75,4.01};D={1.7,-4.7,3.47};E={3.6,-5.26,1.95};
    }else if(Dip){
        C={-.45,-5.2,.35};D={1.52,-6.,-1.13};E={2.65,-5.31,-3.15};
    }else if(Pinch){
        C={-.5,-3.12,3.44};D={1.64,-5.2,3.05};E={3.81,-6.42,1.7};
    }
    Joint Thumb[]={{A,1.08},{B,1.83},{C,1.62},{D,1.3},{E,1.12}};
    Digit(M,Thumb,V(.21,1.,Reach?.22:-.43).GetSafeNormal(),true);
}

UProceduralMeshComponent* MakeArm(AActor* Owner,UMaterialInterface* Material,USceneComponent* Eye,Grip Style,bool Left)
{
    Clay M;
    Anatomy Shape(Style);
    Forearm(M,Shape);
    Fingers(M,Shape,Style);
    if(Left){
        for(V& P:M.Points)P.Y=-P.Y;
        for(V& N:M.Normals)N.Y=-N.Y;
        for(int I=0;I<M.Indices.Num();I+=3)Swap(M.Indices[I],M.Indices[I+1]);
    }
    auto* Arm=M.Mount(Owner,Material,Eye,false,true);
    Arm->SetVisibility(false);
    return Arm;
}
}

void AWalker::MakeArms()
{
    // Cache only grips used by each hand. No mesh reconstruction per tick.
    ArmMeshes.SetNum(int(Grip::Count)*2);
    for(int I=0;I<2;++I){
        for(int J=1;J<int(Grip::Count);++J){
            Grip Style=Grip(J);
            if(I==0&&Style!=Grip::Basket&&Style!=Grip::Cloth&&Style!=Grip::Bowl)continue;
            if(I==1&&Style==Grip::Basket)continue;
            ArmMeshes[I*int(Grip::Count)+J]=MakeArm(Land->GetOwner(),Handwork,Eye,Style,I==0);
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
            if(Visible)Arm->SetRelativeLocationAndRotation(Pose.At,Pose.Facing);
            if(Arm->IsVisible()!=Visible)Arm->SetVisibility(Visible);
        }
    }
}
