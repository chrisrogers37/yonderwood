#include "Evening.h"
#include "Woodwork.h"
#include "BreezeResponse.h"
#include "Stock.h"
#include "RainShelter.h"
#include "StormCloth.h"
#include "StormWater.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace MarketWind
{
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const V Cart(-12788,-224,-560);

// Broken crests in two rows so the far side still catches light above
// the near rim at low water. Keep within +/-52 by +/-15 cm before drift.
void WaterMarks(Clay& M)
{
    const Color Light=Dye(0xa7ccca),Shade=Dye(0x38585f);
    auto Stroke=[&](double U,double W,double Length,double Rise,double Width,Color Tint){
        const V P(U,W,0),Span(Length,Rise,0);
        M.Quad(P-Span,P-Y*Width,P+Span,P+Y*Width,Tint);
    };
    for(double S:{-1.,1.}){
        Stroke(-33*S,11*S,13,1.6,1.1,Light);
        Stroke(-13*S,12.4*S,4,-.3,.65,Light);
        Stroke(-26*S,8*S,16,1.1,1.25,Shade);
        Stroke(11*S,4*S,10,-1,.85,Light);
        Stroke(26*S,3*S,3,.2,.5,Light);
        Stroke(36*S,8*S,15,-1.3,1.,Shade);
    }
}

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

// An unsigned study of the landing. Keep the nail in the wall and draw
// in local coordinates so the pencil marks travel with the paper.
const V SheetUp=(Z+Y*.065).GetSafeNormal();
const V Nail=V(-13070,540,-416)+SheetUp*18;
const FName RiverStudy(TEXT("RiverStudy"));

void Charcoal(Clay& M)
{
    const V Right=SheetUp^X;
    auto Paper=[&](double U,double H){return Right*U+SheetUp*(H-18);};
    M.Quad(Paper(-18,-18),Paper(-18,21),Paper(17,22),Paper(17,-16),Surface(Dye(0xe0c389),.8f));
    M.Tri(Paper(-18,-18),Paper(-17,-10)-X*2,Paper(-9,-17.6)-X*.35,Dye(0xc3a364));
    const Color Ink=Surface(Dye(0x382f29),.8f);
    FRandomStream Scratch(244);
    auto Line=[&](double A,double B,double C,double D,double R=.22){
        V L=Paper(A,B)-X*.31,Q=Paper(C,D)-X*.31;
        M.Rod(L,Q,R,R*.62,Ink,5);
        M.Rod(L+SheetUp*Scratch.FRandRange(-.4,.4),Q+SheetUp*.32,R*.56,.022,Ink,4);
    };
    // A low skiff tied to a post, an oar resting across the gunwales.
    Line(-12,1,-6,-5,.4); Line(-6,-5,6,-5,.4); Line(6,-5,12,2,.4);
    Line(-12,1,0,-1,.32); Line(0,-1,12,2,.34);
    Line(-12,1,-2,3); Line(-2,3,12,2);
    Line(-6,0,-2,2); Line(1,-.5,5,2);
    Line(-5,5,9,-8,.34); Line(7,-6,11,-9,.54);
    Line(-15,-3,-15,6,.45); Line(-13,-3,-13,5); Line(-15,6,-13,5);
    Line(-15,3,-12,1); Line(-15,2,-12,1);
    for(int I=0;I<8;++I)Line(-9+I*2,-1,-6.5+I*2,-4.7,.16);
    // The far bank disappears beneath a leaning willow.
    Line(-15,6,-5,5); Line(1,5,14,6);
    Line(13,6,10,12,.43); Line(10,12,3,15,.32); Line(15,6,12,13);
    Line(12,13,7,16); Line(7,16,-4,14);
    for(int I=0;I<6;++I)Line(-3+I*2.,14,-4+I*2.,7+I%3*1.5,.16);
    for(int I=0;I<7;++I){
        double U=I%2?3-I:-11+I*.7,H=-7-I;
        Line(U,H,U+Scratch.FRandRange(4,10),H+.4,.18);
    }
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
    Clay Ripples;
    WaterMarks(Ripples);
    for(int I=0;I<2;++I){
        auto* Level=Parts.FindChecked(StockPart(TEXT("TroughWater"),I)).Get();
        Parts.Add(StockPart(TEXT("TroughBreeze"),I),Ripples.Mount(Root,Lit,Level,false));
    }
    FRandomStream G(Map.Seed+813);
    Clay Details;
    Flour(Details,G);
    Shards(Details);
    Details.Rod(Nail+X*6,Nail-X*1.6,.6,.88,Surface(Dye(0x382f29),.8f));
    Tracks(Details,G);
    Details.Mount(Root,Grain,Land,false);
    Clay Drawing;
    Charcoal(Drawing);
    auto* Sheet=Drawing.Mount(Root,Grain,Land,false);
    Sheet->SetRelativeLocation(Nail);
    Parts.Add(RiverStudy,Sheet);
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
    const auto Tip=Farm::Storm::TipOffset(Storm.Breeze,1.);
    Wind->SetVectorParameterValue(TEXT("Breeze"),Color(Tip.X,Tip.Y,Tip.Z,0));
    // Keep the original dry trough response. Shelter attenuates the
    // storm on wet days, with air still blowing in through the open sides.
    const auto Wave=BreezeResponse::Trough(Storm.Breeze);
    for(int I=0;I<2;++I){
        auto* Marks=Parts.FindChecked(StockPart(TEXT("TroughBreeze"),I)).Get();
        const V P=Marks->GetAttachParent()->GetComponentLocation();
        const double Local=Farm::StormWater::WetTrough(Storm.Rain,RainShelter::Exposure(P.X,P.Y,P.Z));
        const FTransform Drift(FQuat::Identity,V(Local*Wave.Xcm,Local*Wave.Ycm,Wave.LocalZcm),
                               V(.32+Local*(Wave.WidthScale-.32),1,1));
        Marks->SetRelativeTransform(Drift);
    }
}

void AWalker::ShowMarketBreeze()
{
    using namespace MarketWind;
    const double T=Day.Time;
    auto Exposed=[](const V& P){return RainShelter::Exposure(P.X,P.Y,P.Z);};
    const V Cord=V(-236,-1369,4).GetSafeNormal();
    // The last pin is furthest upwind. Let each pennant catch the front
    // in turn, with a quicker flutter along the loose edges.
    for(int I=0;I<MarketFlags.Num();++I){
        const double LocalTime=Farm::Storm::FlagTime(T,I,MarketFlags.Num());
        const double Swing=Farm::Storm::FlagAngle(Storm.History.At(LocalTime),LocalTime,I,
            Exposed(MarketFlags[I]->GetComponentLocation()));
        MarketFlags[I]->SetRelativeRotation(FQuat(Cord,Swing));
    }
    // The heavy scalloped canvas turns more slowly around its fixed rail.
    auto* Skirt=Parts.FindChecked(TEXT("AppleValance")).Get();
    const auto Canvas=Storm.History.At(T-Farm::Storm::AwningDelay);
    const double HemAngle=Farm::Storm::AwningAngle(Canvas,Exposed(Skirt->GetComponentLocation()));
    Skirt->SetRelativeRotation(FQuat(X,HemAngle));

    const auto& Air=Storm.Air;
    // Stepping close shelters the sheet. The bottom edge lifts away
    // from the wall in a gust, rotating about the fixed pin.
    const double Exposure=Ease(170.,280.,V::Dist2D(Position,Nail));
    const double Lift=Farm::Storm::PaperAngle(Air,Exposure*Exposed(Nail));
    Parts.FindChecked(RiverStudy)->SetRelativeRotation(FQuat(Y,Lift));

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
