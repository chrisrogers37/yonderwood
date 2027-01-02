#include "Evening.h"
#include "Woodwork.h"
#include "FootingPath.h"
#include "YardWear.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
using namespace Farm;

namespace
{
const V Hinge(-411,-3053,0);
FRotator SwingAt(double Fraction){return FRotator(0,-98*Ease(0,1,Fraction),0);}

constexpr float LanternPower=710, StonePower=330;

void Doorstep(Clay& Stone,Clay& Wood,FRandomStream& G)
{
    // The two stone treads in Cottage end at 11 and 21 cm. Keep the
    // oak below the door leaf (22.5 cm), including its iron pins.
    YardWear::Sill(Wood,{-442,-2984,22.18},76,12);
    for(int I=0;I<2;++I){
        V Edge=I?V(-546.5,-2984,21):V(-581,-2984,11);
        const double Depth=I?93:33;
        // Three flagstones across each tread. The middle stone is
        // paler underfoot, with a broad bullnose at the worn edge.
        for(int J=-1;J<=1;++J){
            const double Offset=I?6:-8;
            const double A=J==-1?-142:Offset+J*102-51;
            const double B=J==1?142:Offset+J*102+51;
            const Color Tone=Surface(Dye(J==0?0x9d9482:J<0?0x777264:0x8c816f),.5f);
            V Prev[4];
            for(int K=0;K<=8;++K){
                double T=K/8.;
                V P=Edge+V(0,FMath::Lerp(A+.61,B-.61,T),0);
                const double Worn=J==0?FMath::Sin(T*UE_PI):0.;
                double Bevel=G.FRandRange(1.,2.3)+Worn*3;
                double Rise=G.FRandRange(.73,1.02)-Worn*.41;
                V Row[]={P+V(-.43,0,-G.FRandRange(1,3)),P+V(-.43,0,.08),
                         P+V(Bevel,0,Rise),P+V(Depth,0,.38)};
                for(int L=0;L<4;++L){
                    if(K && L<3){
                        float Gain=L==0?.68f:L==1?1.19f:1.f;
                        Stone.Quad(Prev[L],Prev[L+1],Row[L+1],Row[L],Surface(Tone*Gain,.5f));
                    }
                    Prev[L]=Row[L];
                }
            }
        }
    }
    YardWear::Chaff(Wood,G,{-521,-2901,21.67},12,17,14);
    YardWear::Chaff(Wood,G,{-572,-3056,11.58},3,12,8);
}

// Leave the garden and roof seed sequence alone when adding wear to the wood.
void WindowAge(Clay& Oak,Clay& Leaf,FRandomStream& Wear,double Y)
{
    for(double Side:{-1.,1.}){
        const double Edge=Y+Side*144;
        // Chips run with the grain below the hinge straps, exposing pale wood.
        for(int I=0;I<16;++I){
            double H=Wear.FRandRange(128,210);
            V A(-464.12,Edge-Side*Wear.FRandRange(1,43),H);
            Oak.Tri(A,A+V(0,Wear.FRandRange(.24,1.2),.5),A+V(0,.18,Wear.FRandRange(2,12)),
                    Surface(Dye(0xba925a,Wear.FRandRange(.52,.97)),.3f));
        }
        // A worn bronze pin caps each strap on the window side.
        for(double H:{143.,219.}){
            V Pin(-467,Y+Side*98,H);
            Oak.Rod(Pin-V(0,0,6),Pin+V(0,0,6),2,2,Surface(Dye(0x4a3930),.84f));
            Oak.Egg(Pin+V(0,0,6),{2.1,2.1,1.4},Surface(Dye(0xa37740),.84f));
        }
    }
    // A few trailers spill over the planter. Two folded faces catch different light.
    for(int I=0;I<5;++I){
        V A(-493,Y+Wear.FRandRange(-82,82),131);
        V B=A+V(-18,0,-2);
        Leaf.Rod(A-V(0,0,9),A,.8,.61,Dye(0x687035),5);
        Leaf.Rod(A,B,.61,.55,Dye(0x687035),5);
        int Count=Wear.RandRange(4,9);
        for(int J=0;J<Count;++J){
            A=B;
            B+=V(Wear.FRandRange(-1,1),Wear.FRandRange(-4,4),-Wear.FRandRange(4,7));
            Leaf.Rod(A,B,.58,.4,Dye(0x626535),5);
            const double S=J%2?-1:1;
            V Tip=B+V(-1,S*Wear.FRandRange(6,11),-Wear.FRandRange(4,9));
            V Mid=(B+Tip)*.5+V(-2,0,0),Across(0,2.7,S*3.5);
            Color Moss=Dye(I%2?0x74813d:0x567033,Wear.FRandRange(.74,1.2));
            Leaf.Tri(B,Mid+Across,Tip,Moss);
            Leaf.Tri(B,Tip,Mid-Across,Moss*.73f);
        }
    }
}

void LanternCase(Clay& Metal,Clay& Glass,V B,Clay* Shutter)
{
    const V Z(0,0,1);
    const auto Iron=Surface(Dye(0x392e27),.84f),Brass=Surface(Dye(0xc5914e),.84f);
    const auto Tarnish=Surface(Dye(0x506455),.84f),Bronze=Surface(Dye(0x81512b),.84f);
    auto Turn=[&](double Lo,double Hi,double R,double Top,Color Tint){
        Metal.Rod(B+Z*Lo,B+Z*Hi,R,Top,Tint,24);
    };
    // A turned reservoir and a double lip on the rain cap.
    Turn(-22,-19,2,5,Brass);
    Turn(-19,-15,6,14,Bronze);
    Turn(-16,-15,13,14,Tarnish);
    Turn(-15,-13,14,14,Brass);
    Turn(13,14.5,16,16,Brass);
    Turn(14.5,16,16,13,Tarnish);
    Turn(16,22,13,5,Bronze);
    Turn(22,26,5,5,Iron);
    Turn(26,27,6,5,Brass);
    for(int I=0;I<12;++I){
        V D=FRotator(0,30.*I,0).Vector();
        Metal.Rod(B+D*13+Z*16,B+D*5+Z*22,.46,.28,Brass,5);
        Metal.Egg(B+D*5+Z*24,{.54,.54,1.3},Bronze,6,4);
    }
    // Bail hung from a short hook below the iron arm.
    V P=B+Z*27;
    for(int I=1;I<=16;++I){
        double A=I*UE_PI/8;
        V Q=B+V(0,5.4*FMath::Sin(A),32.4-5.4*FMath::Cos(A));
        Metal.Rod(P,Q,.86,.86,Brass,7);
        P=Q;
    }
    Metal.Rod(B+Z*37,B+Z*43,1.28,1.28,Iron);
    Metal.Rod(B+V(-4,0,37),B+V(4,0,37),1.1,1.1,Iron);
    // The hot centre fades into honey-coloured edges on each glass pane.
    for(int I=0;I<8;++I){
        auto At=[&](double Offset){return FRotator(0,45*(I+Offset),0).Vector()*10.3;};
        V L=At(0),R=At(1);
        Metal.Rod(B+L-Z*13,B+L+Z*13,.82,.82,Iron);
        Metal.Rod(B+L-Z*13,B+L-Z*10,1.05,.91,Brass);
        V N=At(.5).GetSafeNormal();
        int Mid=Glass.Add(B+(L+R)*.5-Z*2,N,Dye(0xfff1ba));
        for(V D:{L,R})Glass.Add(B+D-Z*13,N,Dye(0xe57620));
        for(V D:{R,L})Glass.Add(B+D+Z*13,N,Dye(0xffb33c));
        for(int J=0;J<4;++J)Glass.Face(Mid,Mid+1+J,Mid+1+(J+1)%4);
    }
    if(!Shutter)return;
    // Two overlapping half cylinders run in the lips. Only the outer one moves.
    auto Shell=[&](Clay& M,V Center,double Radius,double Start){
        for(int I=0;I<24;++I){
            V A=Center+FRotator(0,Start+I*8,0).Vector()*Radius;
            V C=Center+FRotator(0,Start+I*8+8,0).Vector()*Radius;
            M.Quad(A-Z*13.3,C-Z*13.3,C+Z*13.3,A+Z*13.3,I%6?Tarnish:Bronze);
            for(double H:{-10.,10.})M.Rod(A+Z*H,C+Z*H,.42,.42,Brass,5);
            if(I%6==0)M.Rod(A-Z*13,A+Z*13,.48,.48,Brass,6);
        }
    };
    Shell(Metal,B,11.9,-96);
    Shell(*Shutter,V::ZeroVector,13.1,84);
    V Grip=FRotator(0,264,0).Vector();
    Shutter->Rod(Grip*13,Grip*17,1.7,1.2,Bronze);
    Shutter->Egg(Grip*17,{2,1.8,3.4},Brass);
    // A little gilt bee only comes round to the front when the hood closes.
    for(double S:{-1.,1.}){
        Shutter->Egg({-13,S*3.5,2},{.68,3.45,1.72},Brass,12,6,FRotator(0,0,-S*32));
        Shutter->Rod({-14,0,4},{-14,S*1.8,6},.22,.14,Brass,5);
    }
    Shutter->Egg({-13.6,0,-1},{1.2,2,4.2},Brass);
    Shutter->Egg({-13.6,0,3},{1.15,1.6,1.6},Iron);
    for(double H:{-2.5,0.})Shutter->Egg({-13.75,0,H},{1.23,2.06,.55},Iron);
}
}

void AWalker::ShowLantern()
{
    const double Open=Day.Home.Lamp;
    Parts[TEXT("GardenHood")]->SetRelativeRotation(FRotator(0,-180*Open,0));
    CastChecked<UPointLightComponent>(Parts[TEXT("GardenLight")].Get())->SetIntensity(LanternPower*Open);
    CastChecked<UPointLightComponent>(Parts[TEXT("StepLight")].Get())->SetIntensity(StonePower*Open);
}

double AWalker::DoorGap(Point P,double Open)const
{
    V Local=SwingAt(Open).UnrotateVector(V(P,0)-Hinge);
    return FMath::Sqrt(Sq(Local.X)+Sq(Local.Y-FMath::Clamp(Local.Y,0.,138.)));
}

bool AWalker::ClearsDoor(Point From,Point To,double Open)const
{
    // Keep the original endpoint and retreat test, then check the swept path.
    const double Gap=DoorGap(To,Open);
    if(Gap<31. && Gap<DoorGap(From,Open))return false;
    const V Tip=Hinge+SwingAt(Open).RotateVector(V(0,138,0));
    return FootingPath::ClearsSegment({From.X,From.Y},{To.X,To.Y},
                                      {Hinge.X,Hinge.Y},{Tip.X,Tip.Y},31.);
}

void AWalker::UpdateDoor(float Dt)
{
    auto& D=Day;
    double To=FMath::Clamp(D.DoorAngle+(D.DoorOpen?1.:-1.)*Dt*1.85,0.,1.);
    if(To!=D.DoorAngle && DoorGap(XY(Position),To)<30 && !D.DoorOpen)
        D.DoorOpen=true;
    else D.DoorAngle=To;
    Parts[TEXT("FrontDoor")]->SetWorldRotation(SwingAt(D.DoorAngle));
}

void AWalker::Doorway()
{
    Clay Leaf;
    Leaf.Joinery=true;
    auto Iron=Surface(Dye(0x423832),.84f),Brass=Surface(Dye(0xb68a49),.84f);
    FRandomStream G(Map.Seed+68);
    // Recessed backing keeps daylight out of the joints between planks.
    Leaf.Box({0,69,135},{5,138,225},Dye(0x412b1b));
    for(int I=0;I<9;++I){
        double Y=7.75+I*15.32;
        EasedBoard(Leaf,{0,Y,135},{0,0,112.5},{0,7.61,0},G.FRandRange(7.65,8.1),
                   Dye(0x795136,G.FRandRange(.78,1.22)));
    }
    for(double Z:{46.,218.}){
        Leaf.Box({6,69,Z},{6,136,12},Dye(0x55341f));
        Leaf.Box({-5,39,Z},{2,80,7},Iron);
        Leaf.Box({-6,79,Z},{2,11,11},Iron,FRotator(0,0,45));
        Leaf.Rod({-6,1,Z-10},{-6,1,Z+10},3.5,3.5,Iron);
        // Split tails of the hinge straps, drawn out and curled back by the smith.
        for(double S:{-1.,1.}){
            V From(-5,47,Z+S*2);
            Leaf.Rod(From,{-5,57,Z+S*9},2.3,1.65,Iron);
            From={-5,57,Z+S*9};
            for(int J=1;J<=14;++J){
                double A=J*UE_PI/8,R=7-.28*J;
                V To(-5,57+R*FMath::Sin(A),Z+S*(16-R*FMath::Cos(A)));
                Leaf.Rod(From,To,1.7-.06*(J-1),1.7-.06*J,Iron);
                From=To;
            }
            Leaf.Egg(From,{1.35,1.5,1.5},Brass,8,4);
        }
        for(int I=0;I<6;++I){
            Leaf.Egg({-6,8.+I*13,Z},{1.2,1.6,1.6},Brass,8,4);
            Leaf.Egg({9,8.+I*23,Z},{1.1,1.4,1.4},Iron,8,4);
        }
    }
    Clay Lever;
    Lever.Joinery=true;
    Leaf.Rod({6,8,52},{6,129,212},6,6,Dye(0x674222),5);
    for(double S:{-1.,1.}){
        Leaf.Box({4.*S,120,132},{3,10,25},Iron);
        for(double Z:{119.5,144.5}){
            Leaf.Box({4.5*S,120,Z},{2.2,7.2,7.2},Iron,FRotator(0,0,45));
            Leaf.Egg({5.6*S,120,Z},{.72,1.05,1.05},Brass,8,4);
        }
        Leaf.Rod({5*S,120,135},{7*S,120,135},4.8,4.1,Brass,16);
        // The raised collars are rubbed bright where fingers find the latch.
        auto Polished=Surface(Dye(0xd6a159),.84f);
        Leaf.Rod({7*S,120,135},{7.52*S,120,135},4.1,3.6,Polished,16);
        // Both handles share a spindle. Leave a full palm between the
        // polished collar and the wool tied just inside the finial.
        Lever.Rod({7*S,0,0},{15*S,0,0},3.1,2.4,Iron,12);
        Lever.Rod({15*S,1,0},{15*S,-19,0},2.,2.,Iron,16);
        for(double Y:{-4.,-2.8})Lever.Rod({15*S,Y,0},{15*S,Y+.7,0},2.21,2.21,Polished,16);
        Lever.Rod({15*S,-17,0},{15*S,-19,0},2.2,2.4,Brass,12);
        Lever.Egg({15*S,-20,0},{2.8,1.9,2.8},Brass,12,6);
        for(int J:{-1,1}){
            Color Wool=Surface(Dye(J<0?0xb82931:0x952032),.8f);
            V P(15*S,-16.5+J,0);
            auto Loop=[&](double A){return P+V(2.54*S*FMath::Cos(A),0,2.54*FMath::Sin(A));};
            for(int I=0;I<10;++I)Lever.Rod(Loop(I*UE_PI/5),Loop((I+1)*UE_PI/5),1.1,1.1,Wool,6);
            V Knot(16*S,-16.+J,-6),Tip(16*S,-15.+J*2,-20.+J*2);
            Lever.Rod(Loop(1.5*UE_PI),Knot,1.1,1.4,Wool);
            Lever.Egg(Knot,{2.1,2.2,2.4},Wool);
            Lever.Rod(Knot,Tip,1.35,1.,Wool);
            Lever.Rod(Tip,Tip-V(.4*S,-J,4),.75,1.55,Wool);
        }
    }
    auto* Door=Leaf.Mount(Land->GetOwner(),Grain,Land);
    Door->SetWorldLocation(Hinge);
    Parts.Add(TEXT("FrontDoor"),Door);
    auto* Latch=Lever.Mount(Land->GetOwner(),Grain,Door);
    Latch->SetRelativeLocation({0,120,135});
    Parts.Add(TEXT("DoorLatch"),Latch);
}

void AWalker::HomeDetails()
{
    Clay Masonry,Oak,Leaf,Glass;
    Oak.Joinery=true;
    FRandomStream G(Map.Seed+843);
    FRandomStream Wear(Map.Seed+844);
    auto Log=[&](){return Dye(0x644731,G.FRandRange(.74,1.18));};
    auto Dark=Dye(0x433026),Iron=Surface(Dye(0x3d3934),.84f),Copper=Surface(Dye(0xb57b40),.84f);
    auto Stone=[&](){return Dye(G.FRand()>.5?0x817667:0x948878,G.FRandRange(.73,1.22));};
    auto Blooms=[&](V P,V Along){
        for(int I=0;I<63;++I){
            V B=P+Along*G.FRandRange(-84,84)+G.VRand()*8;
            V T=B+G.VRand()*13+V(0,0,G.FRandRange(6,31));
            Leaf.Rod(B,T,.72,.38,Dye(0x465124),5);
            for(int J=0;J<5;++J)
                Leaf.Egg(B+(T-B)*(.19*J),{8,3.7,1.45},Dye(0x516633,G.FRandRange(.66,1.18)),6,4,
                    FRotator(G.FRandRange(-24,28),J*113+I*13,18));
            if(I%3==0){
                Color Petal=Dye(I%2?0xe5a740:I%5?0xae4655:0xf4ebcc);
                for(int J=0;J<5;++J)Leaf.Egg(T+FRotator(0,J*72,0).Vector()*3.,V(2.6,2.6,2.1),Petal,6,4);
                Leaf.Egg(T+V(0,0,1.6),V(1.85),Dye(0xffc353));
            }
        }
    };
    auto Ivy=[&](V From,V Along,int N){
        for(int I=0;I<N;++I)
        {
            V P=From+Along*(I*11.5);
            int L=G.RandRange(3,I%4?11:19);
            for(int J=0;J<L;++J)
            {
                V Tip=P+Along*G.FRandRange(-6,6)+V(0,0,-G.FRandRange(5,10));
                Leaf.Rod(P,Tip,1.2,.83,Dye(0x50492c),5);
                V Center=Tip+Along*(J%2?5:-5)+G.VRand()*2;
                Leaf.Egg(Center,{7,6,2.5},Dye(I%5?0x465f32:0x71813b,G.FRandRange(.65,1.19)),7,4,
                         FRotator(G.FRandRange(-63,-23),G.FRandRange(0,360),G.FRandRange(-45,45)));
                P=Tip;
            }
        }
    };
    for(double S:{-1.,1.}){
        double Y=-2984+S*259;
        // Rubble plinth around the house, interrupted at the front door.
        Rubble(Masonry,G,{-446,Y-176,-11},{0,1,0},{0,0,1},{-1,0,0},352,92,4);
        Rubble(Masonry,G,{-428,-2984.+S*445,-9},{1,0,0},{0,0,1},{0,S,0},S<0?324:699,89,4);
        Hew(Oak,G,{-452,Y-178,83},{-452,Y+179,83},29,15,Log());
        Hew(Oak,G,{-430,-2984+S*451,82},{S<0?-104.:274.,-2984+S*451,82},25,14,Log());
        Hew(Oak,G,{-449,Y+S*165,-4},{-449,Y+S*168,381},34,32,Log());
        Hew(Oak,G,{-450,-2984+S*82,21},{-450,-2984+S*82,273},23,27,Log());
        Hew(Oak,G,{-450,Y+S*164,246},{-450,Y+S*47,363},21,17,Log());
        Hew(Oak,G,{-452,Y-S*130,254},{-452,Y-S*30,365},20,15,Log());
        Hew(Oak,G,{-476,Y-189,351},{-476,Y+189,349},33,26,Log());
        Oak.Box({-456,Y,245},{34,231,13},Log());
        Oak.Box({-475,Y,111},{47,190,27},Log());
        for(int I=0;I<9;++I)
            EasedBoard(Oak,{-500,Y+I*21-84,113},{0,0,Wear.FRandRange(12.6,13.9)},{0,10.3,0},6,Log());
        EasedBoard(Oak,{-502,Y,126},{0,95.5,0},{0,0,2.5},9,Dark);
        for(int J:{-1,1}){
            Oak.Box({-467,Y+J*90.,179},{24,13,120},Log());
            Oak.Box({-504,Y+J*66.,114},{6,6,32},Iron);
            Oak.Rod({-458,Y+J*66.,85},{-496,Y+J*66.,100},4,4,Dark,6);
            for(double H:{104.,123.})Oak.Egg({-507,Y+J*66.,H},{1.1,1.6,1.6},Copper,7,4);
            Oak.Box({-453,Y+J*121.,181},{12,45,109},Dye(0x485943));
            for(double Z:{143.,219.})Oak.Box({-463,Y+J*121.,Z},{7,49,7},Dark);
        }
        Blooms({-476,Y,124},{0,1,0});
        Ivy({-471,Y-156,364},{0,1,0},G.RandRange(11,18));
        Ivy({-407,-2984+S*472,357},{1,0,0},16);
        // Tile eyebrow and pegged knee braces over the entry.
        Oak.Box({-519,-2984+S*79,308},{176,199,13},Log(),FRotator(0,0,S*29));
        Oak.Rod({-603,-2984,357},{-603,-2984+S*177,261},11,12,Log(),6);
        // A wall plate takes the canopy load. The knee widens at both joints.
        const double Knee=-2984+S*119;
        Oak.Box({-453,Knee,236},{24,19,99},Dark);
        auto Brace=Log();
        Oak.Rod({-461,Knee,195},{-491,Knee,238},12,8,Brace,7);
        Oak.Rod({-491,Knee,238},{-522,Knee,260},8,8,Brace,7);
        Oak.Rod({-522,Knee,260},{-575,Knee,278},8,12,Brace,7);
        Oak.Box({-525,-2984+S*125,276},{155,16,18},Log());
        Tiling(Oak,G,{-452,-2984.+S*10,361},{-1,0,0},{0,S*23,-12.6},9,8,19.);
        Hew(Oak,G,{-621,-2984+S*185,254},{-621,-2984-S*27,371},18,19,Log());
        Hew(Oak,G,{-600,-2984+S*101,280},{-602,-2984,309},12,10,Log());
        Hew(Oak,G,{-607,-2984+S*157,262},{-606,-2984,262},16,16,Log());
        for(int I=0;I<12;++I){
            double Y1=-2984+S*(6+I*12);
            double H=78-6.34*I;
            Oak.Box({-598,Y1,264+H*.5},{12,11.82,H},Log());
        }
        // Lead cames run diagonally across the panes.
        for(int I=-6;I<=6;++I)for(int D:{-1,1}){
            double Shift=I*21.;
            double A=FMath::Max(-81.,Shift-43.),B0=FMath::Min(81.,Shift+43.);
            if(A<B0)Oak.Rod({-449,Y+A,181.+(A-Shift)*1.22*D},{-449,Y+B0,181.+(B0-Shift)*1.22*D},.68,.68,Iron,5);
        }
        for(int D:{-1,1})for(int J=0;J<4;++J){
            double P=Y+D*(103.+J*11.6);
            EasedBoard(Oak,{-461,P,181},{0,0,Wear.FRandRange(54.6,56)},{0,5.65,0},6,
                       Dye(0x53604a,G.FRandRange(.72,1.13)));
            for(double Z:{140.,218.})Oak.Egg({-467,P,Z},V(1.4),Iron,7,4);
        }
        WindowAge(Oak,Leaf,Wear,Y);
        // Lantern and warm practical light at each side of the threshold.
        const V B=S>0?LanternSpot():V(-511,-3088,191);
        Oak.Rod(B+V(0,0,43),B+V(68,0,43),2,2,Iron);
        Oak.Rod(B+V(15,0,43),B+V(65,0,25),1.3,1.8,Iron);
        Clay Hood;
        LanternCase(Oak,Glass,B,S>0?&Hood:nullptr);
        auto Light=[&](V Where,float Radius,float Power){
            auto* L=NewObject<UPointLightComponent>(Land->GetOwner());
            L->SetupAttachment(Land);L->SetRelativeLocation(Where);L->SetAttenuationRadius(Radius);
            L->SetCastShadows(false);L->SetLightColor(Dye(0xffb665));L->SetIntensity(Power);
            L->RegisterComponent();
            return L;
        };
        auto* Lamp=Light(B,231,LanternPower);
        if(S>0){
            // Block the bracket behind the lamp. The walker's radius then reaches
            // the front of the glass without narrowing the diagonal garden walk.
            Map.Block(XY(B)+Point(39,0),58,4);
            auto* Sleeve=Hood.Mount(Land->GetOwner(),Grain,Land);
            Sleeve->SetRelativeLocation(B);
            Parts.Add(TEXT("GardenHood"),Sleeve);
            Parts.Add(TEXT("GardenLight"),Lamp);
            // Soft reflected light on the first stone, beyond the lamp's radius.
            Parts.Add(TEXT("StepLight"),Light(Valley::At({-628,-2978},89),178,StonePower));
            ShowLantern();
        }
        // Stop the north post at the lintel and the short braces at the sill,
        // outside the swing of both leaves. The south rafters meet the flue.
        double Side=-2984+S*458;
        const auto PostTint=Log();
        if(S>0)Oak.Rod({-82,Side,610},{-82,Side,540},12,13,PostTint,6);
        for(int J:{-1,1}){
            const V High=S>0?V(-82,Side,614):(J<0?V(-74,-3414,620):V(24,-3414,536));
            Oak.Rod({-82.+J*356,Side,353},High,15,15,Log(),6);
            const auto BraceTint=Log();
            if(S>0)Oak.Rod({-82.+J*146,Side,357},{-82.+J*56,Side-8,430},10,10,BraceTint,6);
        }
        // Skip the old fixed shutter boards without changing the garden seed.
        for(int J=0;J<7;++J)(void)Log();
        for(int I=0;I<12;++I){
            auto P=V(-411.+I*57,Side+S*52,40);
            if(S<0 && P.X> -150)P.Y-=540;
            Leaf.Egg(P,{44,47,G.FRandRange(33,69)},Dye(0x476131,G.FRandRange(.7,1.15)),9,5);
        }
        Blooms({-311,Side+S*58,77},{1,0,0});
    }
    // Leave the centre of the entry clear even at the apex of a jump
    // launched from the upper tread. Shorten only the hanging trim.
    constexpr double Tip=256.;
    constexpr double Apex=22.+Life::StandingEyeHeight+Footing::Launch*Footing::Launch/(2.*Footing::Gravity);
    static_assert(Tip>Apex+12., "Porch pendant obstructs the jumping player's view");
    Hew(Oak,G,{-621,-2984,Tip+13},{-621,-2984,382},18,16,Log());
    // Pegged bargeboards and a tapered pendant beneath the king post.
    for(double S:{-1.,1.}){
        for(double Y:{16.,147.,160.})
            Oak.Rod({-621,-2984+S*Y,356-Y*.55},{-633,-2984+S*Y,356-Y*.55},2.8,2.5,Dye(0x90633c));
    }
    Oak.Rod({-621,-2984,Tip+21},{-621,-2984,Tip+13},13,12,Dark,8);
    Oak.Rod({-621,-2984,Tip+13},{-621,-2984,Tip},10,3,Dye(0x785032),8);
    Oak.Box({-464,-2984,259},{37,207,19},Dark);
    // One continuous flue from the stepped hearth in Cottage.cpp (z=424)
    // to the original crown. Leave the outdoor stone courses on their seed.
    Masonry.Box({-25,-3385,622.5},{108,78,397},Surface(Dye(0x554640),.5f));
    Rubble(Masonry,G,{-79,-3425,545},{0,1,0},{0,0,1},{-1,0,0},84,278,14);
    for(double S:{-1.,1.})Rubble(Masonry,G,{-79,-3385+S*40,545},{1,0,0},{0,0,1},{0,S,0},108,278,14);
    FRandomStream Flue(Map.Seed+1977);
    Rubble(Masonry,Flue,{-79,-3425,424},{0,1,0},{0,0,1},{-1,0,0},84,121,6);
    for(double S:{-1.,1.})Rubble(Masonry,Flue,{-79,-3385+S*40,424},{1,0,0},{0,0,1},{0,S,0},108,121,6);
    Rubble(Masonry,Flue,{29,-3425,424},{0,1,0},{0,0,1},{1,0,0},84,399,20);
    Masonry.Box({-25,-3385,812},{124,98,14},Surface(Dye(0x67594c),.5f));
    const Color FlueRim=Surface(Dye(0x62574e),.5f);
    for(double S:{-1.,1.}){
        Masonry.Box({-25,-3385+46*S,827},{138,18,16},FlueRim);
        Masonry.Box({-25+60*S,-3385,827},{18,74,16},FlueRim);
    }
    for(int I=0;I<6;++I){
        V B=Valley::At({-628.-I*77,-2978.+I*11},1);
        Masonry.Egg(B,{G.FRandRange(32,44),G.FRandRange(36,59),5},Stone(),10,4,FRotator(0,G.FRandRange(-24,24),0));
    }
    // Individual sprigs soften the edges of the bushes against the plinth.
    for(double S:{-1.,1.})for(int I=0;I<600;++I){
        V A=V(-418,-2984+S*501,36)+G.VRand()*G.FRandRange(39,66);
        if(A.Z<4)continue;
        V Stem=G.VRand()*4+V(0,0,10);
        V Side=G.VRand()*3.5;
        for(int Sign:{-1,1}){
            V B=A+Stem+V(Sign*4,Sign*3,0);
            Color C=Dye(I%4?0x496335:0x738234,G.FRandRange(.77,1.32));C.A=.27;
            Leaf.Quad(A,(A+B)*.5+Side,B,(A+B)*.5-Side,C);
        }
    }
    Doorstep(Masonry,Oak,Wear);
    auto* Root=Land->GetOwner();
    Masonry.Mount(Root,Grain,Land);
    Oak.Mount(Root,Grain,Land);
    Leaf.Mount(Root,Wind,Land);
    Glass.Mount(Root,Glow,Land,false);
}
