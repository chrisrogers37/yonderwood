#include "Evening.h"
#include "ValleyAir.h"
#include "ClimateFile.h"
#include "ValleyMist.h"
#include "StockLane.h"
#include "Clay.h"
#include "RiverBanks.h"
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

namespace ValleySky
{
// Keep the original angular resolution above the ridge. Only a handful of
// rings are needed to close the dome underneath the terrain.
static Clay MakeDome()
{
    Clay Dome;
    constexpr int S=272,Bands=52,Lower=4;
    for(int Row=-Lower;Row<=Bands;++Row)
    {
        const double A=.5*UE_PI*Row/(Row<0?Lower:Bands);
        for(int I=0;I<S;++I)
        {
            const double B=2.*UE_PI*I/S;
            const V Dir(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A));
            Dome.Add(Dir*108000,-Dir,Color::Black);
            if(Row==-Lower)continue;
            const int K=(Row+Lower-1)*S+I,L=(Row+Lower-1)*S+(I+1)%S;
            Dome.Face(K,L+S,L); Dome.Face(K,K+S,L+S);
        }
    }
    return Dome;
}

// Cache optical depth, upper wisps and the exposed shoulder of each bank.
// Keep the lighting out of these samples so clock changes apply instantly.
static void Clouds(const Clay& Dome,TArray<Color>& Field,double Seconds)
{
    const auto Air=ValleyAir::Sample(Seconds);
    const FVector2D Drift=FVector2D(1.,.32)*(Air.Travel/1750.);
    Field.SetNumUninitialized(Dome.Points.Num());
    for(int I=0;I<Field.Num();++I)
    {
        const V Dir=-Dome.Normals[I];
        if(Dir.Z<=0){Field[I]=Color::Black;continue;}
        const FVector2D Plane=FVector2D(Dir.X,Dir.Y)/(.46+Dir.Z);
        const FVector2D P=Plane-Drift;
        const double Broad=FMath::PerlinNoise2D(P*2.25);
        const double Depth=.62*Broad+.28*FMath::PerlinNoise2D(P*5.1)
            +.12*FMath::PerlinNoise2D(P*10.8)+.11*(Air.Cover-.45);
        const double Shoulder=Broad-FMath::PerlinNoise2D((Plane*.94-Drift)*2.25);
        const FVector2D High=Plane-Drift*.56;
        const double Veil=FMath::PerlinNoise2D(FVector2D(High.X+.32*High.Y,High.Y-.32*High.X)*FVector2D(1.9,8.));
        Field[I]=Color(Depth,Ease(.05,.52,Veil),Ease(-.1,.22,Shoulder),1);
    }
}
}

Climate::Environment AWalker::WeatherChannels() const
{
    return ValleyWeather::Channels(Forecast());
}

void AWalker::InvalidateWeather()
{
    SkyCache.Invalidate();
    SkySample=-100;
    RainMotion=-1;
}

void AWalker::Horizon(float Light,const ValleySkyLight::Lighting& Illumination)
{
    static Clay Dome=ValleySky::MakeDome();
    const double T=Day.Time;
    // Anchor to whole seconds even after a restart or a long frame.
    const double Key=FMath::FloorToDouble(T);
    if(Key!=SkySample)
    {
        if(Key==SkySample+1.)Swap(SkyFrom,SkyTo);
        else ValleySky::Clouds(Dome,SkyFrom,Key);
        ValleySky::Clouds(Dome,SkyTo,Key+1.);
        SkySample=Key;
    }
    const V ToSun=-Sun->GetForwardVector();
    const float Twilight=4.f*Light*(1.f-Light);
    const Color HorizonTint=FMath::Lerp(Dye(0x485774),Dye(0xdce7ed),Light);
    const Color Zenith=FMath::Lerp(Dye(0x101d38),Dye(0x407bbc),Light);
    const Color LitCloud=FMath::Lerp(Dye(0xfff9ee),Dye(0xffb377),Twilight);
    const Color CloudBase=FMath::Lerp(Dye(0x98acc5),Dye(0x886e82),Twilight);
    const Color Moonlit=Dye(0x465777);
    const Color Peach=Dye(0xffac70);
    const Color Tops=FMath::Lerp(Moonlit,LitCloud,Light);
    const Color BankTint=FMath::Lerp(Moonlit,Dye(0x8698af),Light);
    SkyBlend.SetNumUninitialized(Dome.Points.Num());
    for(int I=0;I<SkyBlend.Num();++I)
    {
        const V Dir=-Dome.Normals[I];
        const double Z=Dir.Z,Alignment=Dir|ToSun;
        const float Warmth=Twilight*(1.-Ease(.02,.52,Z))*(.19+.68*Ease(-.4,1.,Alignment));
        const Color Tint=FMath::Lerp(HorizonTint,Zenith,float(Ease(-.07,.49,Z)));
        Color SkyTint=FMath::Lerp(Tint,Peach,Warmth*Illumination.Sunlight);
        if(Z>.018)
        {
            const Color Field=FMath::Lerp(SkyFrom[I],SkyTo[I],float(T-Key));
            const float Rise=Ease(.025,.17,Z);
            const float Bank=Ease(-.035,.145,Field.R+Illumination.Depth)*Rise;
            const float Rim=Ease(.5,1.,Alignment)*(1.-Ease(.055,.23,Field.R));
            const float Bright=FMath::Min(1.,.16+.49*Field.B+.23*Ease(.06,.28,Field.R)+.52*Rim);
            const Color Vapor=FMath::Lerp(Moonlit,FMath::Lerp(CloudBase,LitCloud,Bright),Light);
            SkyTint=FMath::Lerp(SkyTint,Tops,Field.G*Rise*(.06f+.18f*Light));
            SkyTint=FMath::Lerp(SkyTint,Vapor,Bank*(.18f+.77f*Light));
            const float Halo=Illumination.Sunlight*Light*(.16*Ease(.92,1.,Alignment)+.5*Ease(.994,1.,Alignment));
            SkyTint=FMath::Lerp(SkyTint,LitCloud,Halo*(1.f-.7f*Bank));
        }
        SkyBlend[I]=FMath::Lerp(SkyTint,BankTint,Illumination.Veil);
    }
    if(!Sky)Sky=Dome.Mount(Land->GetOwner(),Glow,Land,false);
    Sky->UpdateMeshSection_LinearColor(0,Dome.Points,Dome.Normals,{},SkyBlend,{},false);
}
void AWalker::Weather()
{
    const double SkyStart=TestDir.IsEmpty()?0.:FPlatformTime::Seconds();
    double H=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    float Light=Ease(4.4,7.5,H)*(1-Ease(17.,20.3,H));
    Pool->SetScalarParameterValue(TEXT("Daylight"),Light);
    Flutter(Light);
    ValleyConditions=WeatherChannels();
    Storm.Advance(Day.Time,ValleyConditions);
    ShowStormLinen();
    if(FVector::Dist2D(Position,BakerSpot())<4000.){
        ShowMarketBreeze();
        ShowChimneys();
    }
    ShowGardenLife();
    const auto& Air=Storm.Air;
    const float Twilight=4.f*Light*(1.f-Light);
    const float Warm=FMath::Min(Ease(5.,10.,H),1.-Ease(15.3,19.2,H));
    const Color Ray=FMath::Lerp(Dye(0xff9047),Dye(0xfff4df),Warm);
    // Let passing shade take the direct light, leaving the ambient bounce
    // on faces and the firelit interior alone. Ease off towards sunset.
    const auto& Catalog=Climate::PackagedCatalog();
    const auto& Region=OutingWeather.Area();
    const auto Channels=ValleyWeather::Sky(ValleyConditions);
    const auto Illumination=ValleySkyLight::Illuminate(Channels,Light,Warm,Air.Cover);
    const auto Redraw=SkyCache.Update({Region.Id,Region.ProfileId,Catalog.Revision,Forecast().Period},
        Farm::Weather::WorldSeconds(ForecastHour()),Day.Time,H,Channels);
    SkyLight=Light;
    Sun->SetIntensity(Illumination.Intensity);
    if(Redraw.Light)
    {
        ForestLight(Light);
        Stars->SetVisibility(Light<.29);
        const Color Filtered=FMath::Lerp(Ray,Dye(0xd5e2ef),Illumination.Veil);
        Sun->SetLightColor(FMath::Lerp(Dye(0x90b8ff),Filtered,Light));
        // Bring in the moon gradually after sunset, without snapping the shadows.
        const double Solar=FMath::Max(7.,61*FMath::Sin((H-5.5)*UE_PI/14.));
        const double Elevation=FMath::Lerp(32.,Solar,Ease(.02,.24,Light));
        Sun->SetRelativeRotation(FRotator(-Elevation,180.+(H-12.)*25.,0));
        float Bounce=.25+Light*.25;
        Lit->SetScalarParameterValue(TEXT("Bounce"),Bounce);
        Grain->SetScalarParameterValue(TEXT("Bounce"),Bounce*.77);
        Handwork->SetScalarParameterValue(TEXT("Bounce"),Bounce*.92);
        Wind->SetScalarParameterValue(TEXT("Bounce"),Bounce*.94f+.045f*Twilight);
        Flow->SetScalarParameterValue(TEXT("Bounce"),Bounce*1.4);
    }
    if(!Sky||Redraw.Sky)
    {
        SkyVeil=Illumination.Veil;
        ++SkyRefreshes;
        Horizon(Light,Illumination);
        const Color Mist=FMath::Lerp(Dye(0x273754),Dye(0xb1c8d5),Light);
        Fog->SetFogInscatteringColor(FMath::Lerp(Mist,Dye(0xe7b89a),.26f*Twilight));
        const auto Haze=ValleyMist::Blend(Channels.Cloud,Channels.Precipitation,
            Channels.Mist,Light,Illumination.Shade);
        Fog->SetFogDensity(Haze.Density);
        Fog->SetStartDistance(Haze.StartCm);
        Fog->SetDirectionalInscatteringColor(Ray*Haze.Directional);
    }
    if(!TestDir.IsEmpty())LastSkyMs=1000.*(FPlatformTime::Seconds()-SkyStart);
    // A fixed sky preview still needs to follow a moving observer.
    if(Sky)Sky->SetRelativeLocation({Position.X,Position.Y,0});
    double T=Day.Time;
    ShowValleyBreeze();
    CanopyDetail.Update(Position);
    ShowHeadwaters();
    ShowWaterMist();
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
        if(River::NearCrossings(X,Y)){
            const auto Tint=River::BankTint(X,Y,Valley::Water(P)-Z);
            Albedo=FMath::Lerp(Albedo,Dye(Tint.Hex),float(Tint.Weight));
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
    Headwaters(G);
    Grove();
    Clay Litter,Fronds;
    WornPaths::Scatter(Litter,Map);
    VergeLife::Scatter(Litter,Fronds,Map);
    River::Shingle(Litter);
    Litter.Mount(Root,Lit,Land,false);
    Fronds.Mount(Root,Wind,Land,false);
    Pasture();
}
