#include "Stock.h"
#include "Evening.h"
#include "Woodwork.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

// The hand and the cover share the same draped surface.
FVector Farm::BlanketSurface(double U,double T)
{
    double Fold=1.3*FMath::Sin(29*U+T)+.7*FMath::Cos(T*5-18*U);
    double R=1-.13*Sq(2*U-1);
    return V(-42+U*73,(41*R+Fold)*FMath::Sin(T),56+(46*R+Fold)*FMath::Cos(T)-4*Sq(2*U-1));
}

namespace
{
void Hay(Clay& M,FRandomStream& G,V Base,double Width,double H,int Count)
{
    for(int I=0;I<Count;++I)
    {
        V Foot=Base+V(G.FRandRange(-Width,Width),G.FRandRange(-.39,.39)*Width,0);
        V Bow(G.FRandRange(-.32,.32)*H,G.FRandRange(-.25,.25)*H,H*G.FRandRange(.56,1.24));
        V Tip=Foot+Bow;
        V Knee=Foot+.63*Bow+V(0,0,H*.13);
        V Edge(.63,0,0);
        Color Straw=Dye(I%4?0xd1a75e:0x9f8837,G.FRandRange(.66,1.34));
        M.Quad(Foot-Edge,Foot+Edge,Knee+Edge*.57,Knee-Edge*.57,Straw*.8f);
        M.Tri(Knee-Edge*.57,Knee+Edge*.57,Tip,Straw);
        if(I%9==0)M.Egg(Tip,{.73,.73,2.3},Straw,5,3);
    }
}

// The same undyed stripes run down both ends of the wool.
Color WoolBand(int Band)
{
    if(Band==0||Band==4||Band==6)return Dye(0xe9c889);
    if(Band==2||Band==5)return Dye(0x463834);
    return Dye(Band%4==1?0xad492f:0x993b29);
}
void Cover(Clay& M,FRandomStream& G)
{
    constexpr int Bands=48,Length=22;
    auto Draped=[](int I,int J)
    {
        return BlanketSurface(I/double(Length),(J/double(Bands)-.5)*3.79);
    };
    for(int I=0;I<Length;++I)
    {
        for(int J=0;J<Bands;++J)
        {
            int Band=FMath::Min(J,Bands-1-J);
            Color Weave=WoolBand(I==0||I==Length-1?0:Band)*G.FRandRange(.93,1.06);
            M.Quad(Draped(I,J),Draped(I+1,J),Draped(I+1,J+1),Draped(I,J+1),Weave);
            if(Band==3&&I%2==0)
                M.Rod(Draped(I,J),Draped(I+1,J+1),.43,.43,Dye(0xeac693),5);
        }
        for(int J:{0,Bands}){
            V A=Draped(I,J);
            M.Rod(A,A+V(G.FRandRange(-1,1),0,G.FRandRange(-7,-4)),.67,.26,Dye(0xd7b475),5);
        }
    }
}
void Folded(Clay& M)
{
    for(int I=0;I<3;++I)
    {
        V A(0,0,2.5+I*4.8);
        M.Box(A,{56,35,4.9},WoolBand(1+6*(I%2)));
        for(int S:{-1,1})
        {
            M.Rod(A+V(-28,S*17.,0),A+V(28,S*17.,0),2.4,2.4,WoolBand(3),10);
            M.Rod(A+V(S*28.,-16,0),A+V(S*28.,16,0),2.48,2.48,WoolBand(1),10);
        }
    }
    for(int I=-8;I<=8;++I)
    {
        double X=I*1.69;
        double Y=16.+.6*FMath::Sin(3.*X);
        M.Rod({X-.4,Y,14.57},{X+.64,Y-1.03,14.96},.24,.27,Dye(0xffdb91),5);
        M.Rod({X,18,14},{X*.99,20.7,8.+FMath::Sin(X)*1.7},.5,.32,WoolBand(I%2?2:0),5);
    }
    for(int S:{-1,1})for(int I=0;I<7;++I)
    {
        V P(S*(27.6-1.6*I),0,14.74);
        M.Box(P,{1.63,36,.45},WoolBand(I));
        M.Box(P+V(0,19.3,-7.2),{1.63,.65,13.4},WoolBand(I));
    }
}
}

void AWalker::DressPaddock()
{
    auto* Root=Land->GetOwner();
    FRandomStream G(Map.Seed+109);
    Clay Oak,Iron,Straw,Ration,Fold,Rug,Handful;
    Oak.Joinery=true;
    const Point Rack=Valley::HayRack(),Rail=BlanketShelf();
    const V A=Valley::At(Rack,74),B=Valley::At(Rail,76);
    Map.Block(Rack,162,72);
    Color Dark=Dye(0x674226),Wood=Dye(0x95633b);
    for(int S:{-1,1})
    {
        V Left=A+V(-76,S*29.,0),Right=A+V(76,S*29.,0);
        for(V P:{Left,Right})
        {
            Hew(Oak,G,Valley::At(XY(P),-10),P+V(0,0,34),12,14,Dark);
            Iron.Box(P+V(0,0,23),{14,15,6},Dye(0x41352d));
            Iron.Egg(P+V(0,8,23),V(1.75),Dye(0x937858),7,4);
        }
        Hew(Oak,G,Left,A+V(76,S*29.,0),10,10,Wood);
        Hew(Oak,G,Left-V(0,0,42),Right-V(0,0,42),9,12,Dark);
        for(int I=-4;I<=4;++I)
        {
            V Base=A+V(I*15.,S*15.,-41);
            Hew(Oak,G,Base,Base+V(G.FRandRange(-3,3),S*16.,48),5,5,Wood);
        }
    }
    Oak.Box(A-V(0,0,42),{146,44,6},Dark);
    Straw.Egg(A-V(0,0,24),{69,22,19},Dye(0x9d702b));
    Hay(Straw,G,A-V(0,0,33),60,38,1150);
    Hay(Ration,G,A-V(0,0,11),57,46,1180);
    Hay(Handful,G,{0,0,-5},6,24,130);
    for(int I=0;I<1460;++I)
    {
        double Azimuth=G.FRandRange(0,2*UE_PI),Radius=FMath::Sqrt(G.FRand());
        Point P=Point(-265,-215)+Point(121*FMath::Cos(Azimuth),91*FMath::Sin(Azimuth))*Radius;
        V Stalk=FRotator(0,G.FRandRange(0,360),0).Vector();
        V Across(-Stalk.Y,Stalk.X,0);
        V Center=Valley::At(P,G.FRandRange(1,7)*(1-.59*Radius));
        Straw.Quad(Center-Stalk*14-Across,Center+Stalk*11,Center+Stalk*14+Across,Center-Stalk*9+Across,
                   Dye(I%3?0xc69846:0xd7b669,G.FRandRange(.58,1.13)));
    }
    Oak.Mount(Root,Grain,Land);
    Iron.Mount(Root,Lit,Land);
    Straw.Mount(Root,Lit,Land);
    Folded(Fold);
    Cover(Rug,G);
    Parts.Add(TEXT("RackHay"),Ration.Mount(Root,Lit,Land));
    Parts.Add(TEXT("Fold"),Fold.Mount(Root,Lit,Land));
    Parts[TEXT("Fold")]->SetWorldLocation(B);
    Parts.Add(TEXT("Cover"),Rug.Mount(Root,Lit,Parts.FindChecked(TEXT("Sheep"))));
    Parts.Add(TEXT("CarryWool"),Fold.Mount(Root,Lit,Eye,false));
    Parts[TEXT("CarryWool")]->SetRelativeScale3D(V(.46));
    Parts.Add(TEXT("CarryHay"),Handful.Mount(Root,Lit,Eye,false));
}

void AWalker::PoseSheep(float Dt)
{
    auto& D=Day;
    auto Piece=[&](FName N){return Parts.FindChecked(N).Get();};
    auto& Ewe=D.Ewe;
    const double T=D.Time;
    Piece(TEXT("RackHay"))->SetVisibility(!Ewe.Fed&&Ewe.Holding!=Supply::Hay);
    Piece(TEXT("Fold"))->SetVisibility(!Ewe.Warm&&Ewe.Holding!=Supply::Blanket);
    auto* Covering=Piece(TEXT("Cover"));
    Covering->SetVisibility(Ewe.Warm);
    const double Drape=Ease(0.,.45,D.Tuck);
    Covering->SetRelativeLocation({0.,0.,Drape*8.});
    Covering->SetRelativeScale3D({1.-.12*Drape,1.-.23*Drape,1.});
    Piece(TEXT("CarryHay"))->SetVisibility(Ewe.Holding==Supply::Hay&&D.Touch<=0);
    Piece(TEXT("CarryWool"))->SetVisibility(Ewe.Holding==Supply::Blanket&&D.Touch<.47&&D.Inspect<=0);
    const double Hand=D.Moving?FMath::Sin(D.Travel*.058)*.9:0;
    Piece(TEXT("CarryHay"))->SetRelativeLocationAndRotation({49,21,-17.5+Hand},FRotator(-26,18,0));
    const double Draw=Ease(.47,0.,D.Touch);
    const double Sway=D.Moving?FMath::Sin(D.Travel*.058-.6):0.;
    Piece(TEXT("CarryWool"))->SetRelativeLocationAndRotation(
        {64.-11.*Draw,8.-8.*Draw+.6*Sway,-27.+11.*Draw+Hand*.62},
        FRotator(-6.+4.*Draw,-77.-11.*Draw,2.*Sway));

    const double StrokeTime=2.8-D.Petting;
    const double Response=D.Withdrawing?Ease(0.,SheepStroke::Withdraw,D.StrokeLeft):1.;
    const double Pat=Response*Ease(0,.42,StrokeTime)*Ease(0,.75,D.Petting);
    // Follow the palm into the stroke, then ease back as it returns.
    const double Lean=Response*Ease(.42,1.15,StrokeTime)*(1.-Ease(1.15,1.68,StrokeTime));
    const double Relax=Response*Ease(.47,.85,StrokeTime)*(1.-Ease(1.22,1.85,StrokeTime));
    const double Welcome=Ease(0,.38,3.4-D.Welcome)*Ease(0,.82,D.Welcome);
    const double Feed=Ease(0,.41,5.-D.Chew)*Ease(0,.58,D.Chew);
    const double Attention=FMath::Max(Pat,Welcome);
    const bool Home=D.Pet==Sheep::Settled;
    const bool Still=Home&&!D.Moving&&D.Jump<=0&&D.Touch<=0&&!D.Meal.InHands()&&
        D.Petting<=0&&D.Chew<=0&&D.Tuck<=0&&D.Welcome<=0;
    Ewe.KeepCompany(T,(XY(Position)-D.Animal).Size(),Still);
    const double Calm=Ease(0,1,Ewe.AtEase());
    const double Cheek=Ease(0,1,Ewe.OfferCheek());
    const double TiltToRest=Ewe.Warm&&D.Tuck<=0?1.:0.;
    D.Rest=FMath::FInterpTo(D.Rest,TiltToRest,Dt,2.3);
    double Down=Ease(0,1,D.Rest);
    double Breath=1.4*FMath::Sin(T*2.57);
    FRotator Turn(0,D.SheepHeading,0);
    // Follow the local slope so the bedding meets the belly on the uphill side.
    Point Forward=XY(Turn.Vector());
    Turn.Pitch=FMath::RadiansToDegrees(FMath::Atan2(Valley::Height(D.Animal+Forward*32)-Valley::Height(D.Animal-Forward*32),64.));
    Piece(TEXT("Sheep"))->SetWorldLocationAndRotation(Valley::At(D.Animal,(Home?3.:0.)-18*Down+Breath*.42),Turn);
    // Ease into grazing as the hooves settle. Lift sooner on invitation,
    // even when the player is still too close to take a step.
    const bool Roaming=D.Pet==Sheep::Roaming;
    const bool Grazing=D.Pet==Sheep::Grazing||D.Pet==Sheep::Staying||(Roaming&&D.Roam.Speed<=0);
    D.GrazeBlend=FMath::FInterpConstantTo(D.GrazeBlend,Grazing?1.:0.,double(Dt),1./(Grazing?.62:.34));
    const double GrazeDip=Ease(-.64,.3,FMath::Sin(T*.85));
    double Dip=Home?-.26+.39*Down:FMath::Lerp(.09,GrazeDip,Ease(0,1,D.GrazeBlend));
    // Settle the chin, then turn one cheek out from the collar. Only the
    // head moves, so the hooves and the blanket stay planted on the straw.
    Dip+=(.29-.22*Down)*Calm-.08*Cheek;
    Dip=FMath::Lerp(Dip,.48+.05*FMath::Sin(10*T),Feed);
    Dip=FMath::Lerp(Dip,-.42,Attention);
    double ToPlayer=FMath::FindDeltaAngleDegrees(D.SheepHeading,(Position-Valley::At(D.Animal)).Rotation().Yaw);
    double Look=FMath::Clamp(ToPlayer,-44.,44.)*FMath::Max(Attention,Home?.41:0.);
    Look=FMath::Lerp(Look,FMath::Clamp(ToPlayer+30.,-44.,44.),Cheek);
    // Let her lose sight of a visitor walking behind her before yaw wraps.
    Look*=1.-Ease(110.,170.,FMath::Abs(ToPlayer));
    Piece(TEXT("Muzzle"))->SetRelativeLocationAndRotation({48.+4*Attention+3*Cheek+1.5*Lean,-3*Cheek,66.-38*Dip+Breath+Lean},
        FRotator(-40*Dip+14*Welcome+3*Lean,Look+(4-3*Calm-2*Relax)*FMath::Sin(T*1.9),Pat*13+Welcome*10-13*Cheek));
    const double Blink=Ease(.03,.157,FMath::Abs(FMath::Fmod(T,4.79)-3.84));
    double Sleep=FMath::Max(Down,.52*Calm)*(1.-FMath::Max(Feed,Attention));
    Piece(TEXT("LambEyes"))->SetRelativeScale3D({1.,1.,.09+.91*Blink*(1.-.88*Sleep)*(1.-.55*Relax)});
    for(int S:{-1,1})
    {
        const double Twitch=17*Ease(.85,1.,FMath::Sin(3.2*T+S))*(1.-.75*Calm)*(1.-Relax);
        const double Listen=S<0?Cheek:0.;
        Piece(S>0?TEXT("EarR"):TEXT("EarL"))->SetRelativeRotation(
            FRotator(0,S*(6-Twitch-28*Listen),S*(22+16*Sleep+11*Calm-36*Attention+24*Relax-Twitch-45*Listen)));
    }
    const double Arc=Roaming?FMath::Lerp(10.,20.,Ease(0,60,D.Roam.Speed)):20.;
    const double StepSwing=Arc*D.Gait*FMath::Sin(D.SheepStride*.058);
    for(int I=0;I<4;++I)
    {
        const double Swing=(I==0||I==3?1:-1)*StepSwing;
        Piece(FName(*FString::Printf(TEXT("Hoof%d"),I)))->SetRelativeRotation(FRotator(Swing+(I<2?59:-59)*Down,0,0));
    }
}
