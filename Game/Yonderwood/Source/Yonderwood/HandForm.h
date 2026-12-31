#pragma once
#include "Arms.h"
#include "HandSurface.h"

namespace Farm::Hands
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

constexpr int DigitRows=40,DigitSides=16,NailCount=88;
constexpr int DigitSkin=(DigitRows+1)*DigitSides;
constexpr int DigitCount=DigitSkin+NailCount;

inline bool Wraps(Grip Style)
{
    return Style==Grip::Stir||Style==Grip::Stalk||Style==Grip::Latch||Style==Grip::Handle;
}

struct Joint { V Center; double Radius; };

inline bool BlueBowl(Grip Style)
{
    return Style==Grip::Cradle||Style==Grip::Rim;
}

struct Anatomy
{
    // The open and half-closed poses bake just the digits. Keep a small
    // patch of the finished palm to match the thumb in every pose.
    struct PalmSample { V Point,Normal; Color Tint; };
    TArray<PalmSample> Thenar;
    bool Serving;
    bool Stirring;
    bool OnHandle;
    double Roll;
    double HeelOffset;
    V Bend;
    explicit Anatomy(Grip Style)
    {
        // In a right hand the thumb lies on the negative Y side of a
        // palm facing down. Rotate the palm into the grip, then mirror.
        Serving=BlueBowl(Style);
        Stirring=Style==Grip::Stir;
        OnHandle=Style==Grip::Handle;
        Roll=Style==Grip::Rim?123.:Style==Grip::Cradle?178.:
            Style==Grip::Reach?9.:Style==Grip::Pick?39.:Wraps(Style)?90.:
            Style==Grip::Hay?82.:Style==Grip::Dip?23.:Style==Grip::Bite?62.:Style==Grip::Bowl?99.:
            Style==Grip::Cloth?131.:126.;
        HeelOffset=Style==Grip::Latch?.88:0.;
        Bend=BlueBowl(Style)||Wraps(Style)||Style==Grip::Bowl?V::ZeroVector:Style==Grip::Reach||Style==Grip::Pick?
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
        // The stirring arm points almost into the camera. Broaden the
        // wrist slightly and ease down to a common scale for skin and
        // cloth before the rolled cuff, preserving its overlap.
        if(Stirring){
            const double Scale=1.+.095*Ease(3.5,6.8,-X)-.24*Ease(6.8,19.,-X);
            Width*=Scale;
            Depth*=Scale;
        }
        V Along=(Offset(X+.1)-Offset(X-.1)).GetSafeNormal();
        V Cross=V::UpVector^Along;
        Cross.Normalize();
        V Radius=Turn({0,Width,Depth},.64+.36*Ease(-25.,-6.,X));
        return Offset(X)+Cross*Radius.Y+(Along^Cross)*Radius.Z;
    }
};

// Sample the same sections on the deformed mesh during a rehearsal.
constexpr int ArmSides=44,ArmSubsteps=4,WristSection=7,PalmSection=10;
inline void Forearm(Clay& M,Anatomy& Shape)
{
    const int Start=M.Points.Num();
    struct Profile { double X,W,H; };
    // Distances from palm centre, in cm. Allow for the heavier outer
    // muscle below the rolled shirt, the styloid and the heel of the hand.
    constexpr Profile Form[]={
        {-25,5.54,5.04},{-22,5.64,5.05},{-19,5.36,4.64},{-15,4.68,3.92},
        {-11,3.85,3.02},{-8.4,3.28,2.46},{-7.2,3.12,2.20},{-6,3.05,2.10},
        {-4.4,3.49,2.15},{-2.5,4.23,2.11},{-.2,4.56,1.98},{2.,4.54,1.77},
        {3.7,4.22,1.49},{4.56,3.77,.84},{4.86,3.37,.13}};
    constexpr int Count=UE_ARRAY_COUNT(Form)-1;
    static_assert(Form[WristSection].X==-6. && Form[PalmSection].X==-.2);
    Loft(M,Count*ArmSubsteps,ArmSides,[&](int I,double A){
        int K=FMath::Min(Count-1,I/ArmSubsteps);
        double F=double(I)/ArmSubsteps-K,X=FMath::Lerp(Form[K].X,Form[K+1].X,F);
        auto Contour=[&](double Profile::*Field){
            auto Value=[&](int N){return Form[FMath::Clamp(N,0,Count)].*Field;};
            return FMath::CubicInterp(Value(K),.5*(Value(K+1)-Value(K-1)),
                Value(K+1),.5*(Value(K+2)-Value(K)),F);
        };
        double C=FMath::Cos(A),S=FMath::Sin(A),Palm=Ease(-6,1,X);
        double W=Contour(&Profile::W)*C*(1+.21*Palm*S*S);
        double H=Contour(&Profile::H)*S*(1+.34*Palm*C*C);
        if(Shape.Serving){
            // A broad wrist turning into a flatter palm. Keep some flesh
            // over the radius through pronation and the turn of the cuff.
            const double Wrist=FMath::Exp(-Sq((X+7.)*.235));
            H*=1.+.15*Wrist-.07*Palm;
            W*=1.+.062*Wrist-.055*Ease(9.,20.,-X);
        }
        double Muscle=FMath::Exp(-Sq((X+17)*.145));
        W-=.32*Muscle;
        H+=.34*Muscle*FMath::Cos(2*A+.15*X);
        // The ulnar head sits high on the little-finger side. The lower,
        // broader radial styloid projects closer to the base of the thumb.
        double Ulna=FMath::Exp(-Sq((X+7.58)*.97)-Sq((S-.44)*1.9))*Ease(.35,.85,C);
        double Radius=FMath::Exp(-Sq((X+6.29)*.88)-Sq((S-.09)*1.68))*Ease(.32,.84,-C);
        W+=.34*Ulna-.28*Radius;
        H+=.34*Ulna+.11*Radius;
        // Four extensor tendons fan out from the wrist. The middle
        // knuckle leads and the little finger sits lower and further back.
        double Back=FMath::Max(0.,S);
        double Tendons=Ease(-13.,-4.,X)*Ease(0.,1.35,4.9-X)*Back;
        double Ridge=0.,Knuckles=0.;
        if(Tendons>0.){
            constexpr double Heads[]={3.39,3.74,3.48,2.95};
            constexpr double Relief[]={.92,1.,.85,.67};
            double Fan=Ease(-8.,3.,X);
            for(int Finger=0;Finger<4;++Finger){
                double Lane=FMath::Lerp(.96*(Finger-1.5)+.24,2.06*(Finger-1.5),Fan);
                double D=W-Lane;
                Ridge+=Relief[Finger]*FMath::Exp(-Sq(D/(.42+.16*Fan)));
                Knuckles+=Relief[Finger]*FMath::Exp(-Sq(D/.82)-Sq((X-Heads[Finger])/.89));
            }
        }
        H+=Tendons*(.22*Ridge+.39*Knuckles-.23*Sq(C));
        // A shallow hollow between the thumb tendons beyond the radius.
        double Saddle=Ease(.3,.85,-C)*FMath::Exp(-Sq((X+4.28)*.71)-Sq((S-.44-.065*(X+4.28))*3.1));
        W+=.18*Saddle;
        H-=.13*Saddle;
        double Vein=Ease(-22.,-14.,X)*(1.-Ease(-7.,1.,X))*FMath::Exp(-Sq((W-1.12-.51*FMath::Sin(.51*X))*4.));
        H+=.088*Vein*FMath::Max(0.,S);
        double Crease=FMath::Exp(-Sq((X+5.88+.27*C)*4.))*FMath::Max(0.,-S);
        H+=.1*Crease;
        // Carry the base of the thumb into the heel. The web recedes
        // towards the index and the hollow lies between the two pads.
        double Inside=FMath::Max(0.,-S);
        double Heel=FMath::Exp(-Sq((X+1.83)*.36)-Sq((W+2.38)*.56))*Inside;
        double Outer=FMath::Exp(-Sq((X+1.32)*.35)-Sq((W-2.63)*.67))*Inside;
        double Hollow=FMath::Exp(-Sq((X-.37)*.44)-Sq(W*.71))*Inside;
        double Mound=FMath::Exp(-Sq((X+1.74)*.5));
        double Web=FMath::Exp(-Sq((X-1.48)*.73));
        W-=Ease(.43,.96,-C)*(.66*Mound-.31*Web);
        // Curve the thumb pad into the heel, fading before the fingers.
        double Fold=Inside*Ease(-5.7,-3.5,X)*Ease(.15,2.,2.2-X)
            *FMath::Exp(-Sq((W+.67+.17*Sq(X+.9))*1.85));
        H+=.115*Fold;
        H+=.3*Hollow-.83*Heel-.32*Outer;
        double Shade=.9+.07*Heel+.082*S+.04*Muscle-.08*Vein-.125*Crease;
        Shade+=.055*Ulna+.04*Radius+.043*Outer-.065*Hollow;
        Shade+=.07*Knuckles*Tendons-.12*Saddle-.14*Fold;
        if(Shape.OnHandle){
            // Carry the forearm into a fuller wrist and thumb pad. Taper
            // the underside first so the grip still seats against the bar.
            const double Wrist=Ease(-15.,-6.,X);
            const double Pad=1.-Ease(-1.,2.,X);
            const double Dorsal=1.-Ease(.5,4.56,X);
            const double Fullness=Wrist*FMath::Lerp(Pad,Dorsal,Ease(-.75,0.,S));
            W*=1.+Fullness*(.09-.03*Palm);
            H*=1.+Fullness*(.12-.04*Palm);
            H+=.16*Knuckles*Tendons;
            Shade+=.05*Knuckles*Tendons;
        }
        // Separate tendon crests from the valleys, fading at the wrist.
        Shade+=Tendons*(.175*Ridge-.048);
        // Shade only the recess on the thumb side of the palm.
        Shade-=.16*Web*Ease(.54,.92,-C)*Ease(-.3,.38,-S);
        Shade*=.72+.28*Ease(-22.,-19.,X);
        if(Shape.Stirring)Shade*=1.-.06*Ease(5.,13.,-X);
        V P=Shape.Around(X,W,H);
        P.Y+=Shape.HeelOffset*Palm;
        P.X-=Palm*(.67*Sq(C)+.32*C);
        return Sample{P,ArmColor(X,A,W,H,Shade,.42*Ease(.4,4.2,X)+.46*Knuckles*Tendons+.23*Fold)};
    });
    const V Radial=Shape.Turn({0,-1,0});
    for(int K=Start;K<M.Points.Num();++K){
        const V P=M.Points[K];
        if(P.X>=-5.7&&P.X<=2.6&&(P|Radial)>0.)
            Shape.Thenar.Add({P,M.Normals[K],M.Colors[K]});
    }
}

// Match the light and colour on either side of the overlap. Weight the
// neighbouring palm samples so moving a joint past a ring stays continuous.
inline void BlendThumbRoot(Clay& M,int Start,const Anatomy& Shape)
{
    for(int I=0;I<DigitSkin;++I){
        double Root=1.-Ease(1.7,2.7,4.*(I/DigitSides)/DigitRows);
        if(Root==0.)break;
        int K=Start+I;
        V N=V::ZeroVector;
        Color C(0,0,0,0);
        double Weight=0.,Nearest=1.;
        for(const auto& Skin:Shape.Thenar){
            double D2=(M.Points[K]-Skin.Point).SizeSquared();
            if(D2>=1.)continue;
            double W=Sq(1.-D2);
            N+=Skin.Normal*W;
            C+=Skin.Tint*float(W);
            Nearest=FMath::Min(Nearest,D2);
            Weight+=W;
        }
        if(Weight<=0.)continue;
        double Blend=Root*(1.-Ease(.12,1.,Nearest));
        M.Normals[K]=FMath::Lerp(M.Normals[K],N.GetSafeNormal(),Blend).GetSafeNormal();
        M.Colors[K]=FMath::Lerp(M.Colors[K],C*float(1./Weight),float(Blend));
    }
}

// Each phalanx has its own direction. Keep the contact strip on the
// underside of the distal pad and shape the skin and nail together.
inline void Digit(Clay& M,const Joint (&Bones)[5],V WidthAxis,const Anatomy* Thumb=nullptr)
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
    // The outer edges of the index and little finger have no neighbour.
    // WidthAxis and the root rotate together, before mirroring either hand.
    const double RootLane=Bones[0].Center|WidthAxis;
    auto SkinPoint=[&](double T,double A,double F=-1.,double U=0.){
        V Axis=(At(T+.012)-At(T-.012)).GetSafeNormal();
        V High=(Axis^WidthAxis).GetSafeNormal();
        V Across=High^Axis;
        double Side=FMath::Cos(A),Back=FMath::Sin(A);
        double Flex=Ease(.04,.82,-Back);
        double Fold=Flex*(FMath::Exp(-Sq((T-1.91)*14))+FMath::Exp(-Sq((T-2.94)*15)));
        double Knuckle=FMath::Exp(-Sq((T-2.)*4))+.53*FMath::Exp(-Sq((T-3.)*5));
        double Pad=FMath::Max(0.,-Back)*Ease(2.82,3.52,T);
        double R=Radius(T)+.094*Knuckle-.048*Fold+.046*Pad;
        double Root=Thumb?.16*(1.-Ease(1.,2.55,T)):0.;
        double Waist=.115*FMath::Exp(-Sq((T-1.5)*3.4))+.094*FMath::Exp(-Sq((T-2.5)*3.6));
        double Tip=Ease(3.,3.45,T);
        double Free=1.-Ease(3.,3.4,T)*(1.-Ease(0.,.48,Back));
        double Flat=(.065+.115*Tip)*Sq(FMath::Max(0.,Back));
        double Width=R*(1.-Free*(Root+Waist+.065*Tip-.11*Sq(Back)));
        double Height=.94*R*(1.-Free*(Root+.63*Waist+Flat-.1*Sq(Side)));
        V P=At(T)+Across*(Width*Side)+High*(Height*Back);
        if(F>=0.){
            double Lift=.024+.038*(1.-Sq(U))+.009*F;
            return Sample{P+High*Lift,NailColor(F,U,Thumb!=nullptr)};
        }
        double Light=.8+.105*Back+.09*Knuckle-.19*Fold+.08*Ease(.4,1.6,T);
        Light+=.12*Pad;
        // Colours stay fixed during release. Occlude the interdigital web
        // and the underside of the finger root, never the moving contact pad.
        if(!Thumb){
            const bool Exposed=FMath::Abs(RootLane)>2.1&&Side*RootLane>0.;
            Light-=((Exposed?0.:.21*Sq(Side))+.12*Flex)*(1.-Ease(.61,1.55,T));
        }
        return Sample{P,DigitColor(T,A,Thumb!=nullptr,Light,.22+.61*Knuckle+.5*Pad)};
    };
    const int Start=M.Points.Num();
    Loft(M,DigitRows,DigitSides,[&](int I,double A){return SkinPoint(I*4./DigitRows,A);});
    if(Thumb)BlendThumbRoot(M,Start,*Thumb);

    // Round the cuticle and free corners. Sample the flatter nail bed
    // and take the normals from the actual plate, including its tip.
    const int Base=M.Points.Num();
    for(int I=0;I<=7;++I)for(int J=-5;J<=5;++J){
        double F=I/7.,U=J/5.;
        double T=FMath::Lerp(Thumb?3.075:3.12,3.8,F)+(.11-.185*F)*Sq(U);
        double A=UE_PI*.5+U*(Thumb?.84:.78);
        auto [P,C]=SkinPoint(T,A,F,U);
        int K=M.Add(P,V::ZeroVector,C);
        if(I&&J>-5){M.Face(K-12,K-11,K);M.Face(K-12,K,K-1);}
    }
    check(M.Points.Num()==Base+NailCount);
    for(int I=0;I<=7;++I)for(int J=0;J<=10;++J){
        int K=Base+11*I+J;
        V Across=M.Points[J==10?K:K+1]-M.Points[J==0?K:K-1];
        V Along=M.Points[I==7?K:K+11]-M.Points[I==0?K:K-11];
        M.Normals[K]=(Across^Along).GetSafeNormal();
    }
}
}
