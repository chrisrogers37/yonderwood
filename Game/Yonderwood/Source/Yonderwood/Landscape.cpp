#include "Evening.h"
#include "StockLane.h"
#include "Clay.h"
#include "Glenoran.h"
#include "LandscapeGrid.h"
#include "TerrainRidges.h"
#include "VergeLife.h"
#include "WornPaths.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

using namespace Farm;

// Break the two distant skylines into stands with open saddles between.
// This scenery shares the ridge batch and never participates in collision.
static void DistantSpruce(Clay& Ridge,int32 Seed)
{
    FRandomStream G(Seed+3617);
    for(int Side:{-1,1})for(int Group=0;Group<24;++Group)
    {
        const double X=-17160.+Group*339.+G.FRandRange(-170,170);
        const double Y=G.FRandRange(10900,13000);
        const double Scale=G.FRandRange(.64,1.1);
        const int Count=G.RandRange(4,9);
        for(int I=0;I<Count;++I)
        {
            const double Offset=G.FRandRange(-410,410);
            const Point P(X+Offset,Side*(Y+G.FRandRange(-470,470)));
            const V Root=LandscapeGrid::Soil(P).Foot;
            const double H=Scale*G.FRandRange(405,885);
            const Color Green=FMath::Lerp(Dye(0x203d37),Dye(0x465c41),G.FRand());
            Ridge.Rod(Root-V(0,0,28),Root+V(0,0,H*.5),13,7,Surface(Dye(0x48392c),.8f),4);
            for(int Tier=0;Tier<3;++Tier){
                const double Radius=H*(.237-.045*Tier);
                const V Top=Root+V(9.*Tier,-7.*Tier,H*(.60+.20*Tier));
                const double Start=G.FRandRange(0.,2.*UE_PI);
                V First,Prev;
                for(int J=0;J<7;++J){
                    const double A=Start+J*(2.*UE_PI/7.);
                    const double R=Radius*G.FRandRange(.74,1.11);
                    const V Rim=Root+V(R*FMath::Cos(A),R*FMath::Sin(A),
                        H*(.14+.19*Tier+G.FRandRange(-.055,.055)));
                    const Color Tint=Surface(Green*float(.8+.15*Tier),.8f);
                    if(!J)First=Rim;
                    else Ridge.Tri(Prev,Rim,Top,Tint);
                    if(J==6)Ridge.Tri(Rim,First,Top,Tint);
                    Prev=Rim;
                }
            }
        }
    }
}

void AWalker::Horizon(float Light)
{
    Clay Dome;
    constexpr int S=272,Bands=104;
    // Keep the peach light on the sunward side. The opposite ridge stays cool.
    const V ToSun=-Sun->GetForwardVector();
    const float Twilight=4.f*Light*(1.f-Light);
    const Color HorizonTint=FMath::Lerp(Dye(0x485774),Dye(0xe4e4d6),Light);
    const Color Zenith=FMath::Lerp(Dye(0x101d38),Dye(0x5386ae),Light);
    const Color LitCloud=FMath::Lerp(Dye(0xfff9e9),Dye(0xffb377),Twilight);
    for(int Row=0;Row<=Bands;++Row)
    {
        double A=UE_PI*(Row/double(Bands)-.5);
        double Z=FMath::Sin(A);
        const Color Tint=FMath::Lerp(HorizonTint,Zenith,float(Ease(-.06,.62,Z)));
        const float LowSky=1.f-float(Ease(.02,.47,Z));
        for(int I=0;I<S;++I)
        {
            double B=2.*UE_PI*I/S;
            V Dir(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),Z);
            const double Alignment=Dir|ToSun;
            const float Warmth=Twilight*LowSky*float(.19+.68*Ease(-.4,1.,Alignment));
            Color SkyTint=FMath::Lerp(Tint,Dye(0xffac70),Warmth);
            if(Z>.018&&Light>0){
                FVector2D CloudUV(Dir.X/(.31+Z),Dir.Y/(.31+Z));
                double Haze=.5*FMath::PerlinNoise2D(CloudUV*3.8)+.25*FMath::PerlinNoise2D(CloudUV*8.2)
                    +.135*FMath::PerlinNoise2D(CloudUV*17.4)+.064*FMath::PerlinNoise2D(CloudUV*34.);
                const float Mix=Ease(-.045,.23,Haze)*Ease(.02,.19,Z)*Light;
                const float Rim=Ease(.5,1.,Alignment)*(1.-Ease(.075,.23,Haze));
                Color Vapor=FMath::Lerp(Dye(0x9aaec1),LitCloud,float(Ease(.04,.33,Haze))+.55f*Rim);
                SkyTint=FMath::Lerp(SkyTint,Vapor,Mix*.9f);
                const float Halo=Light*(.16f*Ease(.92,1.,Alignment)+.5f*Ease(.994,1.,Alignment));
                SkyTint=FMath::Lerp(SkyTint,LitCloud,Halo*(1.f-.7f*Mix));
            }
            Dome.Add(Dir*108000,-Dir,SkyTint);
            if(Row==0)continue;
            int K=(Row-1)*S+I, L=(Row-1)*S+(I+1)%S;
            Dome.Face(K,L+S,L); Dome.Face(K,K+S,L+S);
        }
    }
    if(!Sky)Sky=Dome.Mount(Land->GetOwner(),Glow,Land,false);
    else Sky->UpdateMeshSection_LinearColor(0,Dome.Points,Dome.Normals,{},Dome.Colors,{},false);
}
void AWalker::Weather()
{
    double H=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    float Light=Ease(4.4,7.5,H)*(1-Ease(17.,20.3,H));
    Pool->SetScalarParameterValue(TEXT("Daylight"),Light);
    Pool->SetScalarParameterValue(TEXT("Seconds"),Day.Time);
    Flutter(Light);
    ShowGardenLife();
    if(FMath::Abs(LastLight-H)>.028)
    {
        LastLight=H;
        ForestLight(Light);
        Stars->SetVisibility(Light<.29);
        float Warm=FMath::Min(Ease(5.,10.,H),1.-Ease(15.3,19.2,H));
        FLinearColor Ray=FMath::Lerp(Dye(0xff9047),Dye(0xfff4df),Warm);
        Sun->SetLightColor(FMath::Lerp(Dye(0x90b8ff),Ray,Light));
        Sun->SetIntensity(.48+Light*(3.55+Warm*2.25));
        // Bring in the moon gradually after sunset, without snapping the shadows.
        const double Solar=FMath::Max(7.,61*FMath::Sin((H-5.5)*UE_PI/14.));
        const double Elevation=FMath::Lerp(32.,Solar,Ease(.02,.24,Light));
        Sun->SetRelativeRotation(FRotator(-Elevation,180.+(H-12.)*25.,0));
        Horizon(Light);
        float Bounce=.25+Light*.25;
        Lit->SetScalarParameterValue(TEXT("Bounce"),Bounce);
        Grain->SetScalarParameterValue(TEXT("Bounce"),Bounce*.77);
        Handwork->SetScalarParameterValue(TEXT("Bounce"),Bounce*.92);
        const float Twilight=4.f*Light*(1.f-Light);
        Wind->SetScalarParameterValue(TEXT("Bounce"),Bounce*.94f+.045f*Twilight);
        Flow->SetScalarParameterValue(TEXT("Bounce"),Bounce*1.4);
        const Color Mist=FMath::Lerp(Dye(0x273754),Dye(0xb1c8d5),Light);
        Fog->SetFogInscatteringColor(FMath::Lerp(Mist,Dye(0xe7b89a),.26f*Twilight));
        Fog->SetFogDensity(.027f+.011f*Twilight+.003f*(1.f-Light));
        Fog->SetDirectionalInscatteringColor(Ray*(Light*(.065f+.16f*Twilight)));
    }
    // A fixed sky preview still needs to follow a moving observer.
    if(Sky)Sky->SetRelativeLocation({Position.X,Position.Y,0});
    double T=Day.Time;
    Wind->SetVectorParameterValue(TEXT("Breeze"),Color(4.6*FMath::Sin(T*2.4)+2*FMath::Sin(T*3.1),2.6*FMath::Cos(T*3),.47*FMath::Sin(T*2),0));
    Flow->SetVectorParameterValue(TEXT("Breeze"),Color(FMath::Cos(T)*1.8,1.2*FMath::Sin(T),2.1*FMath::Sin(T*1.8),0));
    StreamLines->SetRelativeLocation({-FMath::Fmod(T*36,56.),-FMath::Fmod(T*36,56.),FMath::Sin(T*1.8)});
    if(Fire)Fire->SetIntensity(4900+FMath::Sin(T*12)*390+FMath::Sin(T*6.2)*160);
}
void AWalker::Landscape()
{
    AActor* Root=Land->GetOwner();
    Sun=NewObject<UDirectionalLightComponent>(Root);
    Sun->SetupAttachment(Land);
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->SetDynamicShadowDistanceMovableLight(6600);
    Sun->SetDynamicShadowCascades(4);
    Sun->RegisterComponent();
    Fog=NewObject<UExponentialHeightFogComponent>(Root);
    Fog->SetupAttachment(Land); Fog->SetRelativeLocation({0,0,850});
    Fog->SetFogHeightFalloff(.145f);
    Fog->SetDirectionalInscatteringStartDistance(3600);
    Fog->SetDirectionalInscatteringExponent(9.f);
    Fog->SetStartDistance(1950); Fog->SetFogMaxOpacity(.84f); Fog->RegisterComponent();
    FRandomStream G(Map.Seed);
    Clay Starlight;
    for(int I=0;I<1950;++I)
    {
        V P=G.VRand()*67000; P.Z=FMath::Abs(P.Z);
        V Right,Up; P.GetSafeNormal().FindBestAxisVectors(Right,Up);
        double Size=G.FRandRange(28,139);
        Starlight.Tri(P+Up*Size,P+Right*Size-Up*Size,P-Right*Size-Up*Size,Dye(0xfff9df));
    }
    Starlight.Egg({-46000,-18000,20200},V(1700),Dye(0xfffbdc),24,16);
    Stars=Starlight.Mount(Root,Glow,Land,false);
    // One continuous surface under every route, including the stream bed.
    Clay Dirt;
    using LandscapeGrid::W;
    using LandscapeGrid::H;
    using LandscapeGrid::Cell;
    using LandscapeGrid::WestCells;
    // Do not advance the original ground, water and foam seed on the extension.
    FRandomStream WestGround(Map.Seed+610);
    for(int I=-WestCells;I<=H;++I)for(int J=0;J<=W;++J)
    {
        double X=(I-H*.5)*Cell,Y=(J-W*.5)*Cell;
        Point P(X,Y);
        const double Z=LandscapeGrid::GroundZ(P);
        const double Trail=FMath::Min(Map.Path(P),StockLane::Distance(P));
        const V N=V(LandscapeGrid::GroundZ({X-16,Y})-LandscapeGrid::GroundZ({X+16,Y}),
                    LandscapeGrid::GroundZ({X,Y-16})-LandscapeGrid::GroundZ({X,Y+16}),32).GetSafeNormal();
        const double Variation=(I<0?WestGround:G).FRandRange(.89,1.06);
        // Break up the meadow in broad swathes. Bank cuts expose loam and stone.
        const float Meadow=float(Ease(-.82,.85,Wave(X*.53,Y*.53)+.32*Wave(X*2.1,Y*2.1)));
        Color Grass=FMath::Lerp(Dye(0x3d5936),Dye(0x99a45d),Meadow);
        const float Bank=float(1.-Ease(.52,.93,N.Z+.055*Wave(X*4.,Y*4.)));
        Grass=FMath::Lerp(Grass,Dye(0x807058),Bank*.82f);
        Color Albedo=WornPaths::Tint(P,Trail,Grass,Variation);
        if(Valley::Lake(P)<100||Valley::CreekSide(P)<65)Albedo=Dye(0x978666);
        if(X> -16500&&X< -11100&&Y>3300&&Y<5200){
            // Leave a narrow, irregular band of exposed shingle on both banks.
            double Dry=FMath::Max(Glenoran::Bank(X)-Y,Y-Glenoran::FarBank(X));
            double Rim=Ease(32,130,Dry+32*Wave(X*3,Y*3));
            Albedo=FMath::Lerp(Dye(0xa09377),Albedo,float(Rim));
        }
        if(X>6150||FMath::Abs(Y)>10550)Albedo=FMath::Lerp(Albedo,Dye(0x716d64),float(Ease(0,1230,FMath::Max(X-6150.,FMath::Abs(Y)-10550.))));
        if(const double Far=LandscapeGrid::FarBankWeight(P);Far>0){
            const Color Fell=FMath::Lerp(Dye(0x36523c),Dye(0x777969),
                float(Ease(.04,.92,Wave(Y*.51,X*.54)+.19*Wave(X*2,Y*2)+Bank)));
            Albedo=FMath::Lerp(Albedo,Fell,float(Far));
        }
        int K=Dirt.Add(V(X,Y,Z),N,Surface(Albedo*Variation,.7f));
        if(I==-WestCells||J==0)continue;
        int A=K-W-2;
        Dirt.Face(A,K-1,K); Dirt.Face(A,K,A+1);
    }
    Dirt.Mount(Root,Grain,Land);
    Clay Ridge;
    TerrainRidges::Build(Ridge,Dirt);
    DistantSpruce(Ridge,Map.Seed);
    Ridge.Mount(Root,Grain,Land,false);
    auto* LakeSurface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Farm/M_Lake.M_Lake"));
    if(!LakeSurface)UE_LOG(LogTemp,Fatal,TEXT("Missing lake material"));
    Pool=UMaterialInstanceDynamic::Create(LakeSurface,this);
    Clay Pond,Water,Foam;
    for(int I=0;I<=85;++I)for(int J=0;J<=133;++J)
    {
        Point P(880+I*46,4550+J*46);
        double L=Valley::Lake(P);
        auto C=FMath::Lerp(Dye(0x153647),Dye(0x527f69),float(Ease(-600,0,L)));
        C*=G.FRandRange(.93,1.06);
        int K=Pond.Add(V(P,70+G.FRandRange(-.36,.36)),V(0,0,1),C);
        if(I&&J&&L<100){Pond.Face(K-135,K-1,K);Pond.Face(K-135,K,K-134);}
    }
    Pond.Mount(Root,Pool,Land,false);
    for(int I=0;I<=432;++I)
    {
        double Y=-9650+I*40.,X=Valley::Stream(Y);
        for(int J=0;J<5;++J)
        {
            Point P(X+(J-2)*94,Y);
            auto C=Dye(J%4==0?0x64ad9d:0x347f94,G.FRandRange(.83,1.1)); C.A=G.FRand();
            int K=Water.Add(V(P,Valley::Water(P)+G.FRandRange(-1.2,1.2)-16*(1-Ease(-130,0,Valley::Lake(P)))),V(0,0,1),C);
            if(I&&J){Water.Face(K-6,K-5,K); Water.Face(K-6,K,K-1);}
        }
        if(I%2==0 && Valley::Lake({X,Y})>0){
            V P(X+G.FRandRange(-85,85),Y,Valley::Water({X,Y})+3.1);
            Foam.Tri(P,P+V(24,29,1.4),P+V(6,3,.5),Dye(0xb6e0de));
        }
    }
    Lakeside();
    Water.Mount(Root,Flow,Land,false);
    StreamLines=Foam.Mount(Root,Glow,Land,false);
    Grove();
    Clay Litter,Fronds;
    WornPaths::Scatter(Litter,Map);
    VergeLife::Scatter(Litter,Fronds,Map);
    Litter.Mount(Root,Lit,Land,false);
    Fronds.Mount(Root,Wind,Land,false);
    Pasture();
}
