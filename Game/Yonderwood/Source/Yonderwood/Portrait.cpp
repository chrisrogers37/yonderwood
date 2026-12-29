#include "Clay.h"
#include "Valley.h"
using namespace Farm;

namespace
{
// A continuous sweep has no end caps between samples. Use the projection
// of the scalp normal to keep both edges of a lock against the head.
template<typename Curve,typename Guide,typename Shape>
void Sweep(Clay& Hair,Curve At,Guide Facing,Shape Width,Color Tone,int N,int M,double Streak=0)
{
    for(int J=0;J<=N;++J)
    {
        double T=J/double(N);
        V Mid=At(T);
        V D=(At(FMath::Min(1.,T+.001))-At(FMath::Max(0.,T-.001))).GetSafeNormal();
        V U=(D^Facing(T)).GetSafeNormal(),W=U^D;
        Point Radii=Width(T);
        for(int I=0;I<=M;++I){
            double A=2.*UE_PI*I/M;
            double X=FMath::Cos(A),Y=FMath::Sin(A);
            double Line=.23*FMath::Sin(7*A+T*2)+.15*FMath::Sin(13*A-T*3);
            V Normal=(U*(X/Radii.X)+W*(Y/Radii.Y)).GetSafeNormal();
            V P=Mid+(U*(X*Radii.X)+W*(Y*Radii.Y))*(1+Streak*.09*Line);
            Color C=Tone*float((1+Line*Streak)*(.68+.32*FMath::Abs(Y)));
            int K=Hair.Add(P,Normal,C);
            if(I&&J){int B=K-M-2; Hair.Face(B,K,B+1);Hair.Face(B,K-1,K);}
        }
    }
}

V Bezier(V A,V B,V C,V D,double T)
{
    double H=1-T;
    return A*(H*H*H)+B*(3*H*H*T)+C*(3*T*T*H)+D*(T*T*T);
}

void Coiffure(Clay& Head)
{
    // A single skin on each side of the part keeps the roots joined.
    // The wide folds and fine silver threads follow the same swept path.
    Head.Egg({-3.2,0,13.2},{11.85,10.34,10.67},Dye(0x89878a),34,22);
    Head.Egg({-10.2,0,5.2},{5.42,8.1,8.2},Dye(0x8e8984),25,16);
    for(double S:{-1.,1.})
    {
        auto Fan=[&](double U,double T,Color* Tint=nullptr){
            const double Lift=Ease(0.,.16,T)*(1.-Ease(.45,.91,T));
            const double Part=.54+2.54*U;
            const double A=Part+(.47+.06*S+.09*FMath::Sin(8*U))*(1.-U)*FMath::Sin(UE_PI*T);
            const double B=2.56*T;
            const double Wave=74*U+1.21*FMath::Sin(17*U+S*T)+.78*FMath::Sin(8*T+U*19);
            const double Comb=.66*FMath::Cos(Wave)+.34*FMath::Cos(2*Wave+.6);
            const double Filament=FMath::Sin(343*U+.7*Wave+T*3);
            const V Radial(FMath::Cos(A),S*FMath::Sin(A)*FMath::Sin(B),FMath::Sin(A)*FMath::Cos(B));
            const double Roll=Ease(0.,.044,U);
            V P=V(-1.92,0,11)+Radial*(V(13.38,11.56,13.32)+V(.45*Roll+.37*Lift*Comb-.88*(1-Roll)));
            P.Y+=(-.86+.37*FMath::Sin(4*Part))*(1-T);
            P.Z+=Lift*(1.18+.33*S+.36*FMath::Sin(8*T+2*S));
            if(Tint){
                const float Value=float(.76+.19*Comb+.16*Filament+.11*FMath::Cos(24*U+T*3));
                const double Roots=.27+.73*Ease(0.,.08,T);
                *Tint=Dye(0xd6d5d1,Value*Roots*(.68+.32*Roll)*(1-.53*T*T));
            }
            return FMath::Lerp(P,V(-12.6,-2.6+S*3.4,1.6),Ease(.58,1.,T));
        };
        constexpr int Along=43,Across=206;
        for(int J=0;J<=Along;++J)for(int I=0;I<=Across;++I){
            double U=I/double(Across),T=J/double(Along);
            Color Tint;
            V P=Fan(U,T,&Tint);
            V N=(P-V(-2,0,11)).GetSafeNormal();
            V D=(Fan(U+.002,T)-Fan(U-.002,T))^(Fan(U,T+.002)-Fan(U,T-.002));
            N=(N-D.GetSafeNormal()*(.42*S)).GetSafeNormal();
            int K=Head.Add(P,N,Tint);
            if(I&&J){
                int A=K-Across-2;
                if(S<0){Head.Face(A,A+1,K);Head.Face(A,K,K-1);}
                else{Head.Face(A,K,A+1);Head.Face(A,K-1,K);}
            }
        }
        for(int I=0;I<25;++I){
            auto Strand=[&](double T){
                double U=.018+I*.029+.009*FMath::Sin(9*T+I*1.8);
                V P=Fan(U,.012+.77*T);
                return P+(P-V(-2,0,11)).GetSafeNormal()*(.19*FMath::Sin(5*T+.3*I)-.045);
            };
            Sweep(Head,Strand,[&](double T){return Strand(T)-V(-2,0,11);},
                [](double T){return Point(.064,.041)*(.12+.88*FMath::Sin(T*UE_PI));},
                Dye(I%3?0xede8dd:0x88888f),32,5);
        }
        // Soft waves follow the temples rather than crossing the cheeks.
        for(int I=0;I<6;++I)
        {
            double Q=I/5.;
            auto Curl=[&](double T){
                V P=Bezier(Fan(.046+Q*.045,.245),{8.8-Q,S*9.5,14.6},
                    {S*.24+4.65-Q*1.65,S*9.49,8.1},{2.6-Q*.4,S*(8.9+Q*.93),1.9+Q*3.8+S*.73},T);
                return P+V(.84*FMath::Sin(9*T+Q*3),S*.48*FMath::Cos(10*T+Q*3),0)*T;
            };
            auto Width=[&](double T){double R=(I==0?.55:.29)*(1-.96*T);return Point(R,R*.53);};
            Sweep(Head,Curl,[&](double){return V(1,S,0);},Width,Dye(I%2?0xe1dfd6:0xbbbcc2),27,9,.44);
        }
    }
}
}

void SilverPlait(Clay& Braid)
{
    // The three strands cross alternately in front and behind one another.
    // The tie rests above the folded mending and the tail tucks into her lap.
    auto Axis=[](double T){return Bezier({-7.,-7.,60.},{18.,-24.,53.},{24.,-14.,30.},{18.,-5.6,18.2},T);};
    auto Front=[](double T){return V(.18+.82*Ease(.13,.48,T),-.93*(1-Ease(.12,.53,T)),.4*(1-T));};
    for(int I=0;I<3;++I){
        auto Curve=[&](double T){
            double Phase=I*2.*UE_PI/3.+T*UE_PI*8.48+.22*FMath::Sin(T*11.);
            V D=(Axis(T+.001)-Axis(T-.001)).GetSafeNormal();
            V U=(D^Front(T)).GetSafeNormal(),W=U^D;
            return Axis(T)+(U*(2.39*FMath::Sin(Phase))+W*(1.11*FMath::Sin(Phase*2)))*(1-.63*T);
        };
        auto Size=[](double T){return Point(2.27,1.65)*(1-.59*T);};
        Sweep(Braid,Curve,Front,Size,Dye(I==1?0xb3b2b1:I==0?0xd3d0c9:0xc2c4c8),155,42,1.36);
        // Fine stray threads lie over the crossing bundles, lifting at the turns.
        for(int J=-2;J<=2;++J){
            auto Thread=[&](double T){
                V D=(Curve(T+.001)-Curve(T-.001)).GetSafeNormal();
                V U=(D^Front(T)).GetSafeNormal(),W=U^D;
                double A=.51*J+.11*FMath::Sin(27*T+J);
                return Curve(T)+U*(Size(T).X*FMath::Sin(A))
                    +W*(Size(T).Y*FMath::Cos(A)+.095+.105*FMath::Sin(36*T+I+J));
            };
            Sweep(Braid,Thread,Front,[](double T){return Point(.078,.05)*(1-.56*T);},
                Dye(J%2?0xe8e6de:0x878792),136,5);
        }
    }
    for(int I=0;I<14;++I){
        double A=2*UE_PI*I/14;
        V Q(FMath::Cos(A),FMath::Sin(A),0);
        auto Tail=[&](double T){return Axis(1)+Q*(.91+T*.64)+V(-1.2*T,1.9*FMath::Sin(T*2.),-T*(6+2*Q.X));};
        auto Width=[](double T){return Point(1.12,.95)*(1-.93*T);};
        Sweep(Braid,Tail,[&](double){return Q;},Width,Dye(I%2?0xb9b8b3:0xdfdcd3),10,9,.55);
    }
    for(int I=0;I<3;++I){
        V P=Axis(1)+V(0,0,I*.8-.6);
        Braid.Rod(P,P+V(0,0,.86),2.08,2.05,Dye(I==1?0xb79556:0x623f35),19);
    }
}

// Contours from chin to crown in the head joint's local space.
namespace
{
constexpr double EyeHeight=9.2;
double Bell(double A,double Width){return FMath::Exp(-Sq(A/Width));}
struct Section {double Z,Center,Depth,Width;};
Section Profile(double Z)
{
    constexpr Section Rows[]={{-4.6,6.2,1.9,1.96},{-3.7,4.2,5.7,4.41},{-2,2.75,7.45,6.46},
        {.4,1.8,8.32,7.91},{3.2,1.,9.13,8.45},{6.5,.1,10.34,9.45},{9.5,-.45,10.68,9.39},
        {12.5,-.53,11.03,9.57},{15.,-.82,10.98,9.64},{18.,-1.37,10.42,9.19},
        {20.,-1.54,9.30,8.43},{22.,-1.8,6.8,6.1},{23.65,-1.9,1.8,1.6}};
    for(int I=1;I<UE_ARRAY_COUNT(Rows);++I){
        auto A=Rows[I-1],B=Rows[I];
        if(Z<=B.Z){
            double T=FMath::Max(0.,(Z-A.Z)/(B.Z-A.Z));
            return {Z,A.Center+(B.Center-A.Center)*T,A.Depth+(B.Depth-A.Depth)*T,A.Width+(B.Width-A.Width)*T};
        }
    }
    return Rows[UE_ARRAY_COUNT(Rows)-1];
}
double Nose(double Y,double Z)
{
    const double Wing=FMath::Abs(Y)-1.38;
    return 1.64*Bell(Y,1.14)*Bell(Z-7.41,3.84)+2.32*Bell(Y,1.20)*Bell(Z-4.96,1.34)
        +1.19*Bell(Wing,.65)*Bell(Z-4.66,.74)-.26*Bell(Wing+.25,.43)*Bell(Z-4.22,.28);
}
double SmileFold(double A,double Z)
{
    double Edge=3.66-.14*Sq(Z-1.27);
    return Bell(A-Edge,.38)*Bell(Z-2.59,2.11);
}
double UnderEye(double A,double Z)
{
    return Bell(Z-7.76-.15*Sq(A-3.84),.27)*Bell(A-3.92,2.05);
}
double SurfaceX(double Y,double Z)
{
    auto R=Profile(Z);
    double A=FMath::Abs(Y);
    double Base=R.Center+R.Depth*FMath::Sqrt(FMath::Max(0.,1-Sq(Y/R.Width)));
    double Cheek=Bell(A-5.36,2.62)*Bell(Z-6.42,2.36);
    double Socket=Bell(A-3.84,2.38)*Bell(Z-EyeHeight,1.51);
    double Jaw=Bell(A-4.89,1.64)*Bell(Z-.46,1.97);
    return Base+Nose(Y,Z)+Cheek*1.08-.56*Socket+.36*Bell(A-4.,2.6)*Bell(Z-11.46,.94)
        +.38*Jaw-.24*SmileFold(A,Z)-.15*UnderEye(A,Z)
        +.33*Bell(A,2.84)*Bell(Z-1.91,1.4)+.24*Bell(A,2.42)*Bell(Z+2.,1.16);
}
V SkinPoint(double Y,double Z,double Offset=.0){return {SurfaceX(Y,Z)+Offset,Y,Z};}
void Skin(Clay& Head)
{
    constexpr int Sides=200,Steps=124;
    FRandomStream Speckles(129);
    for(int J=0;J<=Steps;++J){
        double Z=-4.6+J*28.24/Steps;
        auto R=Profile(Z);
        for(int I=0;I<=Sides;++I){
            double A=(I/double(Sides)-.5)*2*UE_PI;
            // Concentrate vertices around the bridge of the nose.
            A-=.36*FMath::Sin(A);
            double C=FMath::Cos(A),Y=R.Width*FMath::Sin(A);
            V P(R.Center+C*R.Depth,Y,Z),N(C,FMath::Sin(A),0);
            Color Tint=Dye(0xd8a080);
            if(C>.0){
                P=SkinPoint(Y,Z);
                V L=SkinPoint(Y+.07,Z)-SkinPoint(Y-.07,Z);
                V Up=SkinPoint(Y,Z+.14)-SkinPoint(Y,Z-.14);
                N=FMath::Lerp(N,(L^Up).GetSafeNormal(),Ease(.04,.47,C)).GetSafeNormal();
                double Side=FMath::Abs(Y);
                double Cheek=Bell(Side-5.59,2.32)*Bell(Z-6.24,2.14);
                double Shadow=Bell(Side-3.66,2.96)*Bell(Z-9.85,1.64);
                double Crease=.43*SmileFold(Side,Z)+.33*UnderEye(Side,Z);
                double Chin=Bell(Y,1.96)*Bell(Z-.35,.52);
                double Temple=Bell(Side-7.26,1.68)*Bell(Z-10.28,4.1);
                double Spot=Ease(.87,1.,Speckles.FRand())*(.31*Temple+.24*Cheek);
                Tint=FMath::Lerp(Tint,Dye(0xc56e59),float(.61*Cheek+.11*Nose(Y,Z)));
                Tint=FMath::Lerp(Tint,Dye(0x885340),float(.59*Shadow+Crease+.33*Chin+Spot));
                Tint*=float(1.-.21*Ease(14.5,18.8,Z)-.13*Ease(-.4,-3.9,Z)+Speckles.FRandRange(-.034,.034));
            }
            int K=Head.Add(P,N,Tint);
            if(I&&J){int B=K-Sides-2; Head.Face(B,B+1,K);Head.Face(B,K,K-1);}
        }
    }
}
// Follow the curved cheek or brow with a soft, tapered line.
template<typename Curve>
void Stroke(Clay& M,Curve At,double R,Color Tone)
{
    auto Width=[&](double T){double D=R*(.10+.90*FMath::Sin(T*UE_PI));return Point(D,D*.63);};
    Sweep(M,At,[](double){return V(1,0,0);},Width,Tone,21,7);
}
void Eyes(Clay& Lids,Clay& Lights,double S)
{
    // Paint the iris on the same curved surface as the eye. The upper
    // lid cuts off its top and the pupil stays clear from oblique views.
    auto Eye=[](double T,double F,double Side){
        double Y=Side*(3.77+T*1.82);
        double K=FMath::Pow(FMath::Max(0.,1-T*T),.76);
        double Z=.062*T+K*(-.61+1.37*F-.094*T*F);
        double D=.11+.52*K*(1.-.68*Sq(2*F-1));
        return V(SurfaceX(Y,EyeHeight+Z)+D,Y,Z);
    };
    constexpr int W=59,H=26;
    for(int J=0;J<=H;++J)for(int I=0;I<=W;++I){
        double T=I*2./W-1,F=J/double(H);
        V P=Eye(T,F,S);
        double U=P.Y*S-3.72,Vt=P.Z-.094;
        double R=FMath::Sqrt(Sq(U)+Sq(Vt));
        double Angle=FMath::Atan2(Vt,U);
        double Ray=.096*FMath::Cos(Angle*19.)+.065*FMath::Cos(Angle*11.+R*6);
        Color White=FMath::Lerp(Dye(0xe2d8c5),Dye(0xbf8977),float(Ease(.66,1.,FMath::Abs(T))));
        Color Tint=FMath::Lerp(Dye(0xdce6e7),Dye(0x667884),float(Ease(-.57,.57,Vt)));
        Tint*=float(1.+Ray+.19*Bell(R-.59,.11));
        Tint=FMath::Lerp(Tint,Dye(0x374249),float(Ease(.72,.93,R)));
        Tint=FMath::Lerp(Tint,Dye(0x15151a),float(1.-Ease(.44,.53,R)));
        Tint=FMath::Lerp(Tint,White,float(Ease(.92,1.01,R)));
        Tint*=float(1.-.47*Ease(.64,1.,F));
        int K=Lids.Add(P,V(1,(.28+.61*T)*S,.51*Vt).GetSafeNormal(),Tint);
        if(I&&J){
            int B=K-W-2;
            if(S>0){Lids.Face(B,B+1,K);Lids.Face(B,K,K-1);}
            else{Lids.Face(B,K,B+1);Lids.Face(B,K-1,K);}
        }
    }
    // Both fleshy lid rolls compress with the lashes when she blinks.
    Stroke(Lids,[&](double T){return Eye(T*2-1,1,S)+V(-.03,0,.23);},.302,Dye(0xba816a));
    Stroke(Lids,[&](double T){return Eye(T*2-1,0,S)+V(-.012,0,-.13);},.201,Dye(0xd5987b));
    Stroke(Lids,[&](double T){return Eye(T*2-1,1,S)+V(.108,0,.01);},.134,Dye(0x52362e));
    Stroke(Lids,[&](double T){return Eye(T*2-1,.0,S)+V(.092,0,-.013);},.067,Dye(0x965c47));
    V Shine=Eye(-.15*S,.68,S);
    Lights.Egg(Shine+V(.086,0,0),{.066,.158,.145},Dye(0xfff5e4,1.57),12,7);
    Lights.Egg(Eye(.22*S,.26,S)+V(.093,0,0),V(.061),Dye(0xd7eeff,1.05),9,6);
}
}
void Portrait(Clay& Head,Clay& Lids,Clay& Lights,Clay& Brows)
{
    Skin(Head);
    Coiffure(Head);
    for(double S:{-1.,1.}){
        Head.Egg({0,S*8.94,5.7},{2.1,1.33,3.24},Dye(0xc78869),17,12);
        Head.Egg({1,S*9.09,2.64},V(.49),Dye(0xc19b57));
        Head.Rod({1,S*9.09,2.5},{1.1,S*9.19,1.15},.13,.12,Dye(0xcfa75f));
        Head.Egg({1.1,S*9.19,1.12},{.41,.41,.69},Dye(0xc3c9bc));
        Eyes(Lids,Lights,S);
        auto Brow=[&](double T){
            return SkinPoint(S*(1.55+5.31*T),11.32+(.83+.13*S)*FMath::Sin(UE_PI*T)-.73*T,.064);
        };
        Stroke(Brows,Brow,.312,Dye(0x827468));
        for(int I=0;I<4;++I)
            Stroke(Brows,[&](double T){return Brow(.034*I+.83*T)+V(.16,0,(I-1.5)*.095+.09*FMath::Sin(T*6));},
                .052,Dye(I%2?0xa99b8c:0x6d6057));
        Stroke(Head,[&](double T){return SkinPoint(S*(1.98+3.69*T),9.89+.67*FMath::Sin(UE_PI*T)-.19*T,.05);},.079,Dye(0xa66952));
        Stroke(Head,[&](double T){return SkinPoint(S*(.69+.91*T),4.19+.17*FMath::Sin(UE_PI*T),.075);},.128,Dye(0x814938));
        for(int I=0;I<2;++I)
            Stroke(Head,[&](double T){return SkinPoint(S*(5.51+(1.57+.29*I)*T),
                9.01-.24*I+(.19-.48*I)*T-.106*FMath::Sin(T*UE_PI),.044);},.052,Dye(0xb98068));
    }
    for(int I=0;I<2;++I){
        Stroke(Head,[&](double U){
            double Y=(2*U-1)*(4.72-I*.84);
            return SkinPoint(Y,13.36+I*.76-.13*FMath::Cos(Y*1.25)+.08*FMath::Sin(Y*2+I),.051);
        },.055,Dye(0xc48f73));
    }
    // A slightly uneven closed smile. The vermilion fades into the cheek.
    constexpr int Width=48,Rows=14;
    for(int J=0;J<=Rows;++J)for(int I=0;I<=Width;++I){
        double U=2.*I/Width-1,F=2.*J/Rows-1;
        double Corner=(1.-U*U);
        double Seam=1.49+.64*U*U+.098*U-.082*Bell(U,.19);
        double Z=Seam+Corner*F*(F>0?.44-.105*Bell(U,.18):.55);
        V P=SkinPoint(3.14*U,Z,.043+(.22+.105*FMath::Sin(UE_PI*FMath::Abs(F)))*Corner*(1.-F*F));
        V N=V(1,.37*U,.47*F).GetSafeNormal();
        Color Shade=Dye(F<0?0xc88170:0xad695a);
        Shade=FMath::Lerp(Shade,Dye(0x763e37),float(Bell(F,.17)));
        Shade=FMath::Lerp(Shade,Dye(0xd3997c),float(Ease(.63,1.,FMath::Abs(F))));
        int K=Head.Add(P,N,Shade);
        if(I&&J){int B=K-Width-2;Head.Face(B,B+1,K);Head.Face(B,K,K-1);}
    }
}
