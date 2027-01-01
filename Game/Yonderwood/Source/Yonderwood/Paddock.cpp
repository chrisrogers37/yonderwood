#include "Stock.h"
#include "SoftCarry.h"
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
// One closed cross section traces all three turns. Ease the corners and
// vary the thickness along the fold, keeping its underside on the board.
V WoolPoint(double X,double Y,double Z)
{
    const double Loft=Z/14.;
    const double End=Ease(24.,30.,FMath::Abs(X));
    const double Ripple=.65*FMath::Sin(.31*X+.1*Y)+.32*FMath::Sin(.48*X-.14*Y);
    return {X,Y*(1.-.16*End)+Loft*(.73*FMath::Sin(X*.24+Z*.31)+.4*Ripple),
            Z+Loft*(Ripple+.57*FMath::Cos(Y*.17))+(7.-Z)*.24*End};
}

void Folded(Clay& M)
{
    constexpr double Support=BlanketFold::SupportX;
    constexpr double Across[]={-28.4,-26.8,-25.2,-23.6,-Support,-20.4,-18.8,-17.2,-14.,-10.,-5.,
                                0.,5.,10.,14.,17.2,18.8,20.4,Support,23.6,25.2,26.8,28.4};
    struct Row { double Y,Z; };
    constexpr Row Section[]={
        {-16,0},{-17.6,.65},{-18.3,2.2},{-17.8,3.7},{-16.1,4.5},
        {-18.,5.15},{-18.7,6.8},{-18.,8.5},{-16.6,9.2},
        {-18.7,10.1},{-19.5,11.7},{-18.9,13.3},{-17.2,14.},
        {-14,14},{-8,14},{0,14},{8,14},{14,14},
        {17.2,14},{18.8,13.3},{19.3,11.7},{18.8,10.1},{16.5,9.2},
        {17.9,8.4},{18.5,6.9},{17.9,5.3},{16.2,4.6},
        {17.6,3.6},{18.1,2.2},{17.5,.6},{16,0},
        {BlanketFold::SupportY,0},{0,0},{-8,0}};
    constexpr int Last=UE_ARRAY_COUNT(Across)-1,Count=UE_ARRAY_COUNT(Section);
    V Points[Last+1][Count];
    for(int I=0;I<=Last;++I)for(int J=0;J<Count;++J)
        Points[I][J]=WoolPoint(Across[I],Section[J].Y,Section[J].Z);

    // Share normals across the colour changes. The stripes turn over the
    // upper lip, then disappear into the shadow between the layers.
    auto Normal=[&](int I,int J){
        const V A=Points[FMath::Min(I+1,Last)][J]-Points[FMath::Max(I-1,0)][J];
        const V B=Points[I][(J+1)%Count]-Points[I][(J+Count-1)%Count];
        return (A^B).GetSafeNormal();
    };
    for(int J=0;J<Count;++J){
        const int Next=(J+1)%Count;
        const Row RowStart=Section[J];
        const bool Stripe=RowStart.Z>=9.2&&Section[Next].Z>=9.2;
        const double Height=.5*(RowStart.Z+Section[Next].Z);
        const double Seam=FMath::Min(FMath::Abs(Height-4.6),FMath::Abs(Height-9.2));
        for(int I=0;I<Last;++I){
            const int Band=FMath::Min(I,Last-1-I);
            const double Shade=(.53+.47*Ease(0.,1.7,Seam))*(1.+.037*FMath::Sin(7.*I+J));
            const Color Tint=WoolBand(Stripe&&Band<7?Band:Height>9.?1:3)*Shade;
            int K=M.Add(Points[I][J],Normal(I,J),Tint);
            M.Add(Points[I+1][J],Normal(I+1,J),Tint);
            M.Add(Points[I+1][Next],Normal(I+1,Next),Tint);
            M.Add(Points[I][Next],Normal(I,Next),Tint);
            M.Face(K,K+1,K+2);
            M.Face(K,K+2,K+3);
        }
        M.Tri({Across[0],0,7},Points[0][J],Points[0][Next],WoolBand(3));
        M.Tri({Across[Last],0,7},Points[Last][Next],Points[Last][J],WoolBand(3));
    }
    for(int I=-8;I<=8;++I){
        const double X=I*1.69;
        M.Rod(WoolPoint(X-.4,14.,14.1),WoolPoint(X+.64,13.,14.1),.24,.27,Dye(0xffdb91),5);
        M.Rod(WoolPoint(X,18.8,13.3),{X*.99,21.,8.+FMath::Sin(X)*1.7},.5,.32,WoolBand(I%2?2:0),5);
    }
}

// Read the immutable shelf vertices so repeated lifts cannot accumulate
// displacement. Inverse-transpose the normals for the same vertical bend.
void DrapeFold(UProceduralMeshComponent* Carry,UProceduralMeshComponent* Shelf,
               const BlanketFold& Motion,const SoftCarry::Cloth& ClothBend,
               TArray<V>& Points,TArray<V>& Normals)
{
    const auto& Rest=Shelf->GetProcMeshSection(0)->ProcVertexBuffer;
    Points.SetNumUninitialized(Rest.Num());
    Normals.SetNumUninitialized(Rest.Num());
    for(int I=0;I<Rest.Num();++I){
        const V P=Rest[I].Position,N=Rest[I].Normal;
        const auto Bend=ClothBend.Drape(Motion,P.X,P.Y);
        Points[I]={P.X,P.Y,P.Z-Bend.Drop};
        Normals[I]=V(N.X+N.Z*Bend.Dx,N.Y+N.Z*Bend.Dy,N.Z).GetSafeNormal();
    }
    Carry->UpdateMeshSection(0,Points,Normals,{},{},{});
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
    Parts[TEXT("CarryWool")]->SetRelativeScale3D(V(BlanketFold::Scale));
    Parts.Add(TEXT("CarryHay"),Handful.Mount(Root,Lit,Eye,false));
}

void AWalker::PoseSheep(float Dt)
{
    auto& D=Day;
    auto Piece=[&](FName N){return Parts.FindChecked(N).Get();};
    auto& Ewe=D.Ewe;
    const double T=D.Time;
    Piece(TEXT("RackHay"))->SetVisibility(!Ewe.Fed&&Ewe.Holding!=Supply::Hay);
    auto* Shelf=CastChecked<UProceduralMeshComponent>(Piece(TEXT("Fold")));
    const bool Taking=Ewe.Holding==Supply::Blanket&&D.Time-D.WoolTakenAt<.85&&D.Touch>0.;
    const bool Returning=SoftCarry::Returning(T,D.WoolReturnedAt);
    const double FoldTouch=Returning?SoftCarry::ReturnTouch(T,D.WoolReturnedAt):D.Touch;
    const bool Lowering=Returning&&T<D.WoolReturnedAt;
    const bool Parked=(Taking&&D.Touch>=.47)||(Returning&&!Lowering);
    Shelf->SetVisibility(!Lowering&&!Ewe.Warm&&(Ewe.Holding!=Supply::Blanket||Parked));
    Shelf->SetWorldRotation(FRotator(0.,D.WoolReturnFlip?180.:0.,0.));
    FoldProjection=1.;
    Shelf->SetRelativeScale3D(V(1.,1.,SoftCarry::ShelfThickness(T,D.WoolReturnedAt)));
    auto* Covering=Piece(TEXT("Cover"));
    Covering->SetVisibility(Ewe.Warm);
    const double Drape=Ease(0.,.45,D.Tuck);
    Covering->SetRelativeLocation({0.,0.,Drape*8.});
    Covering->SetRelativeScale3D({1.-.12*Drape,1.-.23*Drape,1.});
    Piece(TEXT("CarryHay"))->SetVisibility(Ewe.Holding==Supply::Hay&&D.Touch<=0);
    const double Hand=D.StepsTaken.Carry(D.Feet);
    Piece(TEXT("CarryHay"))->SetRelativeLocationAndRotation({49,21,-17.5+Hand},FRotator(-26,18,0));
    auto* Wool=CastChecked<UProceduralMeshComponent>(Piece(TEXT("CarryWool")));
    const bool Holding=Lowering||(Ewe.Holding==Supply::Blanket&&D.Touch<.47&&D.Inspect<=0);
    const bool Revealed=Holding&&!Wool->IsVisible();
    Wool->SetVisibility(Holding);
    const bool HasPail=D.PailHome>=0||D.Bucket.Busy(T);
    const double Active=SoftCarry::WoolStep(CarryLag,{T,Position.X,Position.Y,Heading},
                                            HasPail,Holding,Parked);
    if(!Holding&&!Parked){
        if(Ewe.Holding!=Supply::Blanket)FoldMotion={};
    }else{
        const bool Changed=SoftCarry::AdvanceFold(FoldMotion,Active,Revealed,FoldTouch,D.Travel,D.Moving&&!D.Feet.Airborne);
        const double Draw=FoldMotion.Draw,Sway=FoldMotion.Sway;
        const FVector Rest(53.,.6*Sway,-16.+.56*FoldMotion.Bob);
        const FQuat Facing=FRotator(-2.,2.+90.*D.WoolSide,2.*Sway).Quaternion();
        const FVector Size(BlanketFold::Scale);
        FTransform Carry(Facing,Rest,Size);
        if(Taking||Returning){
            // Keep the real shelf visible until both palms arrive. Project
            // every point of the same fold along its sightline, so the
            // change to the shorter view arms preserves the whole outline.
            const auto From=Shelf->GetComponentTransform().GetRelativeTransform(Eye->GetComponentTransform());
            const FVector Source=From.GetLocation();
            // If the player turns away while lowering, finish below view
            // instead of sweeping through the eye to a shelf behind them.
            const FVector Ray=Source.GetSafeNormal();
            const double Weight=Returning?SoftCarry::ReturnWeight(Ray.X,Source.X):Ease(.28,.72,Ray.X);
            const double Range=Returning?Source.Size():Source.X;
            const double Ratio=FMath::Min(1.,70./FMath::Max(1.,Range));
            FoldProjection=SoftCarry::ArmProjection(FoldTouch,Ratio,Weight);
            const FTransform Start(From.GetRotation(),Source*Ratio,From.GetScale3D()*Ratio);
            Carry.Blend(FTransform(Facing,Rest,Size),Start,Weight*(1.-Draw));
            const double Lower=Returning?48.*(1.-Weight)*(1.-Draw):0.;
            Carry.AddToTranslation(FVector(0.,0.,Weight*9.*Draw*(1.-Draw)-Lower));
        }
        const auto AxisX=Carry.GetUnitAxis(EAxis::X);
        const auto AxisY=Carry.GetUnitAxis(EAxis::Y);
        const auto ClothBend=SoftCarry::FoldPose(CarryLag,Draw,{AxisX.X,AxisX.Y,AxisY.X,AxisY.Y});
        if(Changed||ClothBend.BendChanged(LastFoldBend)){
            DrapeFold(Wool,Shelf,FoldMotion,ClothBend,FoldPoints,FoldNormals);
            LastFoldBend=ClothBend;
        }
        Carry.AddToTranslation(FVector(ClothBend.Forward,ClothBend.Right,0.));
        Carry.SetTranslation(Carry.GetTranslation()/FoldProjection);
        Carry.SetScale3D(Carry.GetScale3D()/FoldProjection);
        Wool->SetRelativeTransform(Carry);
    }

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
