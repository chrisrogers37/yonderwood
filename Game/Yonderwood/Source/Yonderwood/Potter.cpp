#include "Evening.h"
#include "Clay.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
// The seated figure faces local X. Rotate the whole assembly onto the path.
const V KilnYard=AWalker::PotterYard();
const V Neck(-13,0,111);
const V ElbowAxis(-7,0,74);
constexpr double WheelX=24, EyeLine=9;

double Soft(double X,double Span){return FMath::Exp(-Sq(X/Span));}

// Sample a curved surface and light it using the slope of the same surface.
template<class Shape,class Paint>
void Patch(Clay& M,int Across,int Up,Shape At,Paint Tint)
{
    for(int J=0;J<=Up;++J)for(int I=0;I<=Across;++I){
        double U=I/double(Across),T=J/double(Up);
        V Side=At(FMath::Min(1.,U+.002),T)-At(FMath::Max(0.,U-.002),T);
        V Rise=At(U,FMath::Min(1.,T+.002))-At(U,FMath::Max(0.,T-.002));
        V P=At(U,T);
        int K=M.Add(P,(Side^Rise).GetSafeNormal(1.e-18,V(1,0,0)),Tint(P,U,T));
        if(I&&J){
            int A=K-Across-2;
            M.Face(A,A+1,K);M.Face(A,K,K-1);
        }
    }
}

// Taper a lock of hair, a crease or an eyelid down to its two ends.
template<class Curve>
void Trace(Clay& M,Curve At,double Radius,Color Tint)
{
    auto Strand=[&](double U,double T){
        V Axis=(At(T+.001)-At(T-.001)).GetSafeNormal();
        V Side=(Axis^V(1,0,0)).GetSafeNormal();
        double A=U*2*UE_PI;
        return At(T)+(Side*FMath::Cos(A)+(Axis^Side)*FMath::Sin(A)*.72)
            *(Radius*(.055+.945*FMath::Sin(T*UE_PI)));
    };
    Patch(M,10,24,Strand,[&](V,double U,double){return Tint*float(.94+.14*FMath::Sin(21*U));});
}

// Cross-sections from a broad chin into the forehead. Project the smaller
// features onto this surface so the smile follows both cheeks in profile.
double Breadth(double Z){return 10.2-.97*Soft(Z,4.2)-5*Soft(Z+6.5,2.2);}

double Relief(double Y,double Z)
{
    double A=FMath::Abs(Y);
    double Nose=1.5*Soft(Y,1.19)*Soft(Z-7.6,4.1)+2.85*Soft(Y,1.53)*Soft(Z-5.3,1.36)
        +1.2*Soft(A-1.56,.77)*Soft(Z-4.9,.78);
    double Cheek=1.18*Soft(A-5.5,2.45)*Soft(Z-6,2.43);
    double Brow=.63*Soft(A-3.8,2.66)*Soft(Z-11,1.3)-.5*Soft(A-4,2.2)*Soft(Z-9,1.24);
    return Nose+Cheek+Brow+.94*Soft(Y,5.7)*Soft(Z-.2,4.6)
        -.32*Soft(A-3.97,.53)*Soft(Z-2.54,1.5);
}

V Feature(double Y,double Z,double Extra=0)
{
    double D=FMath::Sqrt(FMath::Max(0.,1-Sq(Y/Breadth(Z))));
    return {10.9*D+Relief(Y,Z)*Ease(0,.4,D)+Extra,Y,Z};
}

void Face(Clay& Head)
{
    auto Skin=[](double U,double T){
        double Z=-6+T*25,A=(U-.5)*2*UE_PI;
        A-=.36*FMath::Sin(A);
        double Y=Breadth(Z)*FMath::Sin(A);
        if(FMath::Cos(A)>0)return Feature(Y,Z);
        return V((12.-7*Soft(Z+6,5))*FMath::Cos(A),Y,Z);
    };
    Patch(Head,172,112,Skin,[](V P,double U,double){
        double A=FMath::Abs(P.Y),Z=P.Z;
        double Flush=.68*Soft(A-5.9,2.5)*Soft(Z-6,2.3)+.55*Soft(A,2)*Soft(Z-5,1.4);
        Color C=FMath::Lerp(Dye(0xd69469),Dye(0xbf5843),float(Flush));
        C*=float(1-.38*Soft(A-4,3)*Soft(Z-9.6,1.56)-.28*Ease(13,17,Z));
        double Edge=-.2+6*Ease(3.4,10.3,A)+6*Ease(8.6,10.2,A);
        double Grain=.14*FMath::Cos(431*U+.51*Z)+.08*FMath::Sin(624*U+Z);
        double Beard=Ease(Edge+1,Edge-.75,Z+Grain);
        return FMath::Lerp(C,Dye(0x643726,float(.85+Grain)),float(Beard));
    });
    Head.Egg({0,0,-5.1},{5.5,5.7,1.98},Dye(0x593325),24,12);
    for(double S:{-1.,1.}){
        Head.Egg({-.12,S*9.83,6.45},{1.96,1.72,3.23},Dye(0xc37c58),18,12);
        Head.Egg({.84,S*10.66,6.65},{1.23,.87,2.1},Dye(0xa75e45),16,10);
        Trace(Head,[&](double T){
            return Feature(S*(1.54+5.9*T),11.24+.85*FMath::Sin(UE_PI*T)-.67*T+.17*S,.19);
        },.49,Dye(0x492719));
        Trace(Head,[&](double T){
            return Feature(S*(.78+1.06*T),4.62+.22*FMath::Sin(UE_PI*T),.09);
        },.15,Dye(0x75392d));
        Trace(Head,[&](double T){
            return Feature(S*(.03+4.03*T),3.12+.39*FMath::Sin(UE_PI*T)-1.11*T*T,.18);
        },.65,Dye(0x613323));
        for(int I=0;I<3;++I)
            Trace(Head,[&](double T){
                return Feature(S*(.24+3.54*T),3.08+.23*(I-1)+.32*FMath::Sin(UE_PI*T)-T*T,.62*FMath::Sin(UE_PI*T));
            },.067,Dye(0x895138));
        Trace(Head,[&](double T){
            return Feature(S*(5.43+1.57*T),8.84-.26*FMath::Sin(UE_PI*T),.04);
        },.068,Dye(0xa35a41));
    }
    auto Smile=[](double U,double T){
        double Y=2*U-1,F=2*T-1;
        double Z=1.44+.96*Y*Y+.12*Y+(1-Y*Y)*F*.59;
        return Feature(3.65*Y,Z,.07+.33*(1-F*F)*(1-Y*Y));
    };
    Patch(Head,54,16,Smile,[](V,double,double T){
        return FMath::Lerp(Dye(T<.5?0xbd6d54:0x9b4f3b),Dye(0x5a271f),float(Soft(T-.5,.15)));
    });
}

void Eyes(Clay& Lids,Clay& Glints)
{
    for(double S:{-1.,1.}){
        auto Eye=[&](double U,double T){
            double A=2*U-1,K=FMath::Pow(FMath::Max(0.,1-A*A),.72);
            double Z=K*(1.56*T-.67)+.12*S*A;
            V P=Feature(3.92*S+A*1.89,EyeLine+Z,.12+.55*K*(1-.64*Sq(2*T-1)));
            P.Z-=EyeLine;
            return P;
        };
        Patch(Lids,54,24,Eye,[&](V P,double,double T){
            double Y=P.Y-3.83*S,Z=P.Z-.13;
            double R=FMath::Sqrt(Y*Y+Z*Z);
            double Ray=.14*FMath::Cos(17*FMath::Atan2(Z,Y));
            Color Iris=Dye(0x94663a,float(1+Ray-.45*Z));
            Iris=FMath::Lerp(Iris,Dye(0x33271e),float(Ease(.72,.93,R)));
            Iris=FMath::Lerp(Iris,Dye(0x140f13),float(Ease(.57,.44,R)));
            return FMath::Lerp(Iris,Dye(0xe9d7be),float(Ease(.94,1.03,R)))*float(1-.4*Ease(.63,1,T));
        });
        Trace(Lids,[&](double T){return Eye(T,1)+V(0,0,.19);},.29,Dye(0xb46c4a));
        Trace(Lids,[&](double T){return Eye(T,1)+V(.14,0,0);},.13,Dye(0x49281f));
        Trace(Lids,[&](double T){return Eye(T,0)+V(.04,0,-.11);},.16,Dye(0xc17e59));
        Glints.Egg(Eye(.42,.69)+V(.12,0,0),{.084,.174,.156},Dye(0xfff4e3,1.4),10,7);
    }
}

void Hair(Clay& Head)
{
    Head.Egg({-2.1,0,13.9},{11.9,11.1,10.65},Dye(0x4b281d),36,19);
    // Waves combed across the part, with shorter locks at the temples.
    auto Cap=[](double U,double T){
        double A=(U-.5)*2*UE_PI,C=FMath::Cos(A);
        double Edge=1.25+.76*(1-C)+.18*FMath::Sin(4*A)*Ease(0,1,C);
        double Roll=Edge*(1-T),Wave=A+.47*FMath::Sin(2.6*T);
        double Crest=1.5*Soft(A-.19,1.1)*FMath::Sin(UE_PI*T);
        double R=FMath::Sin(Roll)*(1+.045*FMath::Sin(17*A+3*T));
        return V(-.66+13.48*R*FMath::Cos(Wave),12.37*R*FMath::Sin(Wave),
            12+13.72*FMath::Cos(Roll)+Crest);
    };
    Patch(Head,224,36,Cap,[](V,double U,double T){
        double Waves=U*2*UE_PI;
        double Lock=.26*FMath::Cos(17*Waves+3*T)+.13*FMath::Cos(67*Waves+11*T);
        return Dye(0x6c3926,float((.84+Lock)*(.62+.38*Ease(0,.21,T))));
    });
    for(int I=-7;I<=7;++I){
        Trace(Head,[&](double T){
            double U=.5+I*.0175+.004*FMath::Sin(7*T+I);
            V P=Cap(U,.018+T*.58);
            return P+(P-V(0,0,12)).GetSafeNormal()*(.1+.11*FMath::Sin(T*10));
        },.13,Dye(I%3?0x874a30:0x482619));
    }
    for(double S:{-1.,1.})for(int I=0;I<4;++I){
        Trace(Head,[&](double T){
            double X=6.4-I*1.09-2.25*T+1.19*FMath::Sin(7*T+I*.4);
            return V(X,S*(9.97-.95*T+.31*I),17.3-T*(10.32-I*.8));
        },1.4-.13*I,Dye(I%2?0x713921:0x5f311f));
    }
}

void Garments(Clay& M)
{
    Color Shirt=Dye(0x347479),Cuff=Dye(0x78a29a),Leather=Dye(0xaa6936);
    // Lean forward from the hips. Cut the apron from the same folds as
    // the smock, narrowing it to a bib between the shoulder straps.
    auto ShirtAt=[](double A,double T){
        double Fold=.47*FMath::Sin(14*A+2*T)+.26*FMath::Cos(23*A-4*T);
        double Neckline=Ease(.8,1,T);
        double Depth=16.4+1.7*FMath::Cos(T*8)-Neckline*8.9+Fold;
        double Width=18.8+1.84*FMath::Cos(T*7)-Neckline*12.5+Fold;
        return V(-34+17*T+Depth*FMath::Cos(A),Width*FMath::Sin(A),48+60*T);
    };
    Patch(M,88,34,[&](double U,double T){return ShirtAt((U-.5)*2*UE_PI,T);},
        [&](V,double,double){return Shirt;});
    auto Bib=[&](double U,double T){
        double A=(2*U-1)*(1.33-.67*Ease(.4,1,T));
        return ShirtAt(A,.04+.72*T)+V(FMath::Cos(A),FMath::Sin(A),0)*1.12;
    };
    Patch(M,58,37,Bib,[&](V,double U,double T){
        double Stain=.24*Soft(U-.67,.21)*Soft(T-.29,.22)+.19*Soft(U-.24,.1)*Soft(T-.5,.13);
        Color Hide=FMath::Lerp(Leather,Dye(0xecd3ad),float(Stain));
        return T>.96||U<.035||U>.965?Dye(0x734126):Hide;
    });
    FRandomStream Spatter(338);
    for(int I=0;I<43;++I){
        V P=Bib(Spatter.FRandRange(.15,.85),Spatter.FRandRange(.15,.81));
        double R=Spatter.FRandRange(.09,.59);
        M.Egg(P+V(.07,0,0),{.17,R,R*1.37},Dye(0xd8ad81),7,5);
    }
    for(double S:{-1.,1.}){
        V Knee(-1,S*31,49),Elbow=ElbowAxis+V(0,26*S,0);
        Color Indigo=Dye(0x3a4147),Boot=Dye(0x583a2c);
        M.Rod({-35,11*S,54},Knee,11.7,8.5,Indigo,20);
        M.Egg(Knee,{9.1,8.6,9.3},Indigo,18,11);
        M.Rod(Knee,{-8,40*S,11},8.8,6.8,Indigo,18);
        M.Rod({-8,40*S,5},{-6,38*S,24},7.4,8.45,Boot,18);
        M.Rod({-6,38*S,22},{-6,38*S,25},9,8.8,Dye(0x805438),18);
        M.Egg({-1,40*S,6.6},{15,7.72,6.5},Boot,20,9);
        M.Egg({-1,40*S,2.2},{15.4,8,2.2},Dye(0x332821),20,9);
        V Shoulder(-19,19*S,96);
        M.Egg(Shoulder,{10.33,10,9.65},Shirt,21,13);
        M.Rod(Shoulder,Elbow,10,7.39,Shirt,22);
        M.Egg(Elbow,{7.8,7.9,7.47},Shirt,18,12);
        for(int I=0;I<3;++I){
            V D=(Shoulder-Elbow).GetSafeNormal();
            M.Rod(Elbow+D*(I*2),Elbow+D*(I*2+2.3),8.46,8.83,I==1?Dye(0x517e78):Cuff,20);
        }
        V Rivet=Bib(S<0?.075:.925,.928);
        M.Rod(Rivet,{-18,12*S,106},2.33,2.46,Dye(0x7e462a),12);
        M.Rod({-18,12*S,106},{-36,11*S,85},2.46,2.51,Dye(0x7e462a),12);
        M.Egg(Rivet+V(2,0,0),{.83,1.28,1.29},Dye(0xd8aa5c),14,9);
    }
    M.Rod({-18,0,104},{-16,0,109},9.21,8.31,Cuff,26);
    M.Finish(.1f);
    M.Rod({-17,0,105},Neck+V(0,0,5),7.36,6.84,Dye(0xb56f4b),22);
}

void Hands(Clay& M)
{
    const Color Skin=Dye(0xd08b60),Slip=Dye(0xca8259);
    for(double S:{-1.,1.}){
        V Elbow=ElbowAxis+V(0,26*S,0),Wrist(13,14.8*S,77+1.4*S);
        M.Rod(Elbow,Wrist,5.72,3.41,Skin,20);
        M.Egg(Wrist,{4.31,3.64,3.48},Skin,17,11);
        M.Egg({18,12.76*S,Wrist.Z},{6.93,2.9,4.11},Skin,20,12,FRotator(3,-18*S,0));
        for(int I=0;I<4;++I){
            // Curl around the outside of the wet pot. At the shoulder the
            // upper finger pulls inward as the clay narrows towards the rim.
            double Z=Wrist.Z+2.79-I*1.81;
            double R=12.54-.83*FMath::Max(0.,Z-79);
            V P(21,R*S,Z),Q(26.7,R*S,Z+.35);
            V Tip(31.-.53*I,(R-2.37+.29*I)*S,Z+.14);
            M.Rod(P,Q,1.13,.98,Skin,11);
            M.Egg(Q,V(1.02),Slip,10,7);
            M.Rod(Q,Tip,1.02,.87,Slip,11);
            M.Egg(Tip,V(.87),Slip,10,7);
            M.Egg(Tip+V(-.83,.73*S,.08),{1.14,.28,.56},Dye(0xe0aa81),10,6,FRotator(0,-27*S,0));
        }
        V Thumb(19,10.5*S,Wrist.Z+4.03);
        M.Rod(Wrist,Thumb,2.36,1.48,Skin,14);
        M.Rod(Thumb,{23,9.2*S,84},1.55,1.27,Slip,14);
        M.Egg({23,9.2*S,84},V(1.28),Slip,12,8);
    }
}

void StoolAndStand(Clay& M)
{
    M.Joinery=true;
    auto Oak=Dye(0x885637);
    M.Rod({-34,0,39},{-34,0,44},21,21,Oak,32);
    M.Rod({-34,0,44},{-34,0,46},21,20,Dye(0xb07a48),32);
    for(double S:{-1.,1.})for(double D:{-1.,1.}){
        M.Rod({-34+16*D,17*S,0},{-34+11*D,11*S,41},3.03,4,Oak,9);
    }
    M.Rod({WheelX,0,0},{WheelX,0,6},18,15,Oak,20);
    M.Rod({WheelX,0,6},{WheelX,0,53},5,5,Dye(0x4c4037),18);
}

void Wheel(Clay& M)
{
    auto Disk=[&](double Z,double H,double Radius,uint32 Tint){
        M.Rod({0,0,Z},{0,0,Z+H},Radius,Radius,Dye(Tint),56);
    };
    Disk(8,7,34,0x804f33);
    Disk(9,2,34.4,0x463b36);
    Disk(15,37,7,0x9b673f);
    Disk(49,6,13,0x684832);
    Disk(53,6,31,0x9c653d);
    Disk(54,2,31.2,0x483830);
    Disk(59,1.9,30,0xc28c56);
    Disk(60.9,.9,22,0xaf7148);
    Disk(61.8,.32,17,0xdb9e6f);
    for(int I=0;I<8;++I){
        V D=FRotator(0,45*I,0).Vector();
        M.Rod(D*7+V(0,0,15),D*33+V(0,0,15),.42,.34,Dye(0x5d3823));
        M.Rod(D*22+V(0,0,60.86),D*30+V(0,0,60.86),.3,.19,Dye(0x795035));
        M.Egg(D*27+V(0,0,60.95),{.92,.92,.31},Dye(0x614433));
        if(I%2==0){
            FRotator Turn(0,45*I,0);
            M.Box(D*34.25+V(0,0,11.6),{.81,5.6,6.8},Dye(0x4b3b2d),Turn);
            M.Egg(D*34.64+V(0,0,12),{.48,1.22,1.21},Dye(0xd9aa61),10,7,Turn);
            M.Egg(D*31.22+V(0,0,55),{.37,1.06,1.03},Dye(0xd9aa61),10,7,Turn);
        }
    }
    // An irregular splash of slip makes the rotation legible between hands.
    for(int I=0;I<9;++I){
        V D=FRotator(0,13+I*5,0).Vector();
        M.Egg(D*(20+.9*I)+V(0,0,I<3?61.75:60.92),{1.88,.85,.15},Dye(0xe3b387));
    }
    // A hollow thrown form, continuous over the turned lip to its darker base.
    struct Ring {double Z,R,Value;};
    constexpr Ring Profile[]={{62,7.9,.69},{63,8.61,.95},{64,8.1,.77},{68,10.6,.88},
        {73,11.4,1},{78,11.61,1.06},{80,11.03,1},{83,8.37,.95},{85,7.85,.82},
        {87,8.21,.94},{87.7,8.84,1.06},{88.6,8.92,1.22},{89.1,8.14,1.29},
        {88.6,7.46,.92},{87,7.25,.74},{85,6.88,.55},{80,9.8,.34},{67,8,.17},{66,0,.13}};
    constexpr int Count=UE_ARRAY_COUNT(Profile)-1;
    auto Turn=[&](double U,double T){
        int I=FMath::Min(int(T*Count),Count-1);
        auto A=Profile[I],B=Profile[I+1];
        double Z=FMath::Lerp(A.Z,B.Z,T*Count-I);
        double R=FMath::Lerp(A.R,B.R,T*Count-I)+.074*FMath::Sin(3.7*Z+U*2*UE_PI);
        double Angle=U*2*UE_PI;
        return V(R*FMath::Cos(Angle),R*FMath::Sin(Angle),Z+.16*FMath::Cos(3*Angle));
    };
    Patch(M,56,Count*7,Turn,[&](V P,double U,double T){
        int I=FMath::Min(int(T*Count),Count-1);
        double Light=FMath::Lerp(Profile[I].Value,Profile[I+1].Value,T*Count-I);
        return Dye(0xd58755,float(Light*(1+.08*FMath::Sin(3.7*P.Z+U*2*UE_PI))));
    });
}
}

void AWalker::PreparePotter()
{
    auto* Root=Land->GetOwner();
    Clay Stand,Clothes,Head,Gaze,Glints,Arms,Spindle;
    StoolAndStand(Stand);
    auto* Base=Stand.Mount(Root,Grain,Land);
    Base->SetRelativeLocationAndRotation(KilnYard,FRotator(0,90,0));
    Garments(Clothes);
    Clothes.Mount(Root,Handwork,Base,true,true);
    Face(Head);
    Hair(Head);
    Eyes(Gaze,Glints);
    auto* Joint=Head.Mount(Root,Lit,Base);
    Joint->SetRelativeLocation(Neck);
    Parts.Add(TEXT("PotterHead"),Joint);
    auto* Lids=Gaze.Mount(Root,Lit,Joint,false);
    Lids->SetRelativeLocation({0,0,EyeLine});
    Parts.Add(TEXT("PotterEyes"),Lids);
    Glints.Mount(Root,Glow,Lids,false);
    Hands(Arms);
    for(V& P:Arms.Points)P-=ElbowAxis;
    auto* Forearms=Arms.Mount(Root,Handwork,Base,true,true);
    Forearms->SetRelativeLocation(ElbowAxis);
    Parts.Add(TEXT("PotterArms"),Forearms);
    Wheel(Spindle);
    auto* Bat=Spindle.Mount(Root,Lit,Base);
    Bat->SetRelativeLocation({WheelX,0,0});
    Parts.Add(TEXT("PotterWheel"),Bat);

    Map.Block(XY(KilnYard)+Point(0,-34),46,44);
    Map.Block(XY(KilnYard)+Point(0,-4),96,38);
    Map.Block(XY(KilnYard)+Point(0,29),68,36);
    Map.Block(XY(KilnYard)+Point(0,52),48,12);
}

void AWalker::ShowPotter()
{
    double T=Day.Time;
    V Visitor=Position+V(0,0,Day.Stance)-KilnYard;
    FRotator Aim=V(Visitor.Y-Neck.X,-Visitor.X,Visitor.Z-Neck.Z-EyeLine).Rotation();
    double Look=Ease(435,235,Visitor.Size2D())*Ease(132,72,FMath::Abs(Aim.Yaw));
    double Pitch=FMath::Lerp(-34.,FMath::Clamp(Aim.Pitch,-15.,33.),Look);
    double Yaw=FMath::Lerp(-11.,FMath::Clamp(Aim.Yaw,-59.,59.),Look);
    Parts.FindChecked(TEXT("PotterHead"))->SetRelativeRotation(
        FRotator(Pitch+1.38*FMath::Sin(T*1.93),Yaw+1.42*FMath::Sin(T*1.35),-3*Look));
    double Blink=FMath::Abs(FMath::Fmod(T+.14*FMath::Sin(T*1.7),4.2)-3.61);
    Parts.FindChecked(TEXT("PotterEyes"))->SetRelativeScale3D(
        {1,1,(.74+.26*Look)*(.055+.945*Ease(.018,.14,Blink))});
    double Lift=(1-.79*Look)*FMath::Sin(2.24*T);
    Parts.FindChecked(TEXT("PotterArms"))->SetRelativeRotation(FRotator(1.54*Lift,0,2.35*Lift));
    Parts.FindChecked(TEXT("PotterWheel"))->SetRelativeRotation(
        FRotator(0,FMath::Fmod(187*T+15*FMath::Sin(1.7*T),360.),0));
}
