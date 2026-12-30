#include "Evening.h"
#include "StockLane.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"

using namespace Farm;

void AWalker::Horizon(float Light)
{
    Clay Dome;
    constexpr int S=272,Bands=104;
    const float Sunset=1-FMath::Abs(Light*2-1);
    for(int Row=0;Row<=Bands;++Row)
    {
        double A=UE_PI*(Row/double(Bands)-.5);
        double Z=FMath::Sin(A);
        auto Noon=FMath::Lerp(Dye(0xf7f1d3),Dye(0x347bc1),float(Ease(-.02,.51,Z)));
        Noon=FMath::Lerp(Noon,Dye(0xff9665),float(Sunset*(1-Ease(0.,.36,Z))));
        auto Tint=FMath::Lerp(Dye(Z>.06?0x122043:0x455b79),Noon,Light);
        for(int I=0;I<S;++I)
        {
            double B=2.*UE_PI*I/S;
            V Dir(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),Z);
            Color SkyTint=Tint;
            if(Z>.018&&Light>.12){
                FVector2D CloudUV(Dir.X/(.31+Z),Dir.Y/(.31+Z));
                double Haze=.5*FMath::PerlinNoise2D(CloudUV*3.8)+.25*FMath::PerlinNoise2D(CloudUV*8.2)
                    +.135*FMath::PerlinNoise2D(CloudUV*17.4)+.064*FMath::PerlinNoise2D(CloudUV*34.);
                float Mix=Ease(-.055,.24,Haze)*Ease(.02,.19,Z)*Light;
                Color Vapor=FMath::Lerp(Dye(0xb9cddd),Dye(0xfff2d7),float(Ease(.08,.30,Haze)));
                SkyTint=FMath::Lerp(Tint,Vapor,Mix*.92f);
            }
            Dome.Add(Dir*108000,-Dir,SkyTint);
            if(Row==0)continue;
            int K=(Row-1)*S+I, L=(Row-1)*S+(I+1)%S;
            Dome.Face(K,L+S,L); Dome.Face(K,K+S,L+S);
        }
    }
    if(!Sky)Sky=Dome.Mount(Land->GetOwner(),Glow,Land,false);
    else Sky->UpdateMeshSection_LinearColor(0,Dome.Points,Dome.Normals,{},Dome.Colors,{},false);
    Sky->SetRelativeLocation({Position.X,Position.Y,0});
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
        Horizon(Light);
        Stars->SetVisibility(Light<.29);
        float Warm=FMath::Min(Ease(5.,10.,H),1.-Ease(15.3,19.2,H));
        FLinearColor Ray=FMath::Lerp(Dye(0xff9047),Dye(0xfff4df),Warm);
        Sun->SetLightColor(FMath::Lerp(Dye(0x90b8ff),Ray,Light));
        Sun->SetIntensity(.48+Light*(3.55+Warm*2.25));
        double Elevation=Light>.22?FMath::Max(7.,61*FMath::Sin((H-5.5)*UE_PI/14.)):32;
        Sun->SetRelativeRotation(FRotator(-Elevation,180.+(H-12.)*25.,0));
        float Bounce=.25+Light*.25;
        Lit->SetScalarParameterValue(TEXT("Bounce"),Bounce);
        Grain->SetScalarParameterValue(TEXT("Bounce"),Bounce*.77);
        Handwork->SetScalarParameterValue(TEXT("Bounce"),Bounce*.92);
        Wind->SetScalarParameterValue(TEXT("Bounce"),Bounce*.91);
        Flow->SetScalarParameterValue(TEXT("Bounce"),Bounce*1.4);
        FLinearColor Mist=FMath::Lerp(Dye(0x293857),Dye(0xbed9e8),Light);
        Fog->SetFogInscatteringColor(Mist);
    }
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
    Fog->SetupAttachment(Land); Fog->SetRelativeLocation({0,0,2700});
    Fog->SetFogDensity(.035); Fog->SetFogHeightFalloff(.072);
    Fog->SetStartDistance(2100);Fog->SetFogMaxOpacity(.89);Fog->RegisterComponent();
    FRandomStream G(Map.Seed);
    Clay Ridge,Starlight;
    for(int J=0;J<3;++J)
    {
        constexpr int Count=960, Bands=19;
        V A[Bands],B[Bands];
        for(int I=0;I<=Count;++I)
        {
            const double U=2*UE_PI*I/Count;
            const double Phase=U+J*.64;
            double R=16100+9700*J+1300*FMath::Sin(5*Phase);
            double Z=(J==0?1080:J==1?3050:6500)*(1+.31*FMath::Cos(9*Phase)
                +.17*FMath::Sin(23*Phase)+.09*FMath::Sin(41*Phase)+.04*FMath::Cos(94*Phase));
            if(J==0)Z+=FMath::Cos(U)*1000;
            for(int K=0;K<Bands;++K)
            {
                double F=double(K)/(Bands-1);
                double Spur=FMath::Sin(27*Phase+F*2)+.46*FMath::Cos(61*Phase-F*5);
                double T=R-(1-F)*(J==0?5100:8700)+380*Spur;
                double Height=Z*(F+.074*Spur*FMath::Sin(UE_PI*F)+.018*FMath::Cos(176*Phase+K*.56));
                Height+=F*Wave(Phase*119000.,F*3400.)*(32+J*83);
                // Let the near foothills roll down into the valley beyond the bridge.
                if(J==0)Height-=1170*Sq(1-F);
                else if(K==0)Height=-2400.;
                B[K]=V(FMath::Cos(U)*T,FMath::Sin(U)*T,Height);
                // Push the foot of the two nearest western slopes behind
                // the village, keeping the high mountain silhouettes.
                if(J<2){
                    double West=Ease(.77,.93,-FMath::Cos(U));
                    B[K].X-=West*(J==0?7200.:2400.*(1-F));
                }
                if(I>0&&K>0)
                {
                    V N=((B[K-1]-A[K-1])^(A[K]-A[K-1])).GetSafeNormal();
                    float Snow=J==2?Ease(4750.,6430.,Height-Spur*420+830.*FMath::Abs(N.Z)):0;
                    Color Rock=Dye(J==2?0x748899:J==1?0x557282:0x45675b);
                    float Shade=.94+.071*Spur+.055*FMath::Cos(122*Phase+K*.5);
                    auto Hue=FMath::Lerp(Rock,Dye(0xf1f2ed),Snow)*Shade;
                    Ridge.Quad(A[K-1],B[K-1],B[K],A[K],Surface(Hue,.8f));
                }
            }
            for(int K=0;K<Bands;++K)A[K]=B[K];
        }
    }
    Ridge.Mount(Root,Grain,Land,false);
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
    constexpr int W=680,H=480,Cell=40,WestCells=204;
    // Do not advance the original ground, water and foam seed on the extension.
    FRandomStream WestGround(Map.Seed+610);
    for(int I=-WestCells;I<=H;++I)for(int J=0;J<=W;++J)
    {
        double X=(I-H*.5)*Cell,Y=(J-W*.5)*Cell;
        Point P(X,Y);
        double Z=Valley::Bed(P), Trail=FMath::Min(Map.Path(P),StockLane::Distance(P));
        if(X>7950||FMath::Abs(Y)>11930)Z+=FMath::Max(0.,FMath::Max(X-7950.,FMath::Abs(Y)-11930.))*.58;
        V N(Valley::Bed({X-16,Y})-Valley::Bed({X+16,Y}),Valley::Bed({X,Y-16})-Valley::Bed({X,Y+16}),32);
        double Variation=(I<0?WestGround:G).FRandRange(.89,1.06);
        auto Grass=FMath::Lerp(Dye(0x345928),Dye(0x89a359),float(.45+Wave(X*.53,Y*.53)*.48));
        float Road=1-Ease(46.,99.,Trail+Wave(X*3,Y*3)*11);
        Color Albedo=FMath::Lerp(Grass,Dye(0xae9066),Road);
        if(Valley::Lake(P)<100||Valley::CreekSide(P)<65)Albedo=Dye(0x978666);
        if(X> -16500&&X< -11100&&Y>3300&&Y<5200){
            // Leave a narrow, irregular band of exposed shingle on both banks.
            double Dry=FMath::Max(Glenoran::Bank(X)-Y,Y-Glenoran::FarBank(X));
            double Rim=Ease(32,130,Dry+32*Wave(X*3,Y*3));
            Albedo=FMath::Lerp(Dye(0xa09377),Albedo,float(Rim));
        }
        if(X>6150||FMath::Abs(Y)>10550)Albedo=FMath::Lerp(Albedo,Dye(0x716d64),float(Ease(0,1230,FMath::Max(X-6150.,FMath::Abs(Y)-10550.))));
        int K=Dirt.Add(V(X,Y,Z),N.GetSafeNormal(),Surface(Albedo*Variation,.7f));
        if(I==-WestCells||J==0)continue;
        int A=K-W-2;
        Dirt.Face(A,K-1,K); Dirt.Face(A,K,A+1);
    }
    Dirt.Mount(Root,Grain,Land);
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
    Pasture();
}
