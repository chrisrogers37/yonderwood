#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace Miller
{
// Model facing +X, then turn the whole bench and figure south.
const V Neck(8,0,152),Knot(51,0,114);
constexpr double EyeHeight=8;
V Elbow(double Side){return {18,28*Side,108};}
double Bell(double X,double Width){return FMath::Exp(-Sq(X/Width));}

template<class Shape,class Tint>
void Cloth(Clay& M,int W,int H,Shape At,Tint Paint)
{
    for(int J=0;J<=H;++J)for(int I=0;I<=W;++I){
        double U=double(I)/W,T=double(J)/H;
        V Along=At(FMath::Min(U+.001,1.),T)-At(FMath::Max(U-.001,0.),T);
        V Up=At(U,FMath::Min(T+.001,1.))-At(U,FMath::Max(T-.001,0.));
        V P=At(U,T);
        int K=M.Add(P,(Along^Up).GetSafeNormal(1.e-18,V::UpVector),Paint(P,U,T));
        if(I&&J){
            int A=K-W-2;
            M.Face(A,A+1,K);M.Face(A,K,K-1);
        }
    }
}

// Fine tapered strokes for the brows, crow's feet and swept silver hair.
template<class Curve>
void Wisp(Clay& M,Curve At,double Radius,uint32 Tone)
{
    Cloth(M,8,16,[&](double U,double T){
        V Axis=(At(T+.001)-At(T-.001)).GetSafeNormal();
        V Across=(Axis^V(1,0,0)).GetSafeNormal();
        double A=2*UE_PI*U;
        return At(T)+(Across*FMath::Cos(A)+(Axis^Across)*FMath::Sin(A)*.78)
            *(Radius*(.045+.955*FMath::Sin(T*UE_PI)));
    },[=](V,double U,double){return Dye(Tone,float(1+.15*FMath::Cos(17*U)));});
}

// The face and the smaller features share the same cheek and brow relief.
double Width(double Z){return 9.8-3.4*Bell(Z+5.8,3.25)-1.8*Bell(Z-19,3.4);}
V FacePoint(double Y,double Z,double Lift=0)
{
    double A=FMath::Abs(Y),D=FMath::Sqrt(FMath::Max(0.,1-Sq(Y/Width(Z))));
    double Nose=1.82*Bell(Y,1.27)*Bell(Z-6.3,4.3)+2.47*Bell(Y,1.54)*Bell(Z-4.29,1.46)
        +1.25*Bell(A-1.51,.68)*Bell(Z-4.12,.8);
    double Plane=1.17*Bell(A-5.19,2.18)*Bell(Z-5,2.34)
        +.68*Bell(A-3.5,2.9)*Bell(Z-10,1.66)-.63*Bell(A-3.5,2.1)*Bell(Z-8,1.26)
        +1.2*Bell(Y,5.1)*Bell(Z-.37,3.15)-.61*Bell(A-3.84+.27*Z,.49)*Bell(Z-1,2.6)
        +1.36*Bell(Y,4)*Bell(Z+3.55,1.5);
    return {(10.44-Bell(Z-18,3.6))*D+(Nose+Plane)*Ease(0,.5,D)+Lift,Y,Z};
}

void Portrait(Clay& Head,Clay& Eyes,Clay& Light)
{
    Cloth(Head,156,108,[](double U,double T){
        double Z=-5.5+23*T,A=(U-.5)*2*UE_PI;
        A-=.33*FMath::Sin(A);
        double Y=Width(Z)*FMath::Sin(A);
        return FMath::Cos(A)>0?FacePoint(Y,Z):V((11-5*Bell(Z+5,6))*FMath::Cos(A),Y,Z);
    },[](V P,double,double){
        double A=FMath::Abs(P.Y),Z=P.Z;
        double Red=.69*Bell(A-5.7,2.45)*Bell(Z-5.2,2.1)+.67*Bell(A,2.2)*Bell(Z-4,1.4);
        double Shade=.42*Bell(A-3.83,2.8)*Bell(Z-8.46,1.62)+.29*Ease(12,17,Z);
        Color Skin=FMath::Lerp(Dye(0xd3966c),Dye(0xbd5841),float(Red));
        return FMath::Lerp(Skin,Dye(0x847568),float(.56*Ease(-1,-4.5,Z)))*float(1-Shade);
    });
    Head.Egg({2.6,0,-4.9},{8.87,6.98,1.72},Dye(0x98715a),24,12);
    for(int I=0;I<2;++I)
        Wisp(Head,[&](double T){
            double Y=10*T-5;
            return FacePoint(Y,12.3+1.36*I-.02*Y*Y+.09*FMath::Sin(Y),.05);
        },.081,0xaa674b);
    for(double S:{-1.,1.}){
        Head.Egg({.61,9.68*S,5.67},{1.78,1.76,3.44},Dye(0xbe7651),18,13);
        Head.Egg({1.7,10.31*S,5.87},{.93,.87,2.22},Dye(0x9f5338),16,10);
        Wisp(Head,[&](double T){return FacePoint(S*(.72+1.19*T),3.54+.25*FMath::Sin(T*UE_PI),.1);},.2,0x6b3228);
        for(int I=0;I<3;++I)
            Wisp(Head,[&](double T){return FacePoint(S*(5.2+2*T),7.68+T*(.45*I-.8),.05);},.071,0x99573f);
        Wisp(Head,[&](double T){return FacePoint(S*(2.47+3*T),6.86-.28*FMath::Sin(T*UE_PI),.04);},.097,0xad6648);
        Wisp(Head,[&](double T){
            return FacePoint(S*(1.11+6.29*T),10.14+.62*FMath::Sin(UE_PI*T)-.56*T+.23*S,.24);
        },.62,0x564c43);
        Wisp(Head,[&](double T){
            return FacePoint(S*(1.11+6.29*T),10.41+.62*FMath::Sin(UE_PI*T)-.56*T+.23*S,.56);
        },.22,0xb5afa0);
        auto Lid=[&](double U,double T){
            double A=2*U-1,K=1-A*A;
            V P=FacePoint(3.76*S+1.76*A,EyeHeight+K*(1.46*T-.66)-.095*S*A,.14+.49*K*(1-.54*Sq(2*T-1)));
            P.Z-=EyeHeight;
            return P;
        };
        Cloth(Eyes,46,20,Lid,[&](V P,double,double T){
            double R=FMath::Sqrt(Sq(P.Y-3.67*S)+Sq(P.Z-.12));
            Color Iris=FMath::Lerp(Dye(0x18161a),Dye(0x53665c),float(Ease(.44,.61,R)));
            Iris=FMath::Lerp(Iris,Dye(0x302c29),float(Ease(.68,.83,R)));
            return FMath::Lerp(Iris,Dye(0xeddac1),float(Ease(.84,.95,R)))*float(1-.43*Ease(.63,1,T));
        });
        Wisp(Eyes,[&](double T){return Lid(T,1)+V(.04,0,.18);},.28,0xaf6647);
        Wisp(Eyes,[&](double T){return Lid(T,1)+V(.15,0,0);},.119,0x37221b);
        Wisp(Eyes,[&](double T){return Lid(T,0)+V(.02,0,-.13);},.18,0xc8825d);
        Light.Egg(Lid(.43,.71)+V(.11,0,0),{.07,.153,.14},Dye(0xfff7df,1.4),10,7);
        // A drooping moustache with the merest upturn at one corner.
        auto Whisker=[&](double T){
            return FacePoint(S*(.04+4.89*T),2.39+.15*FMath::Sin(UE_PI*T)-1.78*T*T+.19*S*T,.41);
        };
        Wisp(Head,Whisker,1.03,0x918778);
        for(int I=-2;I<=2;++I)
            Wisp(Head,[&](double T){return Whisker(T)+V(.77,0,I*.29)*FMath::Sin(T*UE_PI);},
                .14,I==1?0xf3e4cb:0xc9bfab);
    }
    auto Mouth=[](double T){
        double Y=2*T-1;
        return FacePoint(3.64*Y,.43+.43*Y*Y+.18*Y,.16);
    };
    Wisp(Head,[&](double T){return Mouth(T)-V(0,0,.29);},.33,0xb9654c);
    Wisp(Head,Mouth,.18,0x652d23);

    // Receding temples, combed-back waves and longer hair at the nape.
    Head.Egg({-1,0,12},{10.6,10.01,9.3},Dye(0x918c82),36,22);
    Cloth(Head,184,34,[](double U,double T){
        double A=2*UE_PI*U,C=FMath::Cos(A),B=A+.27*T;
        double Edge=1.17+.85*(1-C)-.07*FMath::Cos(3*A);
        double Roll=Edge*(1-T),R=FMath::Sin(Roll)*(1+.029*FMath::Cos(18*A-6*T));
        return V(-.98+13.14*R*FMath::Cos(B),11.16*R*FMath::Sin(B),11+11.21*FMath::Cos(Roll));
    },[](V,double U,double T){
        double A=2*UE_PI*U;
        return Dye(0xc2bfb4,float((.69+.31*Ease(0,.36,T))*(1+.24*FMath::Cos(18*A-6*T)+.14*FMath::Sin(73*A-12*T))));
    });
    for(double S:{-1.,1.})for(int I=0;I<5;++I)
        Wisp(Head,[&](double T){
            double A=1.1+.19*I+.32*FMath::Sin(UE_PI*T);
            return V(11.5*FMath::Cos(A),10.28*S*FMath::Sin(A),16-13*T+.4*I);
        },1.04,I%2?0xaaa69d:0xd1ccc2);
}

void WorkClothes(Clay& M)
{
    const Color Linen=Dye(0xb36139),Fold=Dye(0xcf8150),Wool=Dye(0x49413b),Boot=Dye(0x553423);
    M.Egg({-2,0,92},{15.8,20.6,16},Wool,26,18);
    M.Egg({2,0,120},{17.4,23.6,29.4},Linen,36,24,FRotator(-7,0,0));
    M.Egg({2,0,136},{15.7,26.3,11.1},Linen,36,16);
    M.Rod({4,0,141},{6,0,148},10.4,8.92,Fold,26);
    // The blue work apron hangs from shoulder straps. Broad flour streaks
    // catch in the folds where he wipes his hands.
    auto Apron=[](double U,double T){
        double Y=(2*U-1)*(24-9*Ease(.55,1,T));
        double X=19.8+.84*FMath::Sin(.53*Y+T*4)-.012*Y*Y-.05*Y*Y*Ease(.61,1,T)*.28;
        return V(X+2.3*Bell(T-.82,.23),Y,57+76*T+.74*FMath::Sin(.36*Y));
    };
    Cloth(M,58,64,Apron,[](V P,double U,double T){
        double Stain=Bell(P.Y+8-6*T,6)*Bell(P.Z-117,9)+Bell(P.Y-10,5)*Bell(P.Z-83,15);
        double Dust=Stain*(.33+.13*FMath::Cos(24*U+P.Z)+.14*FMath::Sin(P.Y*2.9));
        return FMath::Lerp(Dye(0x344d5b),Dye(0xeee1c5),float(Dust));
    });
    for(double S:{-1.,1.}){
        V Foot(3*S,15*S,0),Knee(4,13*S,51);
        M.Rod({-2,10*S,92},Knee,11.5,9.38,Wool,18);
        M.Egg(Knee,{9.54,9.44,10.32},Wool,18,12);
        M.Rod(Knee,Foot+V(0,0,22),9.34,7.46,Wool,18);
        M.Rod(Foot+V(0,0,7),Foot+V(0,0,32),7.04,8.66,Boot,18);
        M.Rod(Foot+V(0,0,28),Foot+V(0,0,33),8.89,9.03,Dye(0x754a32),18);
        M.Egg(Foot+V(4,0,7),{13.7,7.36,6.74},Boot,24,12,FRotator(0,S*9,0));
        M.Egg(Foot+V(4,0,2),{13.95,7.47,2.2},Dye(0x33261f),24,10,FRotator(0,S*9,0));

        V Stud=Apron(.5+.39*S,.954),Crest(2,12*S,146);
        M.Rod(Stud,Crest,2.32,2.64,Dye(0x453026),14);
        M.Rod(Crest,{-12,12*S,118},2.62,2.48,Dye(0x453026),14);
        M.Egg(Stud+V(2,0,0),{.85,1.26,1.26},Dye(0xd5a057),14,9);
        V Arm(3,21*S,136),End=Elbow(S),Axis=(Arm-End).GetSafeNormal();
        M.Egg(Arm,{10.88,10.4,10.38},Linen,24,16);
        M.Rod(End,Arm,8.31,10.32,Linen,22);
        M.Egg(End,{8.27,8.27,8.56},Linen,20,14);
        for(int I=0;I<3;++I)
            M.Rod(End+Axis*(2*I),End+Axis*(2*I+2.1),9.02,9.39,I==1?Linen:Fold,24);
    }
    M.Finish(.1f);
    M.Rod({6,0,147},Neck+V(0,0,5),7.79,6.09,Dye(0xae6947),24);
}

void Grip(Clay& M,double S)
{
    const Color Skin=Dye(0xc68056),Flour=Dye(0xd99e76);
    V Wrist(39,15*S,113);
    M.Rod(Elbow(S),Wrist,5.96,3.51,Skin,22);
    M.Egg(Wrist,{4.22,3.54,3.58},Skin,18,12);
    M.Egg({43,12.4*S,113},{6.66,3.65,4.36},Skin,22,14,FRotator(0,-32*S,0));
    for(int I=0;I<4;++I){
        double Z=115.54-I*1.93;
        V Root(46,11.2*S,Z),Bend(50.41-.32*I,9.03*S,Z-.15);
        V Tip(50.12-.57*I,(5.83+.52*I)*S,Z-.8);
        M.Rod(Root,Bend,1.22,1.01,Skin,12);
        M.Egg(Bend,V(1.05),Flour,12,8);
        M.Rod(Bend,Tip,1.02,.85,Flour,12);
        M.Egg(Tip,V(.88),Flour,12,8);
        M.Egg(Tip+V(.77,.51*S,.17),{.25,1.02,.57},Dye(0xe8ba95),11,7,FRotator(0,-9*S,0));
    }
    V Thumb(43,8*S,117),Pinch(48.39,5.94*S,115.67);
    M.Rod(Wrist,Thumb,2.56,1.74,Skin,17);
    M.Egg(Thumb,V(1.76),Skin,16,10);
    M.Rod(Thumb,Pinch,1.69,1.24,Flour,15);
    M.Egg(Pinch,V(1.26),Flour,15,10);
    M.Egg(Pinch+V(-.45,0,1.04),{1.32,.76,.32},Dye(0xe6b28e),14,8,FRotator(-14,-25*S,0));
    for(V& P:M.Points)P-=Elbow(S);
}

void Trestle(Clay& M)
{
    M.Joinery=true;
    for(int I=-1;I<=1;++I)
        EasedBoard(M,{48+I*16.,0,62},{0,64,0},{7.94,0,0},6,Dye(I==0?0x9d6034:0xad7446));
    for(double S:{-1.,1.}){
        M.Box({48,S*49,55},{46,9,8},Dye(0x78432b));
        for(double D:{-1.,1.}){
            M.Box({48+16*D,49*S,27},{8,9,56},Dye(0x865234),FRotator(4*D,0,0));
            M.Egg({48+16*D,49*S,65},{1.05,1.05,.21},Dye(0x5b3724));
        }
    }
    M.Box({48,0,21},{7,112,9},Dye(0x734227));
    for(double S:{-1.,1.})M.Box({48,S*49,21},{37,7,9},Dye(0x915931));
}

void FlourSack(Clay& M)
{
    // Gather the linen over a bulging base. Two faded mill stripes follow
    // the pleats right round the turned-in rim.
    struct Ring {double Z,Radius;};
    constexpr Ring Rings[]={{64.9,13},{65.9,16},{69,18},{78,19.2},{91,17.96},{99,15.2},
        {106,10.8},{110,6.8},{113,4.71},{115,4.53},{120,7.8},{123,8.8},{123,8.24},{115,3.98},{114,0}};
    constexpr int Rows=UE_ARRAY_COUNT(Rings)-1;
    Cloth(M,100,Rows*3,[&](double U,double T){
        int J=FMath::Min(int(T*Rows),Rows-1);
        double A=2*UE_PI*U,F=T*Rows-J;
        double Z=FMath::Lerp(Rings[J].Z,Rings[J+1].Z,F);
        double Fold=FMath::Sin(9*A+.075*Z)+.41*FMath::Cos(17*A+.2*Z);
        double R=FMath::Lerp(Rings[J].Radius,Rings[J+1].Radius,F)*(1+Fold*(.032+.074*Ease(98,123,Z)));
        return V(46+.93*R*FMath::Cos(A),R*FMath::Sin(A),Z+1.43*Fold*Ease(116,123,Z));
    },[](V P,double,double T){
        double Line=FMath::Abs(P.Z-85);
        return Dye(Line<2.2||FMath::Abs(Line-4.7)<.88?0x97523d:0xe1cb9f,float((.69+.31*Ease(65,78,P.Z))*(1-.72*Ease(.8,1,T))));
    });
    M.Finish(.1f);
    for(int I=0;I<64;++I){
        double A=4*UE_PI*I/64,B=A+4*UE_PI/64;
        auto Wrap=[](double Angle){
            return V(46+4.99*FMath::Cos(Angle),5.32*FMath::Sin(Angle),113.08+.141*Angle);
        };
        M.Rod(Wrap(A),Wrap(B),.57,.57,Dye(I%2?0x893522:0xb4552f));
    }
    for(int I=-1;I<=1;++I)
        M.Egg(Knot+V(.74,.95*I,.23*I),{1.21,.86,1.51},Dye(I?0xa74d2d:0x752c20),14,9,FRotator(0,0,I*31));

    // A few brushed-aside ears of grain and the kernels they've shed.
    FRandomStream G(375);
    for(int I=0;I<5;++I){
        V A(35.+4*I,51,65.62),B(56+I*2.,24+I*3.,66.03),D=(B-A).GetSafeNormal();
        M.Rod(A,B,.23,.18,Dye(0xca8c38));
        for(int J=0;J<12;++J){
            V P=B-D*(J*.83)+V(.67,.45,0)*(J%2?1.:-1.);
            M.Egg(P,{1.49,.58,.59},Dye(J%2?0xe9b453:0xd69439),10,6,FRotator(0,D.Rotation().Yaw+(J%2?19:-19),0));
        }
    }
    for(int I=0;I<58;++I)
        M.Egg({G.FRandRange(32,68),G.FRandRange(21,51),65.28},{.61,.32,.33},Dye(0xe7b862),8,5,FRotator(0,G.FRandRange(-90,90),0));
}

const TCHAR* ArmKey(double S){return S<0?TEXT("FergusRight"):TEXT("FergusLeft");}
const TCHAR* CordKey(double S){return S<0?TEXT("TwineRight"):TEXT("TwineLeft");}
}

void AWalker::PrepareFergus()
{
    using namespace Miller;
    auto* LandOwner=Land->GetOwner();
    V Yard=FergusSpot()-V(0,0,124);
    Clay Bench,Clothes,Sack,Head,Eyes,Light;
    Trestle(Bench);
    auto* Base=Bench.Mount(LandOwner,Grain,Land);
    Base->SetRelativeLocationAndRotation(Yard,FRotator(0,-90,0));
    Map.Block(XY(Yard)-Point(0,48),128,50);
    Map.Block(XY(Yard),60,46);
    WorkClothes(Clothes);
    Clothes.Mount(LandOwner,Handwork,Base,true,true);
    FlourSack(Sack);
    Sack.Mount(LandOwner,Handwork,Base,true,true);

    Portrait(Head,Eyes,Light);
    auto* Joint=Head.Mount(LandOwner,Lit,Base);
    Joint->SetRelativeLocation(Neck);
    Parts.Add(TEXT("FergusHead"),Joint);
    auto* Lids=Eyes.Mount(LandOwner,Lit,Joint,false);
    Lids->SetRelativeLocation({0,0,Miller::EyeHeight});
    Parts.Add(TEXT("FergusEyes"),Lids);
    Light.Mount(LandOwner,Glow,Lids,false);
    for(double S:{-1.,1.}){
        Clay Arm,Cord;
        Miller::Grip(Arm,S);
        auto* Hand=Arm.Mount(LandOwner,Handwork,Base,true,true);
        Hand->SetRelativeLocation(Elbow(S));
        Parts.Add(ArmKey(S),Hand);
        V End(0,0,0);
        for(int I=1;I<=18;++I){
            V Next(.025*I*I-.68,S*I,.21-.046*Sq(FMath::Max(0,I-11)));
            Cord.Rod(End,Next,.46,.46,Dye(I%2?0x923d29:0xb4532c));
            End=Next;
        }
        auto* Tail=Cord.Mount(LandOwner,Lit,Base);
        Tail->SetRelativeLocation(Knot);
        Parts.Add(CordKey(S),Tail);
    }
}

void AWalker::ShowFergus()
{
    using namespace Miller;
    double T=Day.Time,Tie=Day.Mill.Tie(),Look=Day.Mill.Attention();
    V Visitor=Position+V(0,0,Day.Stance)-FergusSpot();
    FRotator Aim=V(-Visitor.Y-Neck.X,Visitor.X,Visitor.Z+124-Neck.Z-Miller::EyeHeight).Rotation();
    double Pitch=FMath::Lerp(-36.,FMath::Clamp(Aim.Pitch,-18.,20.),Look);
    double Yaw=FMath::Lerp(-3.,FMath::Clamp(Aim.Yaw,-55.,55.),Look);
    Parts.FindChecked(TEXT("FergusHead"))->SetRelativeRotation(
        FRotator(Pitch+1.18*FMath::Sin(T*1.71),Yaw+.93*FMath::Sin(T*1.38),-3.3*Look));
    double Blink=FMath::Abs(FMath::Fmod(T+.18*FMath::Sin(1.9*T),4.9)-3.88);
    Parts.FindChecked(TEXT("FergusEyes"))->SetRelativeScale3D(
        {1,1,(.72+.28*Look)*(.06+.94*Ease(.018,.14,Blink))});

    // Work one end over the other, pull both taut, then drop the free ends
    // before the hands settle clear of the sack. Each elbow stays planted.
    double Pull=Ease(.4,.73,Tie),Release=Ease(.74,1,Tie);
    double Twist=(1-Pull)*FMath::Sin(3.81*T);
    for(double S:{-1.,1.}){
        double Spread=2.4*Twist+12*Pull+18*Release;
        double Lift=3.1*S*Twist+3*Pull-16*Release;
        Parts.FindChecked(ArmKey(S))->SetRelativeRotation(FRotator(Lift,S*Spread,0));
        double Drop=Ease(.76,.96,Tie);
        Parts.FindChecked(CordKey(S))->SetRelativeRotation(
            FRotator(0,-S*31*Drop,-15*Twist-6*S*Pull+61*S*Drop));
    }
}
