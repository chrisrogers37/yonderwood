#include "Evening.h"
#include "BakerFrame.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace Bakehouse
{
// The figure and her board face local +X. The open front of the stall faces west.
const V Waist(0,0,94),Neck(3,0,144);
const V StallFromBase(0,0,152);
constexpr double EyeLine=7.8,BoardTop=92,UpperLength=29,ForearmLength=24;
V Shoulder(double S){return {2,18.2*S,130};}
V Wrist(double S){return {-11.5,16.8*S,8.7};}
double Soft(double D,double W){return FMath::Exp(-Sq(D/W));}

template<class Shape,class Paint>
void Patch(Clay& M,int Width,int Height,Shape At,Paint Shade)
{
    for(int J=0;J<=Height;++J)for(int I=0;I<=Width;++I){
        double U=double(I)/Width,T=double(J)/Height;
        V P=At(U,T);
        V Across=At(FMath::Min(1.,U+.001),T)-At(FMath::Max(0.,U-.001),T);
        V Up=At(U,FMath::Min(1.,T+.001))-At(U,FMath::Max(0.,T-.001));
        int K=M.Add(P,(Across^Up).GetSafeNormal(1.e-18,V::UpVector),Shade(P,U,T));
        if(I&&J){
            int A=K-Width-2;
            M.Face(A,A+1,K);M.Face(A,K,K-1);
        }
    }
}

// Tapered strokes rest on the same surface as the feature they describe.
template<class Curve>
void Stroke(Clay& M,Curve At,double Radius,uint32 Tint,V Normal=V(1,0,0))
{
    Patch(M,7,17,[&](double U,double T){
        V Axis=(At(T+.001)-At(T-.001)).GetSafeNormal(),Side=(Axis^Normal).GetSafeNormal();
        double A=U*2*UE_PI;
        return At(T)+(Side*FMath::Cos(A)+(Axis^Side)*(.76*FMath::Sin(A)))
            *(Radius*(.04+.96*FMath::Sin(T*UE_PI)));
    },[&](V,double U,double){return Dye(Tint,float(1+.12*FMath::Cos(18*U)));});
}

double Width(double Z){return 9.1-3.86*Soft(Z+5.8,3.7)-1.2*Soft(Z-18,3.6);}
V Face(double Y,double Z,double Lift=0)
{
    double A=FMath::Abs(Y),D=FMath::Sqrt(FMath::Max(0.,1-Sq(Y/Width(Z))));
    double Nose=1.31*Soft(Y,1.15)*Soft(Z-6.8,3.2)+2.41*Soft(Y,1.31)*Soft(Z-4.33,1.27)
        +1.03*Soft(A-1.35,.69)*Soft(Z-4.02,.71);
    double Relief=1.35*Soft(A-4.92,2.6)*Soft(Z-4.93,2.19)
        +.55*Soft(A-3.63,2.65)*Soft(Z-9.58,1.37)-.52*Soft(A-3.5,2.13)*Soft(Z-7.9,1.18)
        +.97*Soft(Y,4.4)*Soft(Z-.29,2.44)-.37*Soft(A-3.85+.28*Z,.46)*Soft(Z-1.3,1.89)
        +.93*Soft(Y,3.57)*Soft(Z+3.15,1.38);
    return {(9.52-1.84*Soft(Z+5.7,1.74)-1.46*Soft(Z-18,3.1))*D
            +(Nose+Relief)*Ease(0,.48,D)+Lift,Y,Z};
}

void Portrait(Clay& Head,Clay& Lids,Clay& Light)
{
    Patch(Head,136,96,[](double U,double T){
        double Z=-6.05+23.4*T,A=(U-.5)*2*UE_PI;
        A-=.4*FMath::Sin(A);
        double Y=Width(Z)*FMath::Sin(A);
        V P=FMath::Cos(A)>0?Face(Y,Z):V((10.5-5*Soft(Z+5,5))*FMath::Cos(A),Y,Z);
        double Chin=FMath::Sqrt(FMath::Max(0.,1-Sq(FMath::Max(0.,-4.26-Z)/1.79)));
        return FMath::Lerp(V(2.2,0,Z),P,Chin);
    },[](V P,double,double){
        double A=FMath::Abs(P.Y),Z=P.Z;
        double Blush=.58*Soft(A-5.19,2.36)*Soft(Z-4.95,2.14)+.46*Soft(A,1.74)*Soft(Z-4.19,1.34);
        double Shade=.28*Soft(A-3.5,2.5)*Soft(Z-8.13,1.39)+.29*Ease(11.5,16,Z)+.19*Ease(-2,-5,Z);
        return FMath::Lerp(Dye(0xe3a17a),Dye(0xc35a47),float(Blush))*float(1-Shade);
    });
    for(double S:{-1.,1.}){
        Head.Egg({-.17,8.96*S,5.62},{1.54,1.44,3.01},Dye(0xd38b68),15,12);
        Head.Egg({.9,9.62*S,5.8},{.74,.71,1.89},Dye(0xad5b46),14,9);
        Stroke(Head,[&](double T){return Face(S*(.64+1.04*T),3.62+.17*FMath::Sin(T*UE_PI),.08);},.16,0x753831);
        Stroke(Head,[&](double T){
            return Face(S*(1.12+5.64*T),9.88+.72*FMath::Sin(T*UE_PI)-.47*T+.18*S,.17);
        },.394,0x653825);
        for(int I=-1;I<=1;++I)
            Stroke(Head,[&](double T){return Face(S*(4.92+1.66*T),7.6+T*(.53*I-.26),.052);},.061,0xb76b4e);
        Stroke(Head,[&](double T){return Face(S*(2.29+2.84*T),6.99-.42*FMath::Sin(UE_PI*T),.04);},.08,0xbb7053);
        // A shallow upper lid casts a warm shadow across the hazel iris.
        auto Eye=[&](double U,double T){
            double K=2*U-1,H=FMath::Pow(FMath::Max(0.,1-K*K),.79);
            double Z=EyeLine+H*(1.37*T-.55)+.065*S*K;
            return Face(S*3.48+1.64*K,Z,.13+.49*H*(1-.62*Sq(2*T-1)))-V(0,0,EyeLine);
        };
        Patch(Lids,44,20,Eye,[&](V P,double,double T){
            double Y=P.Y-3.4*S,Z=P.Z-.16,R=FMath::Sqrt(Y*Y+Z*Z);
            Color Hue=FMath::Lerp(Dye(0xaa7338),Dye(0x586847),float(Ease(.41,.73,R)));
            Hue*=float(1-.68*Z+.16*FMath::Sin(17*FMath::Atan2(Y,Z)));
            Hue=FMath::Lerp(Hue,Dye(0x140f10),float(Ease(.55,.41,R)));
            Hue=FMath::Lerp(Hue,Dye(0x38231b),float(Ease(.69,.83,R)));
            return FMath::Lerp(Hue,Dye(0xf0ddc6),float(Ease(.82,.91,R)))*float(1-.4*Ease(.66,1,T));
        });
        Stroke(Lids,[&](double T){return Eye(T,1)+V(0,0,.17);},.25,0xc17c59);
        Stroke(Lids,[&](double T){return Eye(T,1)+V(.14,0,0);},.136,0x45231c);
        Stroke(Lids,[&](double T){return Eye(T,0)+V(.05,0,-.1);},.133,0xd18965);
        Light.Egg(Eye(.42,.7)+V(.094,0,0),{.07,.152,.136},Dye(0xffefd3,1.1),9,6);
    }
    // Let the smile rise just a little higher on one cheek.
    Patch(Head,44,14,[](double U,double T){
        double Y=2*U-1,L=2*T-1;
        double Z=.52+.91*Y*Y+.13*Y+(1-Y*Y)*(.56*L+.14*Soft(FMath::Abs(Y)-.3,.21));
        return Face(3.37*Y,Z,.095+.31*(1-Y*Y)*(1-L*L));
    },[](V,double,double T){
        return FMath::Lerp(Dye(T<.5?0xcc705d:0xa85341),Dye(0x632d27),float(Soft(T-.5,.126)));
    });
}

void Hair(Clay& Head)
{
    // Sweep pinned waves back from a side part into a wrapped knot.
    auto Cap=[](double U,double T){
        double A=(U-.5)*2*UE_PI,C=FMath::Cos(A);
        double Edge=1.17+.86*(1-C)+.12*FMath::Sin(4*A)*Ease(0,.8,C);
        double Roll=Edge*(1-T),Wave=A+.31*FMath::Sin(T*3.2);
        double R=FMath::Sin(Roll)*(1+.033*FMath::Cos(18*A+2.9*T))*(.86+.14*Ease(0,.11,T));
        return V(-1.2+12.22*R*FMath::Cos(Wave),10.93*R*FMath::Sin(Wave),10.5+11.63*FMath::Cos(Roll));
    };
    Head.Egg({-2,0,11},{10.2,9.42,9.47},Dye(0x502b21),32,18);
    Patch(Head,184,32,Cap,[](V,double U,double T){
        double A=U*2*UE_PI;
        double Value=(.71+.29*Ease(0,.19,T))*(.93+.28*FMath::Cos(18*A+2.9*T)+.17*FMath::Sin(61*A+12*T));
        return Dye(0x743c2a,float(Value));
    });
    for(int I=-9;I<=9;++I)
        Stroke(Head,[&](double T){
            V P=Cap(.5+.022*I+.004*FMath::Sin(7*T+I),.04+T*.54);
            return P+(P-V(0,0,11)).GetSafeNormal()*.11;
        },I%4?.094:.14,FMath::Abs(I)==8?0xbda18a:I%3?0x934e32:0x512820);
    // Narrow woven tape holds the hair back from the work surface.
    Patch(Head,108,9,[&](double U,double T){
        V P=Cap(U,.39+.124*T);
        return P+(P-V(0,0,11)).GetSafeNormal()*(.32+.08*FMath::Sin(T*UE_PI));
    },[](V,double,double T){return Dye(T<.08||T>.92?0xeec995:0x478074);});
    Head.Egg({-10.8,0,16.9},{6.35,7.94,6.65},Dye(0x6b3524),25,16);
    for(int I=-5;I<=5;++I)
        Stroke(Head,[&](double T){
            double A=3.86*T-.19,H=1.09*I*(1-.39*T);
            double R=FMath::Sqrt(1-Sq(H/8));
            return V(-10.8-6.42*R*FMath::Sin(A),H+1.54*FMath::Sin(A),16.9+6.84*R*FMath::Cos(A));
        },1.18,I%2?0x633322:0x84442d,V(0,1,0));
    for(double S:{-1.,1.}){
        for(int I=0;I<3;++I)
            Stroke(Head,[&](double T){
                return V(5.31-I*.86-1.89*T+.97*FMath::Sin(7*T+.72*I),
                    S*(8.37+.45*I+1.35*FMath::Sin(UE_PI*T)),15.3-(12.13-I)*T);
            },1.13-.12*I,I==1?0x995939:0x643224);
        Stroke(Head,[&](double T){
            return V(5.67-1.65*T+.9*FMath::Sin(7*T),S*(8.9+1.13*FMath::Sin(T*UE_PI)),14.6-9.6*T);
        },.16,0xbd9e84);
    }
}

void Apron(Clay& M)
{
    // The apron follows the gathered linen, narrowing from the waist to the bib.
    auto Dress=[](double A,double Z,double Extra=0.){
        double Gather=.41*FMath::Sin(16*A+.091*Z)+.22*FMath::Cos(27*A-.25*Z);
        double Neckline=Ease(129,139,Z),Waistline=Soft(Z-98,12);
        double Depth=15.23-2.74*Waistline-9*Neckline+Gather+Extra;
        double Span=20.37-3.43*Waistline-13.3*Neckline+Gather+Extra;
        return V(1.84*Ease(96,124,Z)+Depth*FMath::Cos(A),Span*FMath::Sin(A),Z);
    };
    Patch(M,84,39,[&](double U,double T){return Dress(2*UE_PI*U,69+70*T);},
        [](V P,double,double){return Dye(P.Z>136?0xe3c299:0x873c3e);});
    auto Bib=[&](double U,double T){
        double A=(2*U-1)*(1.45-.83*Ease(.44,.94,T));
        return Dress(A,71+55*T,.81+.23*FMath::Sin(5*T+19*A));
    };
    Patch(M,60,52,Bib,[](V P,double U,double T){
        double Sweep=Soft(P.Y-6+.28*(P.Z-110),3.91)*Soft(P.Z-109,9.4)
            +.82*Soft(P.Y+7,4.3)*Soft(P.Z-117,4.9);
        double Dust=Sweep*(.51+.18*FMath::Cos(2.11*P.Y+.62*P.Z)+.12*FMath::Sin(61*U-P.Z));
        bool Stripe=FMath::Abs(U-.5)>.472||FMath::Abs(T-.963)<.014;
        return FMath::Lerp(Dye(Stripe?0x446259:0xb5a581),Dye(0xfff2d8),float(Dust));
    });
    FRandomStream Flour(9462);
    for(int I=0;I<41;++I){
        V P=Bib(Flour.FRandRange(.19,.83),Flour.FRandRange(.54,.94));
        double R=Flour.FRandRange(.08,.45);
        M.Egg(P+V(.11,0,0),{.19,R,1.29*R},Dye(0xf7ebd3),7,4);
    }
    for(double S:{-1.,1.}){
        // Flat woven straps pass over the shoulder, pinned with brass studs.
        Patch(M,7,15,[&](double U,double T){
            return Dress(S*.54+(U-.5)*.23,124+13*T,1.21);
        },[](V,double U,double){return Dye(U<.1||U>.9?0x38564c:0x568275);});
        V Pin=Dress(S*.54,125.36,1.47);
        M.Egg(Pin,{.57,1.07,1.07},Dye(0xe2ad5c),14,8);
        M.Egg(Shoulder(S),{8.1,8.24,7.94},Dye(0x893d3e),21,13);
    }
    M.Finish(.1f);
    M.Rod({2,0,135},Neck+V(0,0,5),6.72,5.38,Dye(0xca8460),22);
    for(V& P:M.Points)P-=Waist;
}

void Sleeves(Clay& Upper,Clay& Lower)
{
    // Both bones point down local X. The rolled cuffs end clear of the wrist.
    Patch(Upper,36,28,[](double U,double T){
        double A=U*2*UE_PI;
        double R=8.08-2.13*T+1.24*Soft(T-.59,.21)+.39*FMath::Sin(7*A+T*5)
            +.42*FMath::Sin(T*35+1.4*FMath::Sin(3*A));
        return V(UpperLength*T,R*FMath::Cos(A),R*FMath::Sin(A));
    },[](V,double,double T){return Dye(0x974349,float(.85+.15*FMath::Cos(T*24)));});
    Upper.Egg({UpperLength,0,0},V(6.32),Dye(0x80353a),16,12);
    Upper.Finish(.1f);
    Patch(Lower,26,16,[](double U,double T){
        double A=U*2*UE_PI,R=5.1+.34*Soft(T-.3,.19)-2.26*Ease(.16,.99,T);
        return V(ForearmLength*T,R*FMath::Cos(A),R*.94*FMath::Sin(A));
    },[](V,double,double T){return FMath::Lerp(Dye(0xc67f5b),Dye(0xe2a580),float(T));});
    int Cuff=Lower.Points.Num();
    for(int I=0;I<3;++I){
        double X=2.5+I*2.1;
        Lower.Rod({X,0,0},{X+2.26,0,0},6.86-.23*I,7.19-.27*I,Dye(I==1?0x965450:0xe6c39b),24);
    }
    Lower.Finish(.1f,Cuff);
}

void Hand(Clay& M,double S)
{
    // Cup the round sides, with the thumb resting higher on the crust.
    Color Skin=Dye(0xe1a27e),Dust=Dye(0xe9b791);
    M.Egg(Wrist(S),{3.69,3.07,2.89},Skin,17,11);
    M.Egg({-6,16.12*S,8.32},{6.81,2.86,4.05},Skin,21,13,FRotator(-3,-4*S,0));
    for(int I=0;I<4;++I){
        double Z=11.09-1.92*I,L=7.42-.72*Sq(I-1.);
        V Root(-2.33,16.3*S,Z),Bend(2.68,16.4*S,Z-.22),Tip(L,(16.08-.042*L*L)*S,Z-.66);
        M.Rod(Root,Bend,1.08,.99,Skin,11);
        M.Egg(Bend,V(1.01),Dust,11,7);
        M.Rod(Bend,Tip,1.01,.82,Dust,11);
        M.Egg(Tip,V(.83),Dust,11,7);
        M.Egg(Tip+V(-.52,.98*S,.06),{1.04,.21,.54},Dye(0xefbe9b),10,7,FRotator(-5,-25*S,0));
    }
    V Base(-10,15*S,9.78),Joint(-7.9,12.61*S,12.41),Tip(-3.61,10.2*S,13.15);
    M.Rod(Base,Joint,2.31,1.51,Skin,14);
    M.Egg(Joint,V(1.54),Skin,14,9);
    M.Rod(Joint,Tip,1.54,1.14,Dust,14);
    M.Egg(Tip,V(1.13),Dust,14,9);
    M.Egg(Tip+V(-.44,.32*S,1),{1.15,.71,.28},Dye(0xf4c9a9),10,7,FRotator(4,-27*S,0));
    for(V& P:M.Points)P-=Wrist(S);
}

void BreadBoard(Clay& Board,Clay& Rolls)
{
    EasedBoard(Board,{65,0,BoardTop-1.5},{0,43,0},{39,0,0},3,Dye(0xc08a56));
    // Two shorter plaits cool along the front edge of the board.
    for(double S:{-1.,1.})for(int I=0;I<3;++I){
        auto Dough=[&](double U,double T){
            double A=2*UE_PI*U,Turn=8.9*T+2*UE_PI*I/3+S;
            double Plump=FMath::Pow(FMath::Max(0.,FMath::Sin(UE_PI*T)),.36);
            double X=86+(4.45*FMath::Cos(Turn)+5.36*FMath::Cos(A))*Plump;
            double Z=BoardTop+3.71+(1.37*FMath::Sin(2*Turn)-4.78*FMath::Sin(A))*Plump;
            return V(X,20.5*S+36*T-18,FMath::Max(BoardTop,Z));
        };
        Patch(Rolls,14,26,Dough,[](V P,double,double){
            return FMath::Lerp(Dye(0x9b4d23),Dye(0xe99844),float(Ease(92,101,P.Z)));
        });
    }
    FRandomStream Grain(621);
    for(int I=0;I<47;++I){
        double X=Grain.FRandRange(69,79),Y=Grain.FRandRange(-37,37);
        Rolls.Egg({X,Y,BoardTop+.12},{.47,.22,.17},Dye(0xe8b566),7,4,FRotator(0,31*I,0));
    }
    Rolls.Finish(.46f);
}

void RoundLoaf(Clay& M)
{
    // A flat heel and a domed crust. The cuts follow the dome all the way to the rim.
    auto Crown=[](double X,double Y){
        return V(X,Y,5.8+9.8*FMath::Sqrt(FMath::Max(0.,1-Sq(X/17.4)-Sq(Y/15.7))));
    };
    Patch(M,56,26,[](double U,double T){
        double A=2*UE_PI*U,B=UE_PI*(T-.5);
        return V(17.4*FMath::Cos(A)*FMath::Cos(B),15.7*FMath::Sin(A)*FMath::Cos(B),
            FMath::Max(0.,5.8+9.8*FMath::Sin(B)));
    },[](V P,double U,double){
        double Shade=Ease(4,15.8,P.Z)+.09*FMath::Cos(27*U+P.Z);
        return FMath::Lerp(Dye(0x9a4922),Dye(0xe89f50),float(Shade));
    });
    // A wheat ear echoes the hanging sign.
    Stroke(M,[&](double T){return Crown(13-24*T,.76*FMath::Sin(5*T));},.43,0xffda8e,V::UpVector);
    for(double S:{-1.,1.})for(int I=0;I<4;++I)
        Stroke(M,[&](double T){
            return Crown(10.2-5.56*I-5.54*T+.73*S,S*(1.27+7.41*T));
        },1.02,0xffda92,V::UpVector);
    M.Finish(.46f);
}

const FName SleevesKey[]={TEXT("BakerSleeveL"),TEXT("BakerSleeveR")};
const FName ArmKey[]={TEXT("BakerArmL"),TEXT("BakerArmR")};
const FName HandKey[]={TEXT("BakerHandL"),TEXT("BakerHandR")};
}

void AWalker::PrepareBaker(const FVector& Spot)
{
    using namespace Bakehouse;
    auto* LandOwner=Land->GetOwner();
    Clay Board,Plaits,Loaf,Clothes,Head,Lids,Light,Upper,Lower;
    BreadBoard(Board,Plaits);
    auto* Base=Board.Mount(LandOwner,Grain,Land);
    Base->SetRelativeLocationAndRotation(Spot-StallFromBase,FRotator(0,180,0));
    Plaits.Mount(LandOwner,Handwork,Base,true,true);
    RoundLoaf(Loaf);
    Parts.Add(TEXT("BakerLoaf"),Loaf.Mount(LandOwner,Handwork,Base,true,true));
    Apron(Clothes);
    Parts.Add(TEXT("BakerApron"),Clothes.Mount(LandOwner,Handwork,Base,true,true))->SetRelativeLocation(Waist);
    Portrait(Head,Lids,Light);
    Hair(Head);
    auto* Joint=Head.Mount(LandOwner,Lit,Base);
    Parts.Add(TEXT("BakerHead"),Joint);
    auto* Eyes=Lids.Mount(LandOwner,Lit,Joint,false);
    Parts.Add(TEXT("BakerEyes"),Eyes)->SetRelativeLocation({0,0,EyeLine});
    Light.Mount(LandOwner,Glow,Eyes,false);
    Sleeves(Upper,Lower);
    for(int I=0;I<2;++I){
        Clay Palm;
        Hand(Palm,I?1.:-1.);
        Parts.Add(SleevesKey[I],Upper.Mount(LandOwner,Handwork,Base,true,true));
        Parts.Add(ArmKey[I],Lower.Mount(LandOwner,Handwork,Base,true,true));
        Parts.Add(HandKey[I],Palm.Mount(LandOwner,Handwork,Base,true,true));
    }
}

void AWalker::ShowBaker(const Farm::BakerFrame& Frame)
{
    using namespace Bakehouse;
    const double T=Frame.Time,Work=FMath::Fmod(Frame.Work,10.4);
    // Check the loaf, turn it to display the scoring, then settle it back in line.
    const double Turn=Ease(.93,2.37,Work)-Ease(5.84,7.02,Work);
    const double Lift=4.4*(Ease(.61,1.26,Work)-Ease(2.14,2.79,Work))
        +1.8*(Ease(5.56,6.18,Work)-Ease(6.81,7.33,Work));
    V Bread(49+4*Turn,2-3*Turn,BoardTop+Lift);
    FRotator Twist(0,-16+22*Turn,0);
    Parts.FindChecked(TEXT("BakerLoaf"))->SetRelativeLocationAndRotation(Bread,Twist);

    // As she straightens, the shoulders rise with the cloth and the palms stay
    // on the loaf. Bend each elbow outwards to keep both arm lengths constant.
    FRotator Lean(-8.2+4.8*Frame.Look+.52*Lift+.48*FMath::Sin(T*1.72),-3+5*Turn,-1.5+2.4*Turn);
    auto Hinge=[&](V P){return Waist+Lean.RotateVector(P-Waist);};
    Parts.FindChecked(TEXT("BakerApron"))->SetRelativeRotation(Lean);
    for(int I=0;I<2;++I){
        double S=I?1.:-1.,Beat=Work+.13*S;
        double Open=1-Ease(.16,.46,Beat)+Ease(3.01,3.64,Beat)-Ease(4.71,5.36,Beat)+Ease(7.58,8.52,Beat);
        V Start=Hinge(Shoulder(S));
        V End=Bread+Twist.RotateVector(Wrist(S)+V(-4,6.3*S,-1.2)*Open);
        V Reach=End-Start,Axis=Reach.GetSafeNormal(),Bend(0,.86*S,-1);
        double Along=(Sq(UpperLength)-Sq(ForearmLength)+Reach.SizeSquared())/(2*Reach.Size());
        double Out=FMath::Sqrt(FMath::Max(0.,Sq(UpperLength)-Sq(Along)));
        V Elbow=Start+Axis*Along+(Bend-Axis*(Bend|Axis)).GetSafeNormal()*Out;
        Parts.FindChecked(SleevesKey[I])->SetRelativeLocationAndRotation(Start,(Elbow-Start).Rotation());
        Parts.FindChecked(ArmKey[I])->SetRelativeLocationAndRotation(Elbow,(End-Elbow).Rotation());
        Parts.FindChecked(HandKey[I])->SetRelativeLocationAndRotation(End,Twist+FRotator(-5*Open,6*S*Open,0));
    }

    V Pivot=Hinge(Neck),Visitor=Frame.Observer+StallFromBase;
    FRotator Aim=(V(-Visitor.X,-Visitor.Y,Visitor.Z)-Pivot-V(0,0,EyeLine)).Rotation();
    const double Pitch=FMath::Lerp(-33.+Lift,FMath::Clamp(Aim.Pitch,-17.,22.),Frame.Look)-3.*Frame.Dip;
    double Yaw=FMath::Lerp(5.-9*Turn,FMath::Clamp(Aim.Yaw,-58.,58.),Frame.Look);
    Parts.FindChecked(TEXT("BakerHead"))->SetRelativeLocationAndRotation(Pivot,
        FRotator(Pitch+1.05*FMath::Sin(T*1.82),Yaw+1.28*FMath::Sin(T*1.29),-3.4*Frame.Look+1.9*Turn));
    double Blink=FMath::Abs(FMath::Fmod(T+.19*FMath::Sin(T*1.73),4.52)-3.32);
    Parts.FindChecked(TEXT("BakerEyes"))->SetRelativeScale3D(
        {1,1,(.74+.26*Frame.Look)*(.06+.94*Ease(.016,.12,Blink))});
}
