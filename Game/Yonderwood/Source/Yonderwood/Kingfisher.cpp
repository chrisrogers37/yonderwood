#include "Evening.h"
#include "Clay.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace RiverBird
{
const FName BodyName(TEXT("Kingfisher")),HeadName(TEXT("KingfisherHead")),FeetName(TEXT("KingfisherFeet"));
const FName Pinions[]={TEXT("KingfisherWingL"),TEXT("KingfisherWingR")};
const FName Tips[]={TEXT("KingfisherWristL"),TEXT("KingfisherWristR")};
const FName Drops(TEXT("KingfisherSpray"));
const FName Crests[]={TEXT("KingfisherRing"),TEXT("KingfisherRingB"),TEXT("KingfisherRingC")};
constexpr double Strike=1.38;
const V PoolPoint(-13917,4090,Glenoran::WaterZ);

// Broken willow just off the shingle. The narrow fork passes across the
// toes. Keep the higher shoot behind the tail and out of the launch arc.
void Snag(Clay& Wood,Clay& LeavesMesh)
{
    const Color Bark=Dye(0x674531),WoodTip=Dye(0xc6975b);
    const V Butt(22,6,-148),Knee(28,15,-59),Fork(14,19,-19),Tip(31,26,-3);
    Wood.Rod(Butt,Knee,9,6,Bark,11);
    Wood.Rod(Knee,Fork,6.3,4.3,Bark,10);
    Wood.Rod(Fork,Tip,4.1,2.6,Bark,8);
    Wood.Rod(Tip,Tip+V(.3,0,.3),2.2,2.1,WoodTip);
    Wood.Rod(Fork,{0,8,-2.5},4,2.5,Bark);
    Wood.Rod({0,9,-2.5},{0,-9,-2.5},2.6,2.3,Bark,12);
    Wood.Rod({0,-9,-2.5},{-.3,-9.5,-2.4},2.1,1.8,WoodTip);
    for(int I=0;I<9;++I){
        V D=FRotator(0,40*I,0).Vector();
        V Joint=Knee+D*5.85;
        Wood.Rod(Butt+D*8.35,Joint,1.15,.84,Dye(I%3?0x77533d:0x442e25),5);
        Wood.Rod(Joint,Fork+D*4,.86,.42,Dye(I%2?0x553427:0x896348),5);
    }
    for(int I=0;I<4;++I){
        V Start=Knee+V(-.35,.1,1)*I*8.;
        V Bend=Start+V(27+I*3,5-I*7,17),End=Bend+V(27,-8,-15+I*4);
        Wood.Rod(Start,Bend,1.7,.8,Bark,6);
        Wood.Rod(Bend,End,.88,.25,Bark,5);
        for(int J=0;J<10;++J){
            double T=J*.1;
            V A=FMath::Lerp(Bend,End,T),B=A+V(9,(J%2?8:-8),-7-9*T);
            V Side(1.2,.5,1.4),Mid=FMath::Lerp(A,B,.42);
            Color Tint=Surface(Dye(J%3?0x769631:0x9dad4d),.2f);
            LeavesMesh.Quad(A,Mid+Side,B,Mid-Side,Tint);
        }
    }
}

// +X follows the bill. A short tail and a high round crown distinguish
// the silhouette, even when the bird is reduced to a spot over the water.
void Plumage(Clay& Body,Clay& Head,Clay& Feet)
{
    const Color Lake=Dye(0x0068ab),Azure=Dye(0x00c2ed),Ink=Dye(0x10192e);
    const Color Copper=Dye(0xff8728),Milk=Dye(0xfff3cc),Toe=Dye(0xf3652c);
    Body.Egg({0,0,0},{9.3,5.6,5.8},Lake,18,12);
    Body.Egg({1.4,0,-1.35},{8,5.65,5.2},Copper,18,12);
    Body.Egg({6.6,0,-.2},{4.1,4.65,4.62},Milk,16,10);
    Body.Egg({-2.6,0,3.1},{7.5,3.65,3.23},Azure,16,10);
    for(int I=-2;I<=2;++I)
        Body.Egg({-10,1.27*I,.8-I*I*.14},{5.8-I*I*.27,1.27,.66},
                 Dye(I?0x0868b1:0x0ebdeb),10,6,FRotator(4,-I*6,0));
    Head.Egg({0,0,0},{6.5,5.8,5.6},Dye(0x008abd),20,14);
    Head.Egg({.42,0,-.15},{6.53,6.06,2.75},Ink,20,10);
    Head.Egg({1.95,0,-3.11},{4.4,4.55,2.78},Milk,16,10);
    Head.Rod({4.5,0,.25},{17.8,0,-.86},1.95,.095,Ink,9);
    Head.Rod({5,0,-.94},{16.7,0,-.97},1.24,.095,Dye(0xb84223),8);
    Head.Rod({5.7,0,1.82},{16.9,0,-.64},.34,.07,Dye(0x567995),6);
    for(double S:{-1.,1.}){
        Head.Egg({-3.78,4.14*S,-1.85},{2.3,1.15,1.46},Milk,12,7,FRotator(-9,32*S,0));
        Head.Egg({-.94,5.51*S,-1.24},{3.04,.8,1.69},Copper,14,9,FRotator(14,9*S,0));
        Head.Egg({3.99,4.06*S,1.53},{1.83,.67,.58},Copper,12,7,FRotator(-14,-32*S,0));
        V EyeSpot(2.49,5.36*S,.43);
        Head.Egg(EyeSpot,{1.51,.75,1.51},Dye(0xeaa349),16,10);
        Head.Egg(EyeSpot+V(.06,.27*S,.05),{1.32,.97,1.32},Dye(0x080d18),16,10);
        Head.Egg(EyeSpot+V(.49,1.07*S,.53),V(.355),Dye(0xfffdec,1.8),9,6);
        // A row of pale bars across the blue cap, following its curvature.
        for(int I=-3;I<=3;++I){
            double X=1.48*I,Z=3.1-.064*X*X;
            double Y=5.8*FMath::Sqrt(1-Sq(X/6.5)-Sq(Z/5.6));
            Head.Egg({X,Y*S,Z},{.48,.38,.94},Dye(0x61e5ff),9,6,FRotator(27,0,26*S));
        }
        V Heel(0,1.98*S,.52);
        Feet.Rod(Heel,{-1,2*S,5.6},.58,.94,Toe,7);
        for(int I=-1;I<=1;++I){
            V Bend=Heel+V(1.91,.62*I,-.51);
            Feet.Rod(Heel,Bend,.45,.27,Toe,6);
            Feet.Rod(Bend,Bend+V(.61,0,-1.11),.28,.06,Ink,5);
        }
        Feet.Rod(Heel,Heel+V(-2.44,0,-1.37),.53,.18,Toe,6);
    }
}

// Separate the primaries at the wrist. Keep their overlapping roots
// under the coverts even at the deepest bend on a recovery stroke.
void FlightFeathers(Clay& Wing,Clay& Tip,double S)
{
    auto Feather=[S](Clay& M,V A,V B,double W,uint32 Paint){
        A.Y*=S; B.Y*=S;
        M.Egg((A+B)*.5,{(A-B).Size()*.53,W,.39},Dye(Paint),10,5,(B-A).Rotation());
    };
    for(int I=0;I<8;++I){
        Feather(Wing,{2,I*.94,0},{-5.-.18*I,1.25+I*1.11,-.46},
                1.19,I%2?0x1452a0:0x12397b);
        Feather(Tip,{2.1-I*.68,0,0},{.22-I*1.2,12.5-.206*I*I,-.75},
                1.25,I%2?0x17428a:0x173770);
    }
    Wing.Egg({.24,S*3.66,.1},{3.79,5.79,1.18},Dye(0x007dbc),16,8);
    Tip.Egg({-.7,S*1.56,.09},{3.34,4.1,.76},Dye(0x006cba),14,8,FRotator(0,S*23,0));
    for(int I=0;I<5;++I){
        Feather(Wing,{.4,I*1.54,.88},{-3.7,1.7+I*1.55,.24},1.16,I%2?0x069ed4:0x0486c1);
        Feather(Tip,{1.8-I*1.03,.14,.48},{.92-I*1.69,8.2-I*1.13,-.3},
                .85,I%2?0x0665b0:0x0a87c3);
        Wing.Egg({-.96,S*(.91+I*1.5),1.22},{.73,.39,.25},Dye(0x88f2ff),8,5);
    }
}

void Splash(Clay& Water,Clay& Ring)
{
    FRandomStream G(1586);
    for(int I=0;I<22;++I){
        V Out=FRotator(0,I*137.5,0).Vector();
        V Lip=Out*G.FRandRange(.29,.61)+V(0,0,G.FRandRange(.16,.47));
        Water.Rod(Out*.19,Lip,.073,.028,Dye(0x95d6db),5);
        V Drop=Out*G.FRandRange(.61,1.01)+V(0,0,G.FRandRange(.39,1.));
        Water.Egg(Drop,{.055,.055,.092},Dye(I%2?0xc4ffff:0xeffffc),6,4);
    }
    // Vary the height around the rim so it fades in broken arcs as it sinks.
    auto Rim=[](double A,double R){
        double Wavelet=FMath::Sin(A*7)+FMath::Sin(A*11);
        return V(R*FMath::Cos(A),.91*R*FMath::Sin(A),.18*Wavelet);
    };
    for(int I=0;I<72;++I){
        double A=I*UE_PI/36,B=(I+1)*UE_PI/36;
        double W=.044+.021*FMath::Sin(5*A);
        Ring.Quad(Rim(A,1-W),Rim(A,1),Rim(B,1),Rim(B,1-W),Dye(0xbfe9e2));
        Ring.Quad(Rim(A,1),Rim(A,1.03),Rim(B,1.03),Rim(B,1),Dye(0x206174));
    }
}

// Positions relative to water level, with tangents in cm/s. Use the crown
// vertex of Riverside's broad slab so the toes meet the existing stone.
struct Key {double Time; V Position,Velocity;};
V Course(double T,FRotator& Direction)
{
    static const V Up(0,0,1);
    static const V Rock=Valley::At({-13784,Glenoran::FarBank(-13784)+114},87)+V(.14*145,0,0);
    static const V Home=AWalker::PerchSpot()+Up*(9.6-Glenoran::WaterZ);
    static const V Away=Rock+Up*(9.6-Glenoran::WaterZ);
    static const Key Route[]={
        {.25,Home,V::ZeroVector},
        {.60,{-13832,3868,162},{-242,248,42}},
        {.93,{-13892,3972,146},{-118,335,-147}},
        // At this pitch the bill reaches 22.4 cm below the body.
        {Strike,{PoolPoint.X-.65,PoolPoint.Y-11.1,22.4},{10,170,-330}},
        {1.47,{-13915,4096,1},{40,200,0}},
        {1.70,{-13870,4143,39},{290,182,135}},
        {2.10,{-13727,4212,46},{315,219,-70}},
        {2.54,{-13596,4308,30},{230,247,30}},
        {2.98,{-13564,4446,47},{-106,312,74}},
        {3.46,{-13646,4594,98},{-245,299,136}},
        {3.87,{-13734,4717,156},{-183,226,-31}},
        {4.15,Away,V::ZeroVector},
        {8.55,Away,V::ZeroVector},
        {8.94,{-13842,4725,175},{-260,-244,50}},
        {9.40,{-13964,4586,137},{-178,-320,-120}},
        {9.90,{-13983,4417,72},{138,-342,-86}},
        {10.5,{-13758,4230,110},{448,-295,141}},
        {11.06,{-13620,4008,167},{20,-375,36}},
        {11.47,{-13674,3882,162},{-233,-220,-109}},
        {11.8,Home,V::ZeroVector}
    };
    if(T<=.25||T>=11.8)return Home+Up*Glenoran::WaterZ;
    if(T>=4.15&&T<=8.55)return Away+Up*Glenoran::WaterZ;
    int I=1;
    while(T>Route[I].Time)++I;
    const Key& A=Route[I-1];
    const Key& B=Route[I];
    double Dt=B.Time-A.Time,U=(T-A.Time)/Dt;
    const V M=A.Velocity*Dt,N=B.Velocity*Dt;
    Direction=FMath::CubicInterpDerivative(A.Position,M,B.Position,N,U).Rotation();
    Direction.Roll=32*(Ease(2.19,2.67,T)-Ease(2.91,3.44,T))
                   +28*(Ease(9.09,9.66,T)-Ease(9.95,10.4,T))
                   -36*(Ease(10.38,10.86,T)-Ease(11.18,11.61,T));
    return FMath::CubicInterp(A.Position,M,B.Position,N,U)+Up*Glenoran::WaterZ;
}
}

void AWalker::PrepareKingfisher()
{
    using namespace RiverBird;
    auto* Root=Land->GetOwner();
    Clay Wood,Twigs,Body,Head,Feet,Water,Ring;
    Snag(Wood,Twigs);
    Wood.Mount(Root,Grain,Land)->SetRelativeLocation(PerchSpot());
    Twigs.Mount(Root,Wind,Land,false)->SetRelativeLocation(PerchSpot());
    Plumage(Body,Head,Feet);
    auto* Bird=Body.Mount(Root,Lit,Land);
    Parts.Add(BodyName,Bird);
    Parts.Add(HeadName,Head.Mount(Root,Lit,Bird));
    Parts.Add(FeetName,Feet.Mount(Root,Lit,Land));
    for(int I=0;I<2;++I){
        Clay Wing,Tip;
        FlightFeathers(Wing,Tip,I?1.:-1.);
        auto* Shoulder=Wing.Mount(Root,Lit,Bird);
        Parts.Add(Pinions[I],Shoulder);
        Parts.Add(Tips[I],Tip.Mount(Root,Lit,Shoulder));
    }
    Splash(Water,Ring);
    Parts.Add(Drops,Water.Mount(Root,Lit,Land,false));
    for(FName Crest:Crests)Parts.Add(Crest,Ring.Mount(Root,Lit,Land,false));
    ShowKingfisher();
}

void AWalker::ShowKingfisher()
{
    using namespace RiverBird;
    const double T=BirdFlight,Clock=Day.Time;
    const double Air=Ease(.25,.5,T)-Ease(3.83,4.15,T)+Ease(8.55,8.84,T)-Ease(11.5,11.8,T);
    const double Dive=Ease(1.02,1.28,T)-Ease(1.52,1.74,T);
    const double Glide=Ease(1.92,2.12,T)-Ease(2.36,2.56,T)+Ease(9.31,9.56,T)-Ease(9.91,10.19,T);
    const double Open=(Ease(.14,.38,T)-Ease(4.,4.25,T)+Ease(8.45,8.7,T)-Ease(11.65,11.91,T))*(1-Dive);
    const double Phase=2*UE_PI*(5.35*T+.16*FMath::Sin(T*4.1));
    const double Beat=(1-Glide)*FMath::Sin(Phase);
    const double Cycle=FMath::Fmod(Clock,7.6);
    const double Peer=Ease(.54,.77,Cycle)-Ease(1.8,2.16,Cycle);
    const double Glance=Ease(3.1,3.33,Cycle)-Ease(4.71,4.96,Cycle);
    const double Bob=.44*FMath::Sin(3.3*Clock)-.88*Peer+.62*Glance;
    const double Crouch=Ease(.01,.18,T)-Ease(.18,.29,T)+Ease(8.32,8.47,T)-Ease(8.47,8.6,T);

    FRotator Travel=FRotator::ZeroRotator;
    V Center=Course(T,Travel);
    const double Facing=193+8*Glance-4*Peer;
    FRotator Rest(37+2*Bob-12*Crouch,Facing,0);
    FQuat Pose=FQuat::Slerp(Rest.Quaternion(),Travel.Quaternion(),Air);
    const double Lift=(1-Air)*(Bob-1.27*Crouch)-1.04*Beat*Air*Open;
    Parts.FindChecked(BodyName)->SetRelativeLocationAndRotation(Center+V(0,0,Lift),Pose);
    // Keep the claws fixed through each little head bob. Draw the legs
    // up against the underside as the bird leaves either perch.
    auto* Claws=Parts.FindChecked(FeetName).Get();
    Claws->SetVisibility(Air<.96);
    if(Air<.96){
        FRotator FeetRotation(0,Facing,0);
        Claws->SetRelativeLocationAndRotation(Center+V(0,0,-9.6+4*Air)-FeetRotation.Vector()*Air*4,FeetRotation);
        Claws->SetRelativeScale3D({1.-.76*Air,1.-.66*Air,1.-.7*Air});
    }
    FRotator Look(-4-24*Peer+8*Glance+4*Bob,Facing+33*Glance-16*Peer,9*Glance);
    FQuat Gaze=FQuat::Slerp(Look.Quaternion(),Travel.Quaternion(),Air);
    Parts.FindChecked(HeadName)->SetRelativeLocationAndRotation(
        {6.5+.72*Air,0,2.72-2.24*Air+.4*Bob*(1-Air)},Pose.Inverse()*Gaze);

    for(int I=0;I<2;++I){
        double S=I?1.:-1.;
        auto* Shoulder=Parts.FindChecked(Pinions[I]).Get();
        auto* Wrist=Parts.FindChecked(Tips[I]).Get();
        double Fold=1-Open;
        Shoulder->SetRelativeLocationAndRotation({3.,S*(4.97-.74*Open),.35+Open},
            FRotator(-80*Fold,S*(99*Fold+4*Open),-S*(11+48*Beat)*Open));
        Shoulder->SetRelativeScale3D({1-.28*Fold,1-.34*Fold,1});
        // A bent, swept wrist reduces drag on the upstroke and stays
        // behind the shoulder for the first part of the downstroke.
        double Upstroke=FMath::Cos(Phase)*(1-Glide);
        Wrist->SetRelativeLocationAndRotation({0,8*S,0},
            FRotator(0,S*(7+16*Upstroke)*Open,S*(5+29*Upstroke)*Open));
    }

    double Since=T-Strike;
    auto* SprayMesh=Parts.FindChecked(Drops).Get();
    const V Impact=PoolPoint-V(55*Since,0,0);
    const bool Splashing=Since>=0&&Since<.55;
    SprayMesh->SetVisibility(Splashing);
    if(Splashing){
        double Width=5+89*Since;
        SprayMesh->SetRelativeLocation(Impact);
        SprayMesh->SetRelativeScale3D({Width,Width,1+490*Since*(.55-Since)});
    }
    for(int I=0;I<UE_ARRAY_COUNT(Crests);++I){
        auto* Crest=Parts.FindChecked(Crests[I]).Get();
        double Age=Since-.19*I;
        bool Visible=Age>=0&&Age<1.76;
        Crest->SetVisibility(Visible);
        if(Visible){
            double Radius=8+69*Age-11*Age*Age;
            Crest->SetRelativeScale3D({Radius,Radius,1});
            Crest->SetRelativeLocation(Impact+V(0,0,.58-1.1*Ease(.91,1.76,Age)));
        }
    }
}
