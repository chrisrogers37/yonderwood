#include "Evening.h"
#include "Woodwork.h"
#include "ValleyAir.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace MarketWind
{
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const V Cart(-12788,-224,-560);

// Leave flecks of the grain visible through the flour.
void Flour(Clay& M,FRandomStream& G)
{
    V P=Cart+V(34,-40.24,83);
    auto Dab=[&](double U,double W,double R,double H){
        V C=P+X*U+Z*W;
        for(int I=0;I<48;++I){
            double Angle=I*2.4,F=FMath::Sqrt((I+.5)/48);
            V A=C+X*(R*F*FMath::Cos(Angle))+Z*(H*F*FMath::Sin(Angle));
            double S=G.FRandRange(.13,.52);
            M.Tri(A-X*S,A+Z*S*1.3,A+X*(S*.67)-Z*S,Surface(Dye(0xffeac4,G.FRandRange(.67,1.1)),.8f));
        }
    };
    Dab(-.1,-.32,2.65,2.03);
    Dab(2.41,-1.06,1.2,1.66);
    Dab(-3.42,.74,.78,1.24);
    for(int I=0;I<4;++I){
        double U=-2+I*1.6;
        Dab(U,1.98,.6,.85);
        Dab(U*1.23,3.62-(I==3?.74:0),.53,I==1?1.15:.84);
    }
}

void Shards(Clay& M)
{
    // The same cream slip and blue-green glaze as the borrowed jar.
    for(int I=0;I<3;++I){
        Point Foot(-13968+I*15,-2443+(I==1?14:0));
        V P=Valley::At(Foot,1.75);
        V U=FRotator(0,32+I*136,0).Vector(),W=Z^U;
        V A=P-U*(6-I)-W*5,B=P+U*5-W*4,C=P+W*8+Z*2;
        Color Glaze=Surface(Dye(0x187576),.8f),Raw=Dye(0xa55934);
        M.Tri(A,B,C,Glaze);
        M.Tri(A+Z*.06,FMath::Lerp(A,B,.92)+Z*.06,FMath::Lerp(A,C,.24)+Z*.06,Dye(0xffda8b));
        for(V End:{A,B})M.Quad(End,C,C-Z*1.8,End-Z*1.8,Raw);
        M.Quad(A,B,B-Z*1.8,A-Z*1.8,Raw);
    }
}

// An unsigned bird study pinned just around the corner of the stall.
void Charcoal(Clay& M)
{
    V P(-13070,540,-416);
    V Up=(Z+Y*.065).GetSafeNormal(),Right=Up^X;
    auto Paper=[&](double U,double H){return P+Right*U+Up*H;};
    M.Quad(Paper(-18,-18),Paper(17,-16),Paper(17,22),Paper(-18,21),Surface(Dye(0xe0c389),.8f));
    M.Tri(Paper(-18,-18)-X*.35,Paper(-9,-17.6)-X*.35,Paper(-17,-10)-X*2,Dye(0xc3a364));
    const Color Ink=Surface(Dye(0x382f29),.8f);
    M.Rod(P+Up*18+X*6,P+Up*18-X*1.6,.6,.88,Ink);
    FRandomStream Scratch(244);
    auto Line=[&](double A,double B,double C,double D,double R=.22){
        V L=Paper(A,B)-X*.31,Q=Paper(C,D)-X*.31;
        M.Rod(L,Q,R,R*.62,Ink,5);
        M.Rod(L+Up*Scratch.FRandRange(-.4,.4),Q+Up*.32,R*.56,.022,Ink,4);
    };
    Line(-15,-8,15,-5,.43); Line(-7,-7,-13,-4); Line(4,-7,11,-9);
    Line(-7,3,-11,-5); Line(-11,-5,-5,-2); Line(-6,-1,-3,-3);
    Line(-7,3,-4,8); Line(-4,8,-3,12); Line(-3,12,1,14);
    Line(1,14,5,13); Line(5,13,7,10); Line(7,10,15,8,.32);
    Line(15,8,6,8); Line(6,8,5,2); Line(5,2,2,-2); Line(2,-2,-3,-3);
    Line(-2,-3,-3,-7); Line(-3,-7,0,-6); Line(0,-2,0,-6); Line(0,-6,3,-6);
    for(int I=0;I<8;++I){
        double U=I*.75;
        Line(-6+U,4+U*.4,-9+U,-3+U*.28,.17);
        Line(-4+.48*I,10+.2*I,-2+.48*I,11+.17*I,.12);
    }
    Line(-3,8,3,9,.4); Line(3,9,4,8);
    M.Egg(Paper(3.6,10.6)-X*.32,{.2,.85,.88},Ink,8,5);
    M.Egg(Paper(3.8,10.94)-X*.55,{.12,.2,.18},Dye(0xfbe6b9),6,4);
}

void Tracks(Clay& M,FRandomStream& G)
{
    for(double Side:{-1.,1.}){
        // Grass pressed by the iron tyres widens toward the bend.
        auto Rut=[&](double T){
            V P=Cart+V(480*T,52*Side-157*T*T,0);
            return Valley::At(XY(P),.94);
        };
        for(int I=0;I<45;++I){
            double T=I/45.;
            if(G.FRand()<T*T*.84)continue;
            V P=Rut(T),Q=Rut(T+.022);
            V D=Y*G.FRandRange(2.4,5.8);
            M.Quad(P-D,Q-D,Q+D,P+D,Surface(Dye(I%3?0x78613c:0x705d38,G.FRandRange(.8,1.04)),.4f));
        }
    }
    for(int I=0;I<118;++I){
        V A=FRotator(0,137.5*I,0).Vector();
        V P=Valley::At(XY(Cart+A*G.FRandRange(37,183)),1.54);
        V U=FRotator(G.FRandRange(0,9),G.FRandRange(-75,75),0).Vector();
        M.Rod(P,P+U*G.FRandRange(5,18),.28,.15,Dye(0xc6a05c,G.FRandRange(.6,1.2)),4);
    }
}
}

void AWalker::MarketBreeze()
{
    using namespace MarketWind;
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+813);
    Clay Details;
    Flour(Details,G);
    Shards(Details);
    Charcoal(Details);
    Tracks(Details,G);
    Details.Mount(Root,Grain,Land,false);
    Clay Valance;
    for(int I=-5;I<5;++I){
        Color Canvas=Surface(Dye(I%2?0xc18a40:0xf5dfab),.8f);
        for(int K=0;K<8;++K){
            auto Edge=[&](int N){
                double T=N/8.;
                return X*(I*34+34*T)+Y*(1+FMath::Sin(T*UE_PI)*3)-Z*(18+7*FMath::Sin(T*UE_PI));
            };
            V A=Edge(K),B=Edge(K+1);
            Valance.Quad(X*A.X,X*B.X,B,A,Canvas);
            Valance.Quad(A,B,B-Z*2,A-Z*2,Surface(Dye(0x8f4723),.8f));
        }
    }
    auto* Skirt=Valance.Mount(Root,Grain,Land);
    Skirt->SetRelativeLocation({-13045,-1246,-327});
    Parts.Add(TEXT("AppleValance"),Skirt);
    for(int I=0;I<14;++I){
        Clay M;
        Color C=Dye(I%2?0xbb7e37:0xb0973d);
        V Tip(9,0,0),Mid(4,0,1.3);
        for(double S:{-1.,1.}){
            V U(4,2.7*S,.4);
            M.Tri(V::ZeroVector,U,Mid,C); M.Tri(Mid,U,Tip,C*.82f);
        }
        MarketLeaves.Add(M.Mount(Root,Lit,Land,false));
    }
}

void AWalker::ShowValleyBreeze()
{
    // Vertex alpha already weights the displacement from root to tip.
    const auto Air=ValleyAir::Sample(Day.Time);
    const double Bend=3.8*Air.Gust+7.6*Air.Sway;
    Wind->SetVectorParameterValue(TEXT("Breeze"),
        Color(Bend-1.2*Air.Cross,.32*Bend+3.75*Air.Cross,-.055*Bend,0));
}

void AWalker::ShowMarketBreeze()
{
    using namespace MarketWind;
    const double T=Day.Time;
    const V Cord=V(-236,-1369,4).GetSafeNormal();
    // The last pin is furthest upwind. Let each pennant catch the front
    // in turn, with a quicker flutter along the loose edges.
    for(int I=0;I<MarketFlags.Num();++I){
        const double LocalTime=T-(MarketFlags.Num()-1-I)*.115;
        const auto Breeze=ValleyAir::Sample(LocalTime);
        const double Flick=FMath::Sin(6.1*LocalTime+I*1.7);
        const double Swing=.13+.46*Breeze.Gust+.21*Breeze.Sway+(.022+.075*Breeze.Gust)*Flick;
        MarketFlags[I]->SetRelativeRotation(FQuat(Cord,Swing));
    }
    // The heavy scalloped canvas turns more slowly around its fixed rail.
    const auto Canvas=ValleyAir::Sample(T-.48);
    const double HemAngle=.045+.26*Canvas.Gust+.115*Canvas.Sway+.08*Canvas.Cross;
    Parts.FindChecked(TEXT("AppleValance"))->SetRelativeRotation(FQuat(X,HemAngle));

    const auto Air=ValleyAir::Sample(T);
    for(int I=0;I<MarketLeaves.Num();++I){
        // Keep the loop ends buried. Integrated travel slows the tumbling
        // during a lull without reversing or skipping a leaf.
        double F=FMath::Fmod(Air.Travel*(.069+.005*(I%5))/25.+.618*I,1.);
        const double Rise=FMath::Sin(UE_PI*F);
        const double Hop=FMath::Sin(F*10+I);
        Point P(-14170+I*77+692*F,-1060+I%5*87+221*F+66*FMath::Cos(8*F+I));
        V Location=Valley::At(P,-10+Rise*(17+Hop*Hop*(18+9*(I%4))*(.55+.95*Air.Gust)));
        MarketLeaves[I]->SetRelativeLocationAndRotation(Location,FRotator(670*F+I*52,160+F*370,360*F));
    }
}
