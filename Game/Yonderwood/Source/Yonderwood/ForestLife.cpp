#include "Evening.h"
#include "Clay.h"
#include "Components/SpotLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace RoadWood
{
const V Up(0,0,1);
const Point PerchAlder(-7760,-255);
void Bough(Clay& Wood,Clay& Green);

// A curled frond with paired leaflets. Wind weight rises from the buried
// stem to the tip, keeping the crown still while the fronds move apart.
void Fern(Clay& M,FRandomStream& G,V Root,double Size)
{
    const double Start=G.FRandRange(0,360);
    for(int I=0;I<7;++I){
        V Out=FRotator(0,Start+I*137.5,0).Vector(),Across=Up^Out;
        const double L=Size*G.FRandRange(.73,1.16);
        const double Arch=I%3==0?.85:1.22;
        auto Curl=[&](double T){
            return Root+Out*(L*T*T*Arch)+Up*(L*T*(2.-Arch*1.12*T));
        };
        const Color Shade=Dye(I%3?0x92ad3a:0x62883e,G.FRandRange(.78,1.21));
        for(int K=0;K<8;++K){
            const double T=K*.125;
            V A=Curl(T),B=Curl(T+.125),Edge=Across*(L*.011*(1.-T*.53));
            M.Quad(A-Edge,B-Edge,B+Edge,A+Edge,Surface(Dye(0xb4bd56),T*.42));
            if(K==0)continue;
            double Spread=L*(.09+.12*FMath::Sin(T*UE_PI))*(1.4-T);
            for(double S:{-1.,1.}){
                V Tip=A+Across*(S*Spread)+(B-A)*1.12+Up*(.21*Spread);
                V Mid=(A+Tip)*.5+Up*(.11*Spread);
                V Half=(B-A)*.34;
                M.Quad(A,Mid-Half,Tip,Mid+Half,Surface(Shade*float(.74+.64*T),T*.42));
            }
        }
    }
}

// Scalloped brackets grow into the tree at the back. The pale growing
// margin and dark older rings follow the same uneven rim.
void Bracket(Clay& M,V Root,V Out,double R)
{
    const V Side=Up^Out;
    auto Rim=[&](int I,double Scale,double Lift){
        const double A=I*.26-1.56;
        const double Edge=1+.052*FMath::Sin(7*A+R);
        return Root+(Out*(FMath::Cos(A)*1.2)+Side*FMath::Sin(A))*(R*Scale*Edge)
                   +Up*(R*(Lift+.074*FMath::Sin(3*A+R)));
    };
    for(int I=0;I<12;++I){
        V A=Rim(I,1,0),B=Rim(I+1,1,0);
        V C=Rim(I,.90,.11),D=Rim(I+1,.90,.11);
        V E=Rim(I,.68,.2),F=Rim(I+1,.68,.2);
        M.Tri(Root-Up*(R*.27),B,A,Dye(0xe3b671));
        M.Quad(A,B,D,C,Dye(0xffeda8));
        M.Quad(C,D,F,E,Dye(0xe38a2d));
        M.Tri(Root+Up*(R*.28),E,F,Dye(0x9f471f));
    }
}

void Buttress(Clay& Wood,FRandomStream& G,V Foot,V Out,double R)
{
    V Side=Up^Out;
    double Reach=R*G.FRandRange(2.35,3.7);
    V A=Foot+Out*(R*.69)+Up*(R*G.FRandRange(1.5,3.2));
    V B=Valley::At(XY(Foot+Out*(R*1.09)),R*.86);
    V C=Valley::At(XY(Foot+Out*(Reach*.63)+Side*G.FRandRange(-10,10)),R*.21);
    V D=Valley::At(XY(Foot+Out*Reach),-3);
    Color Bark=Dye(0x705037,G.FRandRange(.78,1.23));
    Wood.Rod(A,B,R*.22,R*.42,Bark,6);
    Wood.Rod(B,C,R*.42,R*.39,Bark*.88f,6);
    Wood.Rod(C,D,R*.39,1,Bark,6);
    // Fill beneath the high ridge of the root on uneven ground.
    Wood.Rod(B,Foot-Up*R,R*.43,R*1.1,Bark*.82f,6);
    if(G.FRand()<.62){
        for(int I=0;I<4;++I){
            V P=FMath::Lerp(B,C,I*.31)+Up*(R*.32)+Side*G.FRandRange(-3,3);
            double L=R*G.FRandRange(.22,.43);
            Wood.Egg(P,{L,L*.98,L*.58},Dye(I%2?0x758336:0x9b9e43,G.FRandRange(.76,1.09)),6,3);
        }
    }
}
}

void AWalker::DressTrunk(Clay& Wood,Clay& LeavesMesh,Point Base,double Height,bool Deciduous)
{
    using namespace RoadWood;
    FRandomStream G(Map.Seed^FMath::RoundToInt(Base.X*19+Base.Y*73));
    V Foot=Valley::At(Base);
    const double R=Height*(Deciduous?.03:.026);
    double Start=G.FRandRange(0,360);
    for(int I=0;I<5;++I){
        V Out=FRotator(0,Start+I*72+G.FRandRange(-17,17),0).Vector();
        Buttress(Wood,G,Foot,Out,R);
    }
    // Work on the side facing the road, alternating a broken branch,
    // orange brackets, and bare bark along the climb.
    const double Yaw=Map.Path(Base+Point(0,40))<Map.Path(Base-Point(0,40))?90:-90;
    const double Face=Yaw+G.FRandRange(-56,56);
    int Kind=G.RandRange(0,4);
    if(Base==PerchAlder){
        Bough(Wood,LeavesMesh);
    } else if(Kind==0||Kind==1){
        double Low=G.FRandRange(38,80);
        int Count=G.RandRange(3,6);
        for(int J=0;J<Count;++J){
            V Out=FRotator(0,Face+J*19-42,0).Vector();
            Bracket(Wood,Foot+Up*(Low+J*11)+Out*(R*.74),Out,G.FRandRange(10,21));
        }
    } else if(Kind!=2){
        V Out=FRotator(0,Face,0).Vector(),Side=Up^Out;
        V A=Foot+Up*G.FRandRange(70,127);
        V B=A+Out*(R*1.58)+Up*21;
        V Tip=B+Out*G.FRandRange(12,44)+Side*14+Up*7;
        Wood.Rod(A,B,11,6,Dye(0x60412d));
        Wood.Rod(B,Tip,6,3.6,Dye(0x704630));
        Wood.Rod(Tip,Tip+Out,3.2,3.1,Dye(0xde9f61));
        Wood.Rod(B,B+Out*12+Up*24,3,1,Dye(0x684834),5);
    }
    for(int I=0;I<2;++I){
        V Out=FRotator(0,Face+I*83-45,0).Vector();
        Point P=Base+XY(Out)*(R+G.FRandRange(19,61));
        if(Map.Path(P)<173||(P-XY(MouseSpot())).Size()<170||(P-XY(ChimeSpot())).Size()<147)continue;
        Fern(LeavesMesh,G,Valley::At(P,-4),G.FRandRange(35,65));
    }
}

namespace RoadWood
{
const Point Feeding(-7800,-620);
struct Robin
{
    FName Body,Left,Right;
    Point Ground;
    V Perch;
    double Facing;
};
// Perches relative to the road, at three different heights on the alder fork.
const Robin Flock[]={
    {TEXT("RobinA"),TEXT("RobinAL"),TEXT("RobinAR"),{-7739,-659},{102,159,144},38},
    {TEXT("RobinB"),TEXT("RobinBL"),TEXT("RobinBR"),{-7803,-584},{  6,194,119},-56},
    {TEXT("RobinC"),TEXT("RobinCL"),TEXT("RobinCR"),{-7867,-646},{-94,161,161},75}
};

void Bough(Clay& Wood,Clay& Green)
{
    const V Base=Valley::At(Feeding);
    // This particular alder is part of the fixed row in Grove.
    const V Fork=Base+V(38,263,99);
    const Color Bark=Dye(0x67422d);
    Wood.Rod(Valley::At(PerchAlder,72),Fork,14,9,Bark);
    FRandomStream G(4416);
    for(const Robin& Bird:Flock){
        const V Seat=Base+Bird.Perch-Up*3;
        V Along=(Seat-Fork).GetSafeNormal(),Side=(Up^Along).GetSafeNormal();
        V Tip=Seat+Along*26+Up*14;
        Wood.Rod(Fork,Seat,7,3,Bark);
        Wood.Rod(Seat,Tip,3,1.3,Bark);
        for(double S:{-1.,1.}){
            V End=Tip+S*Side*16+Up*14;
            Wood.Rod(Tip,End,1.4,.42,Bark,5);
            for(int K=0;K<7;++K){
                V A=FMath::Lerp(Tip,End,K/6.);
                V D=FRotator(G.FRandRange(-28,32),K*137.,0).Vector();
                V Mid=A+D*8+Up*3,Half=(Up^D)*4;
                Green.Quad(A,Mid-Half,A+D*15,Mid+Half,Surface(Dye(K%2?0xb5b640:0x7b9b38),.17));
            }
        }
    }
}

void Plumage(Clay& Body,Clay& Wing,double S)
{
    const Color Ink=Dye(0x241a1d),Oat=Dye(0xffedba);
    const V Eye(7.1,S*3.39,5.74);
    Body.Egg(Eye,{.79,.76,.8},Ink,7,4);
    Body.Egg(Eye+V(.29,.55*S,.26),V(.21),Dye(0xfffbe4),5,3);
    V Leg(-.85,1.7*S,-7.3);
    Body.Rod({0,S*1.5,-3.5},Leg,.41,.32,Ink,5);
    Body.Rod(Leg,Leg+V(2.7,.4*S,-.1),.34,.14,Ink,5);
    Body.Rod({-4,S*1.5,1},{-15,S*2.4,3},2.1,1,Dye(0x463f36),5);
    // Feather fan in the resting pose. The entire wing pivots at the shoulder.
    Wing.Egg({-3.3,0,-.78},{5,1.25,2.73},Dye(0x645443),8,5,FRotator(13,0,0));
    for(int I=0;I<6;++I){
        V A(-3,.37*S,1.22-I*.59);
        V Tip(-12.9+I*.85,.38*S,-.28-I*.84);
        Wing.Rod(A,Tip,1.06,.37,Dye(I%2?0x4a3a36:0x302b2b),5);
        V Band=FMath::Lerp(A,Tip,.34);
        Wing.Rod(Band,Band+V(-1,0,-.32),1.03,.86,Oat,5);
    }
}

struct Sunbreak
{
    FName Name;
    Point Centre;
    float Candela;
};
const Sunbreak Gaps[]={
    {TEXT("RobinLight"),Feeding,24},
    {TEXT("RiseLight"),{-9310,-385},16},
    {TEXT("BendLight"),{-10360,177},18}
};
}

void AWalker::ForestLife()
{
    using namespace RoadWood;
    auto* OwnerActor=Land->GetOwner();
    for(const Robin& Bird:Flock){
        Clay Body,Left,Right;
        Body.Egg({0,0,0},{7.5,4.9,5.37},Dye(0x876449),10,6,FRotator(12,0,0));
        Body.Egg({1.1,0,-1.6},{5.74,4.45,3.98},Dye(0xf5e1b9),9,5);
        Body.Egg({4.6,0,5.3},{4.94,4.42,4.61},Dye(0x665644),10,6);
        Body.Egg({5.6,0,1.7},{4.4,4.56,5.15},Dye(0xf67928),10,6,FRotator(16,0,0));
        Body.Rod({8,0,4.1},{12.5,0,3.6},1.39,.18,Dye(0x312522),6);
        Plumage(Body,Left,-1.);
        Plumage(Body,Right,1.);
        auto* Breast=Body.Mount(OwnerActor,Lit,Land);
        Parts.Add(Bird.Body,Breast);
        Parts.Add(Bird.Left,Left.Mount(OwnerActor,Lit,Breast));
        Parts.Add(Bird.Right,Right.Mount(OwnerActor,Lit,Breast));
    }
    // Broad, soft-edged pools below the canopy. Keep the sun as the only
    // source of moving shadows on this stretch.
    for(const Sunbreak& Gap:Gaps){
        auto* Beam=NewObject<USpotLightComponent>(OwnerActor);
        Beam->SetupAttachment(Land);
        Beam->SetMobility(EComponentMobility::Movable);
        Beam->SetRelativeLocation(Valley::At(Gap.Centre,340));
        Beam->SetInnerConeAngle(9);
        Beam->SetOuterConeAngle(36);
        Beam->SetAttenuationRadius(615);
        Beam->SetCastShadows(false);
        Beam->SetLightColor(Dye(0xffdfa0));
        Beam->SetIntensityUnits(ELightUnits::Candelas);
        Beam->RegisterComponent();
        Parts.Add(Gap.Name,Beam);
    }
}

void AWalker::ForestLight(float Light)
{
    using namespace RoadWood;
    double Hour=Prefs.Preview<0?FMath::Fmod(Day.Hour,24.):Prefs.Preview;
    for(const Sunbreak& Gap:Gaps){
        auto* Beam=CastChecked<USpotLightComponent>(Parts.FindChecked(Gap.Name).Get());
        Beam->SetRelativeRotation(FRotator(-81.,180.+(Hour-12.)*25.,0));
        Beam->SetIntensity(Gap.Candela*Light*Light);
    }
}

void AWalker::ShowForestLife(float Dt)
{
    using namespace RoadWood;
    const double Distance=(XY(Position)-Feeding).Size();
    if(Dt>0 && Distance>2200 && FlockAge<0)return;
    // At the halfway mark the flock perches until the road is clear. Mirror
    // the flight if the player turns back while the birds are descending.
    constexpr double Trip=1.4;
    if(Dt>0 && Distance<385){
        if(FlockAge<0)FlockAge=0;
        if(FlockAge>Trip)FlockAge=2*Trip-FlockAge;
    }
    if(FlockAge>=0){
        if(FlockAge<Trip)FlockAge=FMath::Min(Trip,FlockAge+Dt);
        else if(Distance>530||FlockAge>Trip)FlockAge+=Dt;
        if(FlockAge>=2*Trip)FlockAge=-1;
    }
    const bool Returning=FlockAge>Trip;
    const double Phase=Returning?2*Trip-FlockAge:FlockAge;
    const V Road=Valley::At(Feeding);
    for(int I=0;I<UE_ARRAY_COUNT(Flock);++I){
        const Robin& Bird=Flock[I];
        const double T=FMath::Clamp((Phase-.12*I)/1.13,0.,1.);
        const double Rise=Ease(0,.13,T),LandOnBranch=Ease(.83,1.,T);
        const double Air=Rise*(1-LandOnBranch);
        const double Beat=FMath::Sin(Day.Time*(42.+I*3)+I);
        const double Peck=Ease(.67,1.,FMath::Sin(Day.Time*4.9+I*2.4))*(1.-T);
        V A=Valley::At(Bird.Ground),B=Road+Bird.Perch;
        V Feet=FMath::Lerp(A,B,Ease(0,1,T))+Up*((71+I*7)*FMath::Sin(T*UE_PI)+Air*Beat*2);
        const double HeadingFlight=(B-A).Rotation().Yaw+(Returning?-180.:0.);
        double Yaw=HeadingFlight+(1.-Rise)*FRotator::NormalizeAxis(Bird.Facing-HeadingFlight)
                    +LandOnBranch*FRotator::NormalizeAxis(-89.+I*16-HeadingFlight);
        double Pitch=Air*(Returning?-16.:26.)-Peck*41+3*FMath::Sin(Day.Time*3+I);
        // Tilt from the feet so the beak touches down without lifting the toes.
        FRotator Pose(Pitch,Yaw,0);
        Parts.FindChecked(Bird.Body)->SetRelativeLocationAndRotation(
            Feet+Pose.RotateVector(V(.85,0,7.4)),Pose);
        for(double S:{-1.,1.}){
            FRotator Sweep(-Air*(19+Beat*44),-S*Air*84,S*Air*81);
            Parts.FindChecked(S<0?Bird.Left:Bird.Right)->SetRelativeLocationAndRotation(
                V(1.4,S*4.14,1.6),Sweep);
        }
    }
}
