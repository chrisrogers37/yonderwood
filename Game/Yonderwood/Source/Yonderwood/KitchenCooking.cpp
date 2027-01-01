#include "Evening.h"
#include "CookingAction.h"
#include "Clay.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

// Share the soft translucent mask generator from Village.cpp.
namespace VillageStreet { UMaterialInstanceDynamic* Woodsmoke(AActor* Owner); }

namespace HearthCooking
{
const V SurfaceAt(-6,-3272,120.4);
const FName Slices[]={TEXT("CookRadish"),TEXT("CookTurnip"),TEXT("CookBeet")};
const FName Toss[]={TEXT("TossRadish"),TEXT("TossTurnip"),TEXT("TossBeet")};
const FName Steam[]={TEXT("CookSteamA"),TEXT("CookSteamB"),TEXT("CookSteamC")};
const FName Bubbles[]={TEXT("CookBubbleA"),TEXT("CookBubbleB"),TEXT("CookBubbleC")};

constexpr int PiecesPerRoot=6;
FName Slice(int Type,int Index)
{
    return Index==0?Slices[Type]:FName(Slices[Type],Index);
}

// Cut across a root, then halve the round. Follow the imperfect rind
// with pale growth rings on both cut faces so a tumbling beet reads too.
void CutRoot(Clay& M,int Type,int Cut)
{
    const Color Skin=Dye(Type==0?0xc12644:Type==1?0x814566:0xad4615);
    const Color Flesh=Dye(Type==0?0xffe4dd:Type==1?0xfff3c5:0xffb52b);
    const Color Ring=Dye(Type==0?0xffabb0:Type==1?0xffdd94:0xffdb66);
    const double Width=2.7+.43*FMath::Cos(Cut*2.5)+.17*Type;
    const double Depth=3.55+.45*FMath::Sin(Cut*1.7);
    const double Thick=.79+.17*FMath::Cos(double(Cut));
    auto Edge=[&](int J,double R,int Face){
        const double A=J*UE_PI/12.,K=R*(1.+.041*FMath::Sin(2.5*J+Cut));
        return V(Width*K*FMath::Cos(A),Depth*(K*FMath::Sin(A)-.43),
            Face*(Thick-.14*K)+K*.14*FMath::Sin(A+Cut));
    };
    for(int J=0;J<12;++J){
        M.Quad(Edge(J,1,-1),Edge(J+1,1,-1),Edge(J+1,1,1),Edge(J,1,1),Skin);
        for(int Face:{-1,1}){
            int A=Face>0?J:J+1,B=Face>0?J+1:J;
            M.Tri(Edge(A,0,Face),Edge(A,.39,Face),Edge(B,.39,Face),Flesh);
            double Start=.39;
            for(double End:{.5,.72,.8,.91,1.}){
                const bool Band=End==.5||(Type==2&&End==.8);
                const Color C=End==1.?Skin:Band?Ring:Flesh;
                M.Quad(Edge(A,Start,Face),Edge(A,End,Face),Edge(B,End,Face),Edge(B,Start,Face),C);
                Start=End;
            }
        }
    }
    M.Quad(Edge(12,1,-1),Edge(0,1,-1),Edge(0,1,1),Edge(12,1,1),Flesh);
}

// Bound the whole rolled lip by its narrowest section. The 42 sides
// leave 20*cos(pi/42) cm at the flats up to 7.6 cm above the broth.
// Aim in from the open side of the stone arch even on angled approaches.
struct Stirring
{
    V Cup,Axis,Tangent;
    double Load;
    Stirring(double Age,V Observer)
    {
        const V Offset=Observer-SurfaceAt;
        const double Close=1.-Ease(68.,122.,Offset.Size2D());
        const double Reach=Ease(.71,1.045,Age)*(1.-Ease(2.04,2.39,Age));
        const double Turn=2*UE_PI*Ease(.96,2.1,Age);
        Load=FMath::Sin(Turn-.45);
        // Flatten the shaft over the lip, especially on the way back
        // as the eye drops. Once clear, lower the cup faster than the
        // hand so the spoon turns upright and leaves with the wrist.
        const double Travel=1.-Reach;
        const double Lower=Ease(.56,1.,Travel);
        // Let the wrist lead the return for another beat before the
        // final drop. Keep both ends of the lowering curve at rest.
        const double Drop=Lower-2.*Lower*Lower*Lower*(1.-Lower)*Ease(2.04,2.23,Age);
        const double Return=Ease(2.04,2.21,Age)*(1.-Ease(.43,.82,Travel));
        const double Tilt=FMath::DegreesToRadians(57.8-2.3*Close+1.2*Load
            +15.*Ease(.01,.31,Travel)+13.*Return-40.*Drop);
        const double ObserverAngle=FMath::RadiansToDegrees(FMath::Atan2(Offset.X,Offset.Y));
        auto Out=[](double Degrees){
            double A=FMath::DegreesToRadians(Degrees);
            return V(FMath::Sin(A),FMath::Cos(A),0);
        };
        // Start turning toward the elbow before the cup crosses the
        // rim. Keep the cap clear of the cheek on a low approach.
        const V Radial=Out(FMath::Clamp(ObserverAngle-26.+2.*FMath::Sin(Turn+.3)
            +15.*Ease(0.,.38,Travel),-49.,42.));
        Axis=Radial*FMath::Sin(Tilt)+V::UpVector*FMath::Cos(Tilt);
        Tangent=Radial^V::UpVector;
        const V Stroke=Tangent*(7.3*FMath::Cos(Turn))+Radial*(-3.6+3.2*FMath::Sin(Turn));
        // Pass in front of the iron bail, round its right ear, then
        // draw the spoon back through the open side of the arch.
        const double Limit=72.+11.*Ease(.44,.68,Travel)-24.*Drop;
        const double Room=FMath::Clamp(Offset.Size2D()-80.,0.,60.);
        const V Rest=Out(FMath::Clamp(ObserverAngle+69.,-49.,Limit))*(48.+.32*Room*Drop);
        Cup=SurfaceAt+FMath::Lerp(Stroke,Rest,Travel);
        Cup.Z+=FMath::Lerp(-1.5-.83*FMath::Sin(Turn),16.,Ease(0.,.17,Travel))-74.*Drop;
        // Bring the whole spoon below the sight line before hiding it.
        // Kneeling on the right already brings the eye over the handle.
        const double OverHandle=Ease(0.,25.,ObserverAngle)*(1.-Ease(176.,193.,Observer.Z));
        Cup=Cup+Offset.GetSafeNormal2D()*(.34*Offset.Size2D()*Ease(.85,1.,Travel)*(1.-OverHandle));
    }
    V AtBroth() const { return Cup+Axis*((SurfaceAt.Z-Cup.Z)/Axis.Z); }
};

// A shallow carved cup with a rolled edge, local +Z along the haft.
void Ladle(Clay& M)
{
    const int First=M.Points.Num();
    auto Rim=[](int I,double R,double Back=0.){
        double A=I*UE_PI/12.;
        return V(1.45*R*R-Back,3.57*R*FMath::Cos(A),5.2*R*FMath::Sin(A));
    };
    for(int I=0;I<24;++I){
        // Continuous bevel around a solid carved back. The end grain
        // stays visible as the spoon comes up out of the broth.
        M.Tri(V::ZeroVector,Rim(I,.6),Rim(I+1,.6),Dye(0x894923));
        M.Quad(Rim(I,.6),Rim(I,1),Rim(I+1,1),Rim(I+1,.6),Dye(0xc6823d));
        M.Quad(Rim(I,1),Rim(I,1.06,.26),Rim(I+1,1.06,.26),Rim(I+1,1),Dye(0xf0b569));
        M.Quad(Rim(I,1.06,.26),Rim(I,1,.48),Rim(I+1,1,.48),Rim(I+1,1.06,.26),Dye(0xd4934c));
        M.Quad(Rim(I,1,.48),Rim(I,.6,.53),Rim(I+1,.6,.53),Rim(I+1,1,.48),Dye(0xae6934));
        M.Tri(Rim(I,0,.55),Rim(I+1,.6,.53),Rim(I,.6,.53),Dye(0xa55d2c));
    }
    M.Rod({1.,0,4.},{0,0,11},1.43,.85,Dye(0xc28643),12);
    constexpr double Neck=StirHeight-6.,Cap=StirHeight+9.;
    M.Rod({0,0,11},{0,0,Neck},.85,StirRadius,Dye(0xd19750),14);
    M.Rod({0,0,Neck},{0,0,Cap},StirRadius,StirRadius,Dye(0xd19750),16);
    M.Egg({0,0,Cap},{1.29,1.29,1.5},Dye(0xb46c36),14,7);
    // Sample one piece of timber across the hollow, bevel and haft.
    // The damp end takes a deeper stain. Leave the turned bands crisp.
    for(int I=First;I<M.Points.Num();++I){
        const V P=M.Points[I];
        const double Cut=P.Y+.32*P.X+.11*FMath::Sin(.16*P.Z+.6*P.Y);
        const double Grain=.16*FMath::Sin(5.4*Cut)+.08*FMath::Cos(8.7*Cut+.4*P.X);
        const double Wet=1.-Ease(2.,12.,P.Z+.45*P.Y);
        const double Rub=Ease(Neck-4.,Neck,P.Z)*(1.-Ease(Cap-3.,Cap+1.,P.Z));
        Color& C=M.Colors[I];
        C=FMath::Lerp(C,Dye(0xffd594),float(Rub*(.13+.06*P.X)));
        C=Surface(C*float((1.+Grain)*(1.-.32*Wet)),1.f);
        C.G*=float(1.-.16*Wet);
        C.B*=float(1.-.23*Wet);
    }
    for(double H:{12.,13.,Cap-2.5,Cap-1.6})
        M.Rod({0,0,H},{0,0,H+.37},H<14?.92:1.13,H<14?.92:1.13,Dye(0x763f21),14);
}
}

void AWalker::BuildCooking()
{
    using namespace HearthCooking;
    auto* Root=Land->GetOwner();
    auto Mount=[&](Clay& M,FName Name){
        auto* Piece=M.Mount(Root,Lit,Land,false);
        Piece->SetVisibility(false);
        Parts.Add(Name,Piece);
    };
    Clay Spoon;
    Ladle(Spoon);
    Mount(Spoon,TEXT("CookSpoon"));
    for(int I=0;I<3;++I){
        Clay Wake,Splash;
        for(int J=0;J<8;++J){
            auto Arc=[](int K){return V(-.09*K*K,-.81*K,0);};
            Wake.Rod(Arc(J),Arc(J+1),.34-.04*J,.30-.04*J,Dye(I==0?0xf9c067:0xc97a30),7);
        }
        Splash.Egg(V::ZeroVector,{.48,.48,.67},Dye(0xd98d39));
        Splash.Egg({.14,.18,.45},{.23,.22,.17},Dye(0xffe9aa));
        Mount(Wake,FName(TEXT("SoupWake"),I));
        Mount(Splash,FName(TEXT("SoupDrop"),I));
    }
    auto* Vapor=VillageStreet::Woodsmoke(Root);
    if(Vapor)Vapor->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Color(.98f,.86f,.72f,.73f));
    for(int I=0;I<3;++I){
        Clay Handful,Foam;
        for(int J=0;J<PiecesPerRoot;++J){
            Clay Pieces;
            CutRoot(Pieces,I,J);
            Mount(Pieces,Slice(I,J));
        }
        CutRoot(Handful,I,1);
        Mount(Handful,Toss[I]);
        for(int J=0;J<3;++J){
            V At(1.77*J,J%2*1.86,0);
            double Size=1.-.23*J;
            Foam.Egg(At,{Size,Size,Size*.75},Dye(0xcb853f),10,5);
            Foam.Egg(At+V(.19,.26,.55)*Size,V(.27,.33,.23)*Size,Dye(0xffeabd),7,4);
        }
        Mount(Foam,Bubbles[I]);
        if(!Vapor)continue;
        auto* Wisp=NewObject<UProceduralMeshComponent>(Root);
        Wisp->SetupAttachment(Land);
        Wisp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Wisp->SetCanEverAffectNavigation(false);
        Wisp->SetCastShadow(false);
        Wisp->SetMaterial(0,Vapor);
        Wisp->CreateMeshSection(0,{{0,-3,0},{0,3,0},{0,-10,35},{0,10,35}},
            {0,2,1,1,2,3},{},{{0,0},{1,0},{0,1},{1,1}},{},{},false);
        Wisp->SetVisibility(false);
        Wisp->RegisterComponent();
        Parts.Add(Steam[I],Wisp);
    }
}

void AWalker::ShowCooking()
{
    using namespace HearthCooking;
    auto Piece=[&](FName Name){return Parts.FindChecked(Name).Get();};
    const auto& View=Eye->GetComponentTransform();
    const V Observer=View.GetLocation();
    const double Distance=V::Dist2D(Observer,SurfaceAt);
    const bool Near=Day.Inside&&Distance<395;
    const bool Cooking=Day.Cooking.Active()&&Near;
    const double Age=Farm::CookingAction::StrokeTime(Day.Cooking.Elapsed()),T=Day.Time;
    const V Back=(Observer-SurfaceAt).GetSafeNormal2D();
    const V Side=Back^V::UpVector;
    const Stirring Stroke(Age,Observer);
    const double Swirl=Cooking?Ease(1.045,1.24,Age)*(1.-Ease(1.95,2.19,Age)):0.;
    const V Contact=Stroke.AtBroth();
    auto* Spoon=Piece(TEXT("CookSpoon"));
    const bool Stir=Cooking&&Age>.71&&Age<2.39;
    Spoon->SetVisibility(Stir);

    // Release slices from a cupped left palm. Freeze the launch point
    // as the hand withdraws, then let gravity carry each piece down.
    const double StanceDistance=V::Dist2D(Position,SurfaceAt);
    const V Launch=SurfaceAt+Back*FMath::Max(14.,StanceDistance-60.)-Side*14.+V(0,0,33);
    const double Lift=Ease(0,.32,Age)*(1.-Ease(.41,.78,Age));
    const V Hand=FMath::Lerp(View.TransformPosition({36,-33,-40}),Launch,Lift);
    if(Cooking&&Age<.78){
        const FRotator Facing(-12.,(-Back).Rotation().Yaw+18.,-15.);
        V Palm=Hand-Facing.RotateVector({5,4,1});
        Poses[0]={Grip::Basket,View.InverseTransformPosition(Palm),View.InverseTransformRotation(Facing.Quaternion()).Rotator()};
    }
    for(int I=0;I<3;++I){
        const double F=FMath::Clamp((Age-.32-I*.043)/.35,0.,1.);
        const bool Adding=Cooking&&(Day.Cooking.Mask()&(1<<I));
        auto* Cut=Piece(Toss[I]);
        Cut->SetVisibility(Adding&&F<1.);
        const bool Floating=(Day.Plot.Recipe&(1<<I))&&(!Adding||F>=1||(Day.Cooking.Prior()&(1<<I)));
        if(Cut->IsVisible()){
            V Start=(F>0?Launch:Hand)+Side*((I-1)*4.8)+V(0,0,I%2*1.5);
            V End=SurfaceAt+Side*((I-1)*7.)+Back*3.;
            V At=FMath::Lerp(Start,End,F)+V(0,0,60.*F*(1.-F));
            Cut->SetRelativeLocationAndRotation(At,FRotator(18+F*184,I*73+F*82,14+121*F));
        }
        // Two currents. The faster inner one is pulled around by the bowl.
        // Displace individual cuts as the spoon passes and let them bob back.
        for(int J=0;J<PiecesPerRoot;++J){
            auto* Food=Piece(Slice(I,J));
            Food->SetVisibility(Floating);
            if(!Floating||!Near)continue;
            const bool Inner=J%3==0;
            const int Slot=Inner?I+J:I+3*(J-1-J/3);
            const double Roll=T*2.3+I*3.1+J*2.4;
            const double SwirlAngle=Day.Cooking.BrothTurn()*(Inner?1.12:.78);
            const double SliceAngle=SwirlAngle+Slot*UE_PI/(Inner?3.:6.)+.043*FMath::Sin(Roll*.51);
            const double Radius=(Inner?7.4:15.)+.74*FMath::Sin(Roll*.63);
            V At=SurfaceAt+V(Radius*FMath::Cos(SliceAngle),Radius*FMath::Sin(SliceAngle),0);
            const V Away=At-Contact;
            const double Push=Swirl*(1.-Ease(1.,8.,Away.Size2D()))*(1.-Ease(2.04,2.075,Age));
            At+=Away.GetSafeNormal2D()*(Push*FMath::Min(3.,16.-Radius));
            At.Z+=.33*FMath::Sin(Roll)-Push*1.05;
            const double Spin=FMath::RadiansToDegrees(SwirlAngle)+I*43.+J*139.+17.*FMath::Cos(Roll*.72);
            Food->SetRelativeLocationAndRotation(At,FRotator(11.*FMath::Sin(Roll)+Push*21.,Spin,13.*FMath::Cos(Roll)));
        }

        // A broken crest trails the submerged cup. Drops leave the actual
        // waterline at the entry, deep pull and lift sounds.
        auto* Wake=Piece(FName(TEXT("SoupWake"),I));
        Wake->SetVisibility(Swirl>.01);
        if(Wake->IsVisible()){
            const double Past=FMath::Clamp(Age-.053*I,1.045,2.04);
            const V At=Stirring(Past,Observer).AtBroth();
            const V Motion=Stirring(Past+.012,Observer).AtBroth()-Stirring(Past-.012,Observer).AtBroth();
            Wake->SetRelativeLocationAndRotation(At,FRotator(0,Motion.Rotation().Yaw-90.,0));
            Wake->SetRelativeScale3D(V(Swirl*(1.-.18*I)));
        }
        auto* Drop=Piece(FName(TEXT("SoupDrop"),I));
        const double LaunchTime=I==0?1.045:I==1?1.53:2.04;
        const double Flight=(Age-LaunchTime)/.19;
        Drop->SetVisibility(Cooking&&Flight>0.&&Flight<1.);
        if(Drop->IsVisible()){
            const Stirring Source(LaunchTime,Observer);
            Drop->SetRelativeLocation(Source.AtBroth()+Source.Tangent*((I==1?-1.:1.)*5.*Flight)
                +V(0,0,17.7*Flight*(1.-Flight)));
        }
        auto* Foam=Piece(Bubbles[I]);
        const double Phase=FMath::Frac(T*(.79+I*.11)+I*.32);
        double Size=Ease(.03,.66,Phase)*(1.-Ease(.66,.81,Phase));
        Foam->SetVisibility(Near&&Size>.01);
        if(Foam->IsVisible()){
            Foam->SetRelativeScale3D(V(Size));
            Foam->SetRelativeLocation(SurfaceAt+V(11.*I-12,7*FMath::Cos(T*.71+I*2.4),-.35));
        }
        if(auto* Found=Parts.Find(Steam[I])){
            auto* Wisp=Found->Get();
            Wisp->SetVisibility(Near);
            if(!Near)continue;
            double Wave=T*1.84+I*2.1;
            Wisp->SetRelativeLocationAndRotation(SurfaceAt+V(9.*I-9,3*FMath::Sin(Wave)+Swirl*(I-1)*3.,.3),
                FRotator(0,Back.Rotation().Yaw,13*FMath::Sin(Wave)+Swirl*7.));
            Wisp->SetRelativeScale3D({1.,.87+.22*FMath::Cos(Wave),.97+.22*FMath::Sin(Wave*.81)});
        }
    }
    if(!Stir)return;
    const FQuat Wood=FRotationMatrix::MakeFromZY(Stroke.Axis,Stroke.Tangent).ToQuat();
    Spoon->SetRelativeLocationAndRotation(Stroke.Cup,Wood);
    // Roll the hand over the shaft without rolling the carved cup. The
    // thumb stays toward the cap and the fingers pivot on the same wood.
    const FQuat Facing=Wood*FQuat(V::UpVector,FMath::DegreesToRadians(-51.-2.*Stroke.Load));
    const V Palm=Stroke.Cup+Stroke.Axis*StirHeight-Facing.RotateVector(StirAnchor);
    Poses[1]={Grip::Stir,View.InverseTransformPosition(Palm),View.InverseTransformRotation(Facing).Rotator(),1.,Stroke.Load};
}
