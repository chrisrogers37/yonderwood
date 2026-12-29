#include "Evening.h"
#include "Woodwork.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

bool AWalker::LunchAction(AHands* H,bool Activate)
{
    auto& D=Day;
    auto& Meal=D.Meal;
    bool Toggle=Action(H,TEXT("Lunch"),true);
    if(!Meal.InHands()&&!Toggle)return false;
    if(D.Doing!=Aim::None)return false;
    auto Say=[&](const TCHAR* Words){D.Hint=Words;D.HintTime=2.25;};
    if(Meal.InHands()){
        if(Toggle||D.Moving||D.Jump>0||Action(H,TEXT("Inspect"),true)){
            Meal.Stow();
            D.Jam.FinishMeal();
            D.HintTime=0;
            D.Hint.Reset();
        }else if(Meal.Open()){
            // Give the cloth time to open before accepting an eat action.
            if(Activate&&D.Time-D.UnwrappedAt>.38&&Meal.Eat()){
                const bool WithJam=D.Jam.EatJam();
                Say(WithJam?TEXT("Still tart. Just how she likes it."):TEXT("She saved me the heel again."));
            }
            else D.Looking=Aim::Eat;
        }
        return true;
    }
    if(!Meal.Packed())Say(Meal.Ready()?TEXT("She leaves my lunch by the window beside her chair."):
        TEXT("Just crumbs left until morning."));
    else if(D.Inside)Say(TEXT("I'll take it out into the fresh air."));
    else if(D.Ewe.Holding!=Supply::None||D.Touch>0||D.Pour>0||D.Find(1)>=0)
        Say(TEXT("I'll need both hands for that knot."));
    else if(Map.Depth(XY(Position))>3)Say(TEXT("Best keep the bread dry. Back to the bank."));
    else if(D.Moving||D.Jump>0)Say(TEXT("I'll stop a moment for lunch."));
    else if(Meal.Unwrap()){
        // A button pressed before unwrapping cannot eat on release.
        // Leave an active drag alone so the player can still turn.
        if(!H->Drag)H->ClearPointer();
        D.UnwrappedAt=D.Time;
        D.Hint.Reset();
        D.HintTime=D.Inspect=D.ParcelLift=D.Lift=D.CanDip=D.Reach=0;
        D.CanWater=D.Plot.Level();
        D.Looking=Aim::Eat;
    }
    return true;
}

namespace
{
Color Linen(int I,int J,float Shade=1)
{
    auto Stripe=[](int K){return K%10<3||K%10==4;};
    int N=int(Stripe(I))+int(Stripe(J));
    return Dye(N==2?0x315367:N==1?0x85a4a6:0xf3e5c5,Shade);
}

// A small flax bag. Gathered folds catch the window light above a
// madder-red tie. A little paper label hangs from the knot.
void SeedBag(Clay& M)
{
    constexpr int Sides=40;
    const double Heights[]={0.,.75,2.,4.,7.,9.5,11.,12.,13.,15.2};
    const double Radius[]={.72,.92,1.,1.03,.98,.8,.57,.42,.54,.76};
    auto Fold=[&](int I,int Row){
        const double A=2.*UE_PI*I/Sides;
        const double Z=Heights[Row];
        const double Pleat=FMath::Sin(8*A+.05*Z)+.28*FMath::Sin(13*A);
        const double Width=Radius[Row]*(1.+(.017+.11*Ease(7.,14.,Z))*Pleat);
        return V(5.7*Width*FMath::Cos(A)-Z*.073,8.1*Width*FMath::Sin(A),
                 Z+(Row==9?.54*Pleat:0.));
    };
    for(int I=0;I<Sides;++I){
        for(int Row=0;Row<9;++Row){
            const Color Linen=Dye(Row==8?0xf4d795:0xe7b96d,.94+.06*FMath::Cos(I*.95));
            M.Quad(Fold(I,Row),Fold(I+1,Row),Fold(I+1,Row+1),Fold(I,Row+1),Linen);
        }
        M.Tri(Fold(I,9),Fold(I+1,9),V(-1,0,12.8),Dye(0x8b572a));
    }
    const Color Red=Dye(0xa63820);
    auto Tie=[](int I){
        const double A=2.*UE_PI*I/24.;
        return V(2.81*FMath::Cos(A)-.88,3.8*FMath::Sin(A),11.94+.12*FMath::Cos(3*A));
    };
    for(int I=0;I<24;++I)M.Rod(Tie(I),Tie(I+1),.41,.41,Red,6);
    const V Knot=Tie(0);
    M.Egg(Knot,{.86,1.24,.89},Red);
    for(int S:{-1,1}){
        const V Bend(4.45,1.75*S,10.1), End(5.34,3.4*S,7.4+S*.6);
        M.Rod(Knot,Bend,.29,.3,Red);
        M.Rod(Bend,End,.3,.23,Red);
        M.Egg(End,{.39,.39,.48},Red);
    }
    M.Rod(Knot,{4.96,0,9.8},.21,.17,Red);
    M.Finish(.1f);
}

V LabelPoint(double Y,double Z,double Layer=0)
{
    return {6.82-.19*Z+Layer,Y,Z};
}

// Paint into the plane of the label. Use the same silhouettes as the
// satchel, with a dark outline and a small crescent of lighter ink.
void SeedLabel(Clay& M,int Type)
{
    const Color Paper=Dye(0xffedbd);
    M.Quad(LabelPoint(-4.4,1),LabelPoint(4.4,1),LabelPoint(4.4,8.5),LabelPoint(-4.4,8.5),Paper);
    M.Quad(LabelPoint(-4.4,8.5),LabelPoint(4.4,8.5),LabelPoint(2,10.4),LabelPoint(-2,10.4),Paper);
    auto Ink=[&](double Y,double Z,double W,double H,uint32 Tint,double Depth,double Slant=0.){
        auto Edge=[&](int I){
            double A=I*UE_PI/10.,T=FMath::Sin(A);
            return LabelPoint(Y+W*FMath::Cos(A)+T*Slant,Z+H*T,Depth);
        };
        for(int I=0;I<20;++I)M.Tri(LabelPoint(Y,Z,Depth),Edge(I),Edge(I+1),Dye(Tint));
    };
    Ink(0,9.75,.39,.38,0x7d382a,.04);
    for(int I=-1;I<=1;++I){
        Ink(I*1.85,I?7.1:7.6,.93,1.43,I?0x335537:0x628730,.05,I*.91);
        Ink(I*1.37,6.74,.14,1.29,Type==2?0xea9133:0xb9c365,.09,I*1.12);
    }
    if(Type==0){
        for(int I:{-1,1,0}){
            double Y=I*2.15,Z=I?4.9:3.58,L=I?.13:.26;
            Ink(Y,Z,1.51,1.65,0x972438,L);
            Ink(Y+.15,Z+.16,1.32,1.4,0xde3248,L+.04);
            Ink(Y,Z-1.27,.94,.57,0xfff8df,L+.07);
            Ink(Y+.58,Z+.76,.45,.25,0xffb994,L+.07);
        }
    }else if(Type==1){
        Ink(.3,2.31,.29,.9,0x915734,.12,.32);
        Ink(0,4.35,3.37,2.11,0x824456,.15);
        Ink(.02,4.25,3.03,1.79,0xfffbe5,.19);
        Ink(0,5.35,3.26,1.35,0x823668,.23);
        Ink(1.21,5.77,.95,.3,0xdd91af,.27);
    }else{
        Ink(-.25,2.3,.3,.97,0x903916,.12,.36);
        Ink(0,4.53,2.81,2.52,0x943d1b,.15);
        Ink(.11,4.66,2.54,2.31,0xe57713,.19);
        Ink(.36,4.95,2.22,1.97,0xffb612,.23);
        Ink(1.36,5.72,.71,.39,0xffeb8c,.27);
        Ink(-.82,3.92,.89,.16,0xb84d12,.27,.24);
    }
    M.Finish(.1f);
}

void Wrap(Clay& Mesh)
{
    // Gather the checked cloth at a small knot. Pleats curl towards the tie.
    auto Fold=[](int I,int J){
        double A=I*UE_PI/32., T=J/22.;
        double R=.2+FMath::Pow(FMath::Max(0.,FMath::Sin(T*UE_PI)),.48)*.85;
        R+=.045*FMath::Sin(9*A+T*3)+.024*FMath::Sin(14*A-T);
        return V(10*R*FMath::Cos(A),13.4*R*FMath::Sin(A),T*14+.6*R*FMath::Cos(3*A));
    };
    for(int I=0;I<64;++I){
        Mesh.Tri(V::ZeroVector,Fold(I+1,0),Fold(I,0),Linen(I,0));
        for(int J=0;J<22;++J)
            Mesh.Quad(Fold(I,J),Fold(I+1,J),Fold(I+1,J+1),Fold(I,J+1),Linen(I,J,.94+.06*FMath::Sin(7.*I+J)));
    }
    Mesh.Egg({0,0,14},{3.6,3.4,2.4},Dye(0xebe0c6),14);
    for(int S:{-1,1}){
        Mesh.Egg({.6,S*4.,15.6},{2.6,5.,1.8},Dye(0x82a5a7),12,6,FRotator(0,14,-S*18));
        Mesh.Rod({0,0,14.},{1,S*8.,17.},.8,.4,Dye(0xf8eac9));
        for(int I=0;I<32;++I){
            auto Cord=[&](double A){return V(3.34*FMath::Cos(A),3.39*FMath::Sin(A),13.92+.47*S+.24*FMath::Cos(3*A));};
            Mesh.Rod(Cord(I*UE_PI/16.),Cord((I+1)*UE_PI/16.),.28,.28,Dye(0xb7884b),5);
        }
    }
}

void Napkin(Clay& M,FRandomStream& G)
{
    auto Weave=[](int I,int J){
        double X=(I-12)*.93,Y=J-17;
        double Edge=Ease(7,11,FMath::Abs(X))+Ease(12,17,FMath::Abs(Y));
        return V(X+.35*FMath::Sin(Y*.7),Y+.3*FMath::Cos(X*.93),
                 -.2-.74*Edge*Edge+.38*Edge*FMath::Cos(.92*X-.61*Y));
    };
    for(int I=0;I<24;++I)for(int J=0;J<34;++J){
        // A little gathered fabric where the player holds the napkin.
        double Fold=.92+.11*FMath::Cos(.62*I+.34*J);
        M.Quad(Weave(I,J),Weave(I+1,J),Weave(I+1,J+1),Weave(I,J+1),Linen(I,J,Fold));
        if(I==0||I==23){
            V P=Weave(I?24:0,J);
            M.Rod(P,P+V(I?1.:-1.,G.FRandRange(-.22,.22),-1.25),.1,.06,Dye(0xefe0c5),4);
        }
    }
    M.Finish(.1f);
    for(int I=0;I<42;++I)
        M.Egg(Weave(G.RandRange(5,19),G.RandRange(7,26))+V(0,0,.16),{.24,.15,.2},Dye(I%2?0x9e5222:0xe1a660),5,3);
}

// The cut face of the half boule points towards the player along -X.
const V CutCenter(-4.25,0,3.45);
V HeelSurface(double U,double A)
{
    double R=FMath::Sqrt(FMath::Max(.001,1.-U*U))*(1+.034*FMath::Cos(A*7+U*3));
    return V(CutCenter.X+10.5*U,7.2*R*FMath::Cos(A),FMath::Max(0.,3.15+5.65*R*FMath::Sin(A)));
}

void Heel(Clay& M,FRandomStream& G)
{
    for(int I=0;I<48;++I){
        double A=I*UE_PI/24.,B=A+UE_PI/24.;
        V P=HeelSurface(0,A),Q=HeelSurface(0,B);
        V Inner=FMath::Lerp(CutCenter,P,.91),Next=FMath::Lerp(CutCenter,Q,.91);
        M.Tri(CutCenter,Next,Inner,Dye(0xedc386,G.FRandRange(.95,1.04)));
        M.Quad(Inner,Next,Q,P,Dye(0x934421));
        for(int K=0;K<20;++K){
            double U=K*.05;
            double Score=FMath::Cos(U*19+FMath::Cos(A)*1.93);
            uint32 Crust=FMath::Sin(A)>.48&&Score>.77?0xeca64f:Score>.34?0x994319:0xb45e27;
            M.Quad(HeelSurface(U,A),HeelSurface(U,B),HeelSurface(U+.05,B),HeelSurface(U+.05,A),Dye(Crust,G.FRandRange(.79,1.13)));
        }
    }
    for(int I=0;I<118;++I){
        V Spot=FMath::Lerp(CutCenter,HeelSurface(0,G.FRandRange(.0,6.28)),FMath::Sqrt(G.FRand())*.84);
        double R=G.FRandRange(.045,.27);
        M.Egg(Spot,{.04,R,R*1.15},Dye(I%4?0xc89055:0x9a632f),6,4);
    }
    for(int I=0;I<65;++I){
        V Spot=HeelSurface(G.FRandRange(.03,.86),G.FRandRange(.54,2.65));
        M.Egg(Spot,{.19,.38,.13},Dye(I%4?0xe5bf7c:0x693419),7,4,FRotator(0,G.FRandRange(0,180),0));
    }
}

void SpreadJam(Clay& M)
{
    // Follow the outline of the heel. Leave a rim of bare crumb and taper
    // the edge of the spread into the cut, beyond the raised bread pores.
    auto Spread=[](int I,int Ring){
        double A=I*UE_PI/24.;
        double Edge=.74+.051*FMath::Sin(5*A)+.037*FMath::Cos(9*A)+.024*FMath::Sin(17*A);
        V P=FMath::Lerp(CutCenter,HeelSurface(0,A),Edge*Ring/10.);
        double Stroke=FMath::Sin(4*P.Z-.93*P.Y+.13*P.Y*P.Y);
        P.X-=Ring==10?-.02:.29+.047*Stroke+.028*FMath::Cos(2.6*P.Y+P.Z);
        return P;
    };
    for(int I=0;I<48;++I){
        M.Tri(Spread(I,0),Spread(I+1,1),Spread(I,1),Dye(0xc1153a));
        for(int J=1;J<10;++J){
            V P=Spread(I,J);
            float Shade=.98+.19*FMath::Sin(P.Y*1.7-P.Z*3.)+.12*FMath::Cos(P.Y+P.Z*4.);
            M.Quad(P,Spread(I+1,J),Spread(I+1,J+1),Spread(I,J+1),Dye(J==9?0x941032:0xc1153a,Shade));
        }
    }
    // Broken fruit with little glints on the upper edges, and golden seeds.
    FRandomStream G(712);
    for(int I=0;I<27;++I){
        V P=Spread(I*17%48,G.RandRange(2,8));
        double R=G.FRandRange(.19,.46);
        M.Egg(P,{.18,R,R*.71},Dye(I%3?0x8a0b31:0xe12240),9,5);
        M.Egg(P+V(-.15,-R*.23,R*.28),{.044,R*.31,R*.14},Dye(0xff8773),7,4);
    }
    for(int I=0;I<18;++I)
        M.Egg(Spread(I*13%48,G.RandRange(1,8)),{.085,.115,.056},Dye(0xffb469),7,4,FRotator(0,0,I*37));
}

void Cheese(Clay& M)
{
    V Tip(-3.65,-5.35,0),Z(0,0,4.5);
    auto Rim=[&](double T){return Tip+V(13.*FMath::Sin(T+.4),13.*FMath::Cos(T+.4),0);};
    for(int I=-9;I<9;++I){
        V A=Rim(I*.052),B=Rim((I+1)*.052);
        M.Tri(Tip+Z,FMath::Lerp(B,Tip,.07)+Z,FMath::Lerp(A,Tip,.07)+Z,Dye(0xf6d089));
        M.Tri(Tip,A,B,Dye(0xc58231));
        M.Quad(A+Z,B+Z,B,A,Dye(0xb65821));
        M.Quad(A+Z,B+Z,FMath::Lerp(B,Tip,.07)+Z,FMath::Lerp(A,Tip,.07)+Z,Dye(0xcf7b2e));
    }
    for(int S:{-1,1}){
        V A=Rim(S*.468);
        M.Quad(Tip+Z*.12,A+Z*.12,A+Z*.91,Tip+Z*.91,Dye(0xf3c472));
        M.Quad(Tip+Z,Tip+Z*.91,A+Z*.91,A+Z,Dye(0xeeb061));
        M.Quad(Tip,Tip+Z*.12,A+Z*.12,A,Dye(0xb4793b));
        for(int I=0;I<5;++I){
            V Hole=FMath::Lerp(Tip,A,.29+.135*I)+V(0,0,2.3+1.1*FMath::Cos(I*4.5));
            M.Egg(Hole,{.076,.22,.115},Dye(0xc7853e),9,5,FRotator(0,-23.-S*26.,0));
        }
    }
    for(V Spot:{V(-2,-1,4.5),V(1,1,4.5),V(-1.3,4.5,4.5),V(2.9,3.4,4.5)})
        M.Egg(Spot,{.27,.15,.04},Dye(0xd79b54));
}

void Wildflowers(Clay& M,FRandomStream& G,V Base)
{
    double Profile[]={5,6,8,8.7,8.6,8,6.3,4,3.6,3.6,4.3};
    for(int I=0;I<10;++I)
        M.Rod(Base+V(0,0,I*2),Base+V(0,0,I*2+2),Profile[I],Profile[I+1],
              Dye(I==3||I==6?0xede1b7:I==9?0xa77c4d:0x37616b),24);
    for(int I=0;I<14;++I){
        double A=I*2.4;
        V Dir(FMath::Cos(A),FMath::Sin(A),0);
        V Bloom=Base+V(0,0,G.FRandRange(30,48))+Dir*G.FRandRange(3,16);
        V Neck=Base+Dir*2+V(0,0,19);
        M.Rod(Neck,Bloom,.25,.19,Dye(0x577535),5);
        M.Egg(FMath::Lerp(Neck,Bloom,.44)+Dir*2,{4,1.3,.35},Dye(0x728346),7,4,FRotator(29,A*180/UE_PI,0));
        for(int J=0;J<7;++J){
            double T=J*2*UE_PI/7.;
            M.Egg(Bloom+V(1.53*FMath::Cos(T),1.53*FMath::Sin(T),.5),{1.9,.77,.41},Dye(I%3?0xffedcd:0xa79bcc),7,4,FRotator(16,T*180/UE_PI,0));
        }
        M.Egg(Bloom+V(0,0,.67),{1.17,1.17,.91},Dye(0xe8a72e));
    }
}
}

void AWalker::PrepareLunch()
{
    auto* Root=Land->GetOwner();
    const V Top=WindowParcel()-V(0,0,14);
    Map.Block(XY(Top),46,104);
    FRandomStream G(31577);
    Clay Oak,Flowers,Parcel,Cloth,Bread,Wedge,Jam;
    Oak.Joinery=true;
    for(int S:{-1,1}){
        for(int J:{-1,1}){
            V P=Top+V(S*17,J*45,0);
            Hew(Oak,G,P-V(0,0,87),P-V(0,0,4),6,6,Dye(0x744832));
            for(double H:{18.,66.,77.})Oak.Rod(P-V(0,0,H),P-V(0,0,H+3),5,4.5,Dye(0x895530),12);
        }
        Oak.Box(Top+V(0,45*S,-12),{36,4,16},Dye(0x764930));
        Oak.Box(Top+V(20,21*S,-12),{4,40,14},Dye(0x895635));
        Oak.Egg(Top+V(24,21*S,-12),{3,2.6,2.6},Surface(Dye(0xb58342),.8f));
        Oak.Box(Top+V(17*S,0,-68),{4,92,6},Dye(0x68402b));
    }
    for(int I=-1;I<=1;++I){
        Oak.Box(Top+V(15.7*I,0,-2),{15.5,106,4},Dye(0xa16d43,G.FRandRange(.79,1.08)));
        Oak.Box(Top+V(12*I,0,-64),{11.6,83,3},Dye(0x764932));
    }
    Oak.Rod(Top,Top+V(0,0,2.2),18,17.6,Dye(0xcea369),36);
    Wildflowers(Flowers,G,Top+V(-9,-33,0));
    Clay Seeds;
    SeedBag(Seeds);
    Clay AtWindow=Seeds;
    // A few seeds left on the board when the bag was tied.
    for(int I=0;I<7;++I){
        V P(7.+2.2*FMath::Cos(2.3*I),5.+I,.31);
        AtWindow.Egg(P,{.61,.41,.32},Surface(Dye(I%2?0x724122:0xd39c57),.1f),8,4,FRotator(0,43*I,0));
    }
    auto* Bag=AtWindow.Mount(Root,Handwork,Land,true,true);
    Bag->SetRelativeLocationAndRotation(WindowSeeds()-V(0,0,8),FRotator(0,21,0));
    Bag->SetVisibility(false);
    Parts.Add(TEXT("WindowSeeds"),Bag);
    Wrap(Parcel);
    Napkin(Cloth,G);
    Heel(Bread,G);
    SpreadJam(Jam);
    Cheese(Wedge);
    Oak.Mount(Root,Grain,Land);
    Flowers.Mount(Root,Lit,Land);
    Parcel.Finish(.1f);
    Wedge.Finish(.48f);
    Bread.Finish(.45f);
    // The farmhouse loaf and the smaller piece set aside for supper
    // share the same crust and crumb as the packed lunch.
    auto* Loaf=Bread.Mount(Root,Handwork,Land,true,true);
    Loaf->SetRelativeLocationAndRotation({-62,-2770,106.2},FRotator(0,-21,0));
    Loaf->SetRelativeScale3D({1.82,1.76,1.52});
    auto* Crust=Bread.Mount(Root,Handwork,Land,false,true);
    Crust->SetRelativeScale3D({.54,.62,.62});
    Parts.Add(TEXT("SupperCrust"),Crust);
    auto* Package=Parcel.Mount(Root,Handwork,Land,true,true);
    Package->SetRelativeLocation(Top+V(0,0,2.3));
    Parts.Add(TEXT("LunchWindow"),Package);
    auto Carry=[&](FName Name,Clay& M){
        auto* Part=M.Mount(Root,Handwork,Eye,false,true);
        Part->SetVisibility(false);
        Parts.Add(Name,Part);
        return Part;
    };
    Carry(TEXT("LunchCarry"),Parcel);
    auto* Held=Carry(TEXT("CarrySeeds"),Seeds);
    for(int Type=0;Type<3;++Type){
        Clay Label;
        SeedLabel(Label,Type);
        TArray<FVector2D> UV;
        for(V P:Label.Points)UV.Emplace(P.Y,P.Z);
        for(auto* Mesh:{Bag,Held}){
            Mesh->SetMaterial(Type+1,Handwork);
            Mesh->CreateMeshSection_LinearColor(Type+1,Label.Points,Label.Indices,Label.Normals,UV,Label.Colors,{},false,false);
            Mesh->SetMeshSectionVisible(Type+1,false);
        }
    }
    Carry(TEXT("LunchCloth"),Cloth);
    auto* HeelPart=Carry(TEXT("LunchBread"),Bread);
    auto* Spread=Jam.Mount(Root,Handwork,HeelPart,false,true);
    Spread->SetVisibility(false);
    Parts.Add(TEXT("LunchJam"),Spread);
    Carry(TEXT("LunchCheese"),Wedge);
}

void AWalker::ShowLunch(double Bob)
{
    const auto& D=Day;
    const auto& Meal=D.Meal;
    auto Part=[&](FName Name){return Parts.FindChecked(Name).Get();};
    Part(TEXT("LunchWindow"))->SetVisibility(Meal.Ready());
    Part(TEXT("WindowSeeds"))->SetVisibility(D.Memory.Ready());
    for(FName Name:{FName(TEXT("WindowSeeds")),FName(TEXT("CarrySeeds"))}){
        auto* Mesh=CastChecked<UProceduralMeshComponent>(Part(Name));
        for(int Type=0;Type<3;++Type){
            const bool Show=Type==D.Memory.SeedType();
            if(Mesh->IsMeshSectionVisible(Type+1)!=Show)Mesh->SetMeshSectionVisible(Type+1,Show);
        }
    }
    auto& Left=Poses[0];
    auto& Right=Poses[1];
    auto* Parcel=Part(TEXT("LunchCarry"));
    bool Lift=!InspectGift()&&Meal.Packed()&&D.Find(1)<0&&D.Touch<=0&&D.Ewe.Holding==Supply::None&&
        (D.ParcelLift>0||(D.Showing(Pocket::Lunch)&&(D.Preview==Pocket::Lunch||(!D.Plot.Bunches&&!D.Jam.Holding()))));
    Parcel->SetVisibility(Lift);
    if(Lift){
        double Z=-16.+Bob-(D.ParcelLift>0?19*(1.-Ease(0.,.36,D.ParcelLift)):0);
        Parcel->SetRelativeLocationAndRotation({57,-16,Z},FRotator(4,-20,0));
        Left={Grip::Basket,{51.,-29.,Z+2.5},FRotator(2,8,0)};
    }
    auto* Cloth=Part(TEXT("LunchCloth"));
    auto* Bread=Part(TEXT("LunchBread"));
    auto* Wedge=Part(TEXT("LunchCheese"));
    double T=Meal.Elapsed;
    Cloth->SetVisibility(Meal.InHands());
    const bool ShowBread=Meal.InHands()&&T<2.84;
    Bread->SetVisibility(ShowBread);
    Part(TEXT("LunchJam"))->SetVisibility(ShowBread&&D.Jam.OnBread());
    Wedge->SetVisibility(Meal.InHands()&&T<1.20);
    if(!Meal.InHands())return;
    double Down=1-Ease(0,.38,D.Time-D.UnwrappedAt)+Ease(3.,Lunch::Duration,T);
    V Center(56,0,-10.85-34*Down+.26*FMath::Sin(D.Time*2.8));
    FRotator TiltUp(18,0,0);
    Cloth->SetRelativeLocationAndRotation(Center,TiltUp);
    Left={Grip::Cloth,Center+V(-4.8,-18.15,-3.3),FRotator(1,6,0)};
    V Palm=Center+V(-4.8,18.15,-3.3);
    double Holding=0,ToMouth=0;
    auto Bite=[&](USceneComponent* Food,V Offset,double Start,double End){
        double Reach=Ease(Start,Start+.4,T)*(1-Ease(End,End+.46,T));
        double Raise=Ease(Start+.4,End,T)*(1-Ease(End,End+.46,T));
        V At=FMath::Lerp(Center+TiltUp.RotateVector(Offset),V(17,2.,-17.),Raise);
        Food->SetRelativeLocationAndRotation(At,FRotator(18+Raise*20,Raise*26,0));
        V Pinch=At+V(-3.25,7.4,2.35);
        Pinch.Y+=Raise*4.;
        Palm=FMath::Lerp(Palm,Pinch,Reach);
        Holding=FMath::Max(Reach,Holding);
        ToMouth=FMath::Max(Raise,ToMouth);
    };
    Bite(Wedge,{-1.3,6.72,-.44},0,1.2);
    Bite(Bread,{0,-6.86,-.37},1.64,2.84);
    Right={Holding>.31?Grip::Bite:Grip::Cloth,Palm,
           FRotator(1.-3*Holding,-6.-17*Holding-25*ToMouth,7.*Holding)};
}
