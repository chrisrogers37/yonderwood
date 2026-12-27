#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
const FName Skimmer(TEXT("BridgePebble")),Spray(TEXT("BridgeSpray"));
const FName Rings[]={TEXT("BridgeRippleA"),TEXT("BridgeRippleB"),TEXT("BridgeRippleC")};
constexpr double Flick=.20,Impact=.98;

// The handrail follows the chord between the two posts, not the crown
// of the deck. The lighter board caps the old round rail between them.
void RailCap(Clay& M,V Top,V Along,V Up)
{
    FRandomStream G(8501);
    const V Across(0,1,0);
    EasedBoard(M,Top-Up*3,Along*54.5,Across*9.1,6,Dye(0xa9754d));
    for(double Side:{-1.,1.}){
        V End=Top+Along*(Side*62.5);
        V Post=Valley::At(XY(End),100.5);
        EasedBoard(M,Post+Up*.6,{9.25,0,0},{0,9.25,0},2.4,Dye(0x836047));
        // Split oak pins, sawn flush, and old iron through the post.
        for(double X:{29.,49.}){
            V P=Top+Along*(Side*X);
            M.Rod(P-Up,P+Up*.08,1.17,1.17,Dye(0x5e3724),11);
            M.Rod(P,P+Up*.19,.99,.92,Dye(0xc69261),9);
            M.Rod(P+Up*.18-Along*.93,P+Up*.18+Along*.76,.09,.035,Dye(0x472517),5);
        }
        for(double Depth:{13.5,54.5}){
            V Bolt=Post-Across*8.4-V(0,0,Depth);
            M.Rod(Bolt,Bolt-Across*.45,3,2.87,Dye(0x4c372a),10);
            M.Rod(Bolt-Across*.45,Bolt-Across*1.4,1.76,1.39,Dye(0x817065),6);
        }
        // Small wet cushions at the sheltered joints, with a few
        // yellow-green tips creeping over the lip of the repair.
        for(int I=0;I<26;++I){
            V P=Top+Along*(Side*G.FRandRange(51,54.5))+Across*G.FRandRange(-8.8,8.8);
            double R=G.FRandRange(.36,1.72);
            M.Egg(P,{R,.84*R,.6*R},Dye(I%3?0x68703b:0xa6a652,G.FRandRange(.73,1.12)),6,4);
        }
    }
    for(int I=0;I<25;++I){
        V P=Top+Along*G.FRandRange(-47,47)+Across*G.FRandRange(-8.2,8.2)+Up*.04;
        V GrainLine=Along*G.FRandRange(1,6);
        M.Tri(P-GrainLine,P-Across*G.FRandRange(.06,.28),P+GrainLine,
              Dye(I%3?0x714427:0xc99867));
    }
    // A knife-cut trout. Each nick has a pale rim on just one side.
    const V Fish=Top+Along*15+Up*.105;
    auto Cut=[&](double X,double Y,double A,double B){
        V P=Fish+Along*X+Across*Y,Q=Fish+Along*A+Across*B;
        M.Rod(P,Q,.29,.17,Dye(0x50311e),6);
        M.Rod(P-Across*.26,Q-Across*.26,.12,.08,Dye(0xf1c78c),5);
    };
    for(double S:{-1.,1.}){
        Cut(7,0,1,3*S);
        Cut(1,3*S,-4,0);
        Cut(-4,0,-8,2.5*S);
    }
    Cut(-8,-2.5,-8,2.5);
    Cut(2,1.9,2.6,-1.85);
    M.Egg(Fish+Along*4+Across*.33,{.48,.48,.18},Dye(0x391f14));
}

// Flattened, slightly off-centre river-worn stones. A pale seam across
// the top follows the surface as it turns under the edge.
void FlatStone(Clay& M,V Center,V Radius,FRotator R,Color Tint)
{
    int First=M.Points.Num();
    M.Egg(Center,Radius,Tint,24,12,R);
    for(int I=First;I<M.Points.Num();++I){
        V D=R.UnrotateVector(M.Points[I]-Center)/Radius;
        D.X*=1+.13*D.Y;
        D.Z=FMath::Clamp(D.Z,-.82,.94);
        double Seam=FMath::Abs(D.X-.29*D.Y+.34);
        M.Points[I]=Center+R.RotateVector(D*Radius);
        M.Colors[I]=Surface(FMath::Lerp(Tint,Dye(0xf6ebcd),float(.83*Ease(.16,.022,Seam))),.5f);
    }
}

void SplashCrown(Clay& M)
{
    FRandomStream G(903);
    // A thin cupped wall breaks into individual drops at its lip.
    auto Edge=[](int I){
        double A=UE_PI*(I%36)/18;
        double H=.34+.13*FMath::Sin(5*A)+.17*FMath::Cos(9*A);
        return V(FMath::Cos(A),FMath::Sin(A),0)*(.35+.34*H)+V(0,0,H);
    };
    for(int I=0;I<36;++I){
        V P=Edge(I),Q=Edge(I+1);
        V Base(.53,.53,0),Lip(.96,.96,.82);
        M.Quad(P*Base,Q*Base,Q*Lip,P*Lip,Dye(0x88c5ca));
        M.Quad(P*Lip,Q*Lip,Q,P,Dye(0xdbf6ed));
        if(I%2)continue;
        V Tip=P*G.FRandRange(1.3,1.8);
        Tip.Z=G.FRandRange(.35,1.);
        double R=G.FRandRange(.86,2.05);
        M.Egg(Tip,{R/25,R/25,1.7*R/23},Dye(I%3?0xdcf6f0:0x9ed7db),6,4);
    }
}

void Ripple(Clay& M,int Band)
{
    // Scale uniformly so the crests always lie parallel to the current.
    const double Slope=Valley::Water({0,1})-Valley::Water({0,0});
    auto Rim=[&](double A,double Radius){
        double Y=Radius*FMath::Sin(A);
        return V(Radius*FMath::Cos(A),Y,Y*Slope);
    };
    for(int J=0;J<64;++J){
        double A=J*UE_PI/32,B=A+UE_PI/32;
        double Foam=FMath::Sin(5*A+Band*2.1)+.5*FMath::Sin(9*A-Band);
        if(Foam<-.95)continue;
        double W=(.052+.019*Foam)/(1+.2*Band);
        M.Quad(Rim(A,1-W),Rim(A,1),Rim(B,1),Rim(B,1-W),
               Dye(Band?0xabdad4:0xe1f5e5,.92+.24*Foam));
        M.Quad(Rim(A,1),Rim(A,1+W*.65),Rim(B,1+W*.65),Rim(B,1),Dye(0x265f6e));
    }
}
}

void AWalker::BridgeStones()
{
    const V P=StoneSpot();
    const double Rise=Valley::Deck(XY(P)+Point(62.5,0))-Valley::Deck(XY(P)-Point(62.5,0));
    const V Along=V(125,0,Rise).GetSafeNormal(),Across(0,1,0),Up=Along^Across;
    const V Top=P-Up*2.15;
    Clay Beam,Pebble,Drops;
    RailCap(Beam,Top,Along,Up);
    auto Stone=[&](double X,double Y,V R,double Turn,uint32 Tint){
        FlatStone(Beam,Top+Along*X+Across*Y+Up*(R.Z*.8),R,
                  (Along.Rotation().Quaternion()*FRotator(0,Turn,0).Quaternion()).Rotator(),Dye(Tint));
    };
    Stone(-23,2,{4.6,3.5,1.9},-27,0xad5c3a);
    Stone(-17,-4,{3.8,2.9,1.6},18,0xc9b590);
    Stone(-11.8,2.9,{5.4,3.8,2.3},13,0x3c504e);
    Stone(0,0,{6,4.6,2.65},-12,0x617681);
    auto* Root=Land->GetOwner();
    Beam.Mount(Root,Grain,Land);
    // The smaller skimmer starts inside the last stone in the pile, so
    // the hand can flick again without a pebble popping back into view.
    FlatStone(Pebble,V::ZeroVector,{4.9,3.75,1.82},FRotator(0,-12,0),Dye(0x859fab));
    Parts.Add(Skimmer,Pebble.Mount(Root,Grain,Land));
    for(int I=0;I<UE_ARRAY_COUNT(Rings);++I){
        Clay Crest;
        Ripple(Crest,I);
        Parts.Add(Rings[I],Crest.Mount(Root,Lit,Land,false));
    }
    SplashCrown(Drops);
    Parts.Add(Spray,Drops.Mount(Root,Lit,Land,false));
    ShowStones();
}

void AWalker::ShowStones()
{
    const double Age=Day.Yard.StoneAge;
    const V P=StoneSpot();
    // Aim upstream into the bend. The straight drop below the post
    // would hit the bank, and the cap would hide the landing.
    constexpr double Y=-440;
    const Point PoolCenter(Valley::Stream(Y),Y);
    const V Hit(PoolCenter,Valley::Water(PoolCenter));
    auto Stone=Parts.FindChecked(Skimmer);
    double T=Age<3.8?FMath::Clamp((Age-Flick)/(Impact-Flick),0.,1.):0.;
    V Path=FMath::Lerp(P,Hit,T)+V(0,0,490*Sq(Impact-Flick)*T*(1-T));
    Stone->SetVisibility(Age>=Flick && Age<Impact);
    Stone->SetRelativeLocationAndRotation(Path,FRotator(95*T,650*T,-170*T));

    // Follow the same breeze and downstream speed as Landscape's foam.
    double Since=Age-Impact;
    const double WaveZ=FMath::Sin(Day.Time*1.8);
    const double Down=Y-36*Since;
    const Point Center(Valley::Stream(Down),Down);
    const V SurfacePoint(Center,Valley::Water(Center)+WaveZ+2.45);
    auto Splash=Parts.FindChecked(Spray);
    bool Falling=Since>=0 && Since<.43;
    Splash->SetVisibility(Falling);
    if(Falling){
        double R=6+78*Since,H=1+490*Since*(.43-Since);
        Splash->SetRelativeLocation(SurfacePoint);
        Splash->SetRelativeScale3D({R,R,H});
    }
    for(int I=0;I<UE_ARRAY_COUNT(Rings);++I){
        auto Crest=Parts.FindChecked(Rings[I]);
        double S=Since-.25*I;
        bool Visible=S>=0 && S<2.22;
        Crest->SetVisibility(Visible);
        if(Visible){
            Crest->SetRelativeLocation(SurfacePoint-V(0,0,6*Ease(1.43,2.22,S)));
            Crest->SetRelativeScale3D(V(5+43*S-4*S*S));
        }
    }
}
