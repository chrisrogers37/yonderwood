#include "FarmWell.h"
#include "Evening.h"
#include "Clay.h"
#include "HarvestMotion.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Camera/CameraComponent.h"

using namespace Farm;
namespace
{
struct Variety
{
    const TCHAR* Name;
    uint32 Root, Leaf, Rib;
    double Breadth,Scallop;
};
const Variety& Seed(int Row)
{
    static const Variety Types[]={
        {TEXT("radishes"),0xc92f49,0x608639,0xbcc676,.36,.66},
        {TEXT("turnips"),0x995378,0x486f45,0xc8c677,.39,.93},
        {TEXT("golden beets"),0xde8c2d,0x426433,0xea9a43,.28,.95}
    };
    return Types[Row%UE_ARRAY_COUNT(Types)];
}

// Curved blades with folded edges. The center vein and tip bend with the
// blade while the stalk stays anchored below the crown.
void Leaf(Clay& M,V Base,FRandomStream& G,const Variety& Type,double Size,double Angle)
{
    const V Dir=FRotator(0,Angle,0).Vector(),Side(-Dir.Y,Dir.X,0);
    const double L=Size*G.FRandRange(.8,1.25), Rise=G.FRandRange(.55,1.32);
    const float Gain=G.FRandRange(.76,1.21);
    const double Bend=G.FRandRange(-.25,.25);
    int Prev=-1;
    for(int I=0;I<=7;++I){
        const double T=I/7., Mid=FMath::Sin(UE_PI*T);
        // Scalloped radish tops, broad turnip fans and narrow beet leaves.
        const double Fan=Type.Breadth*(I%2?Type.Scallop:1.);
        const double Width=L*(.017+Fan*Mid*Ease(.12,.53,T));
        const V Center=Base+L*(Dir*(.25*T+.63*T*T)+Side*(Bend*T*T)+V(0,0,T*Rise+.29*Mid));
        const V Normal=(V(0,0,.25+1.26*T)-Dir*(Rise+.29*UE_PI*FMath::Cos(UE_PI*T))).GetSafeNormal();
        const float Flex=.52f*T*T;
        const Color Green=Surface(Dye(Type.Leaf,Gain*float(.64+.64*T)),Flex);
        const double Rib=L*(.011-.010*T);
        int K=M.Add(Center-Side*Width+V(0,0,Width*(.13+.18*FMath::Sin(Angle+I))),Normal*.96+Side*.22,Green);
        M.Add(Center-Side*(Rib*1.7),Normal,Surface(Green*.79f,Flex));
        M.Add(Center-Side*Rib,Normal,Surface(Dye(Type.Rib,.77),Flex));
        M.Add(Center+Side*Rib,Normal,Surface(Dye(Type.Rib,.85),Flex));
        M.Add(Center+Side*(Rib*1.7),Normal,Surface(Green*.86f,Flex));
        M.Add(Center+Side*Width+V(0,0,Width*(.16-.13*FMath::Cos(Angle+I))),Normal*.96-Side*.22,Green);
        if(Prev>=0)for(int J=0;J<5;++J){
            M.Face(Prev+J,K+J,K+J+1);
            M.Face(Prev+J,K+J+1,Prev+J+1);
        }
        Prev=K;
    }
}
// Use the same shape in the row and the hand. The stem pivots at the
// crown and leaves room between the fan and the bulb for all four fingers.
void RipePlant(Clay& Bulb,Clay& Tops,int Row,V Center,V GripPoint,double Yaw)
{
    const auto& Type=Seed(Row);
    const double R=Harvest::Radius(Row);
    const int First=Bulb.Colors.Num();
    Bulb.Egg(Center,{R,R,R*1.08},Dye(Type.Root),14,9);
    for(int I=First;I<Bulb.Colors.Num();++I){
        const float Crown=Ease(-.43,.48,(Bulb.Points[I].Z-Center.Z)/R);
        Bulb.Colors[I]=Surface(FMath::Lerp(Dye(0xf1dbac),Bulb.Colors[I],Crown),0);
    }
    Bulb.Rod(Center-V(0,0,R),Center+V(1.,.4,-R-5.),1.,.1,Dye(0xe4c495));
    Tops.Rod(GripPoint-V(0,0,Harvest::Neck+1),GripPoint+V(0,0,6),
        StirRadius,StirRadius,Surface(Dye(Type.Leaf),0),12);
    FRandomStream G(653+Row%3);
    for(int J=0;J<8;++J){
        const double A=Yaw+J*137.51;
        const V End=GripPoint+FRotator(0,A,0).RotateVector({2.,0,8.});
        Tops.Rod(GripPoint+V(0,0,4),End,.48,.35,Surface(Dye(Type.Rib),0),6);
        Leaf(Tops,End,G,Type,15.,A);
    }
}

// Follow the slope of the plot so that soil, plants and walking agree.
double SoilHeight(Point P,int Row)
{
    double Across=(P.Y-Valley::Plant(Row,0).Y)/44.;
    return Valley::Height(P)+9.-6.*Sq(Across)+.9*FMath::Sin(P.X*.17+P.Y*.04)+.6*FMath::Sin(P.Y*.48);
}
// One continuous lattice. Adjacent sections sample identical points, normals
// and tints along their common edge, even where water wicks into the next bed.
void Soil(Clay& M,int Row,int Column,FRandomStream& G)
{
    constexpr int Length=11,Width=12;
    const Point Corner=Valley::Plant(Row,0)+Point(44,-44);
    for(int X=0;X<=Length;++X)for(int Y=0;Y<=Width;++Y){
        const int Step=Column*Length+X;
        const bool End=Step==0||Step==Length*Garden::Columns;
        const double Wick=End?0.:3.6*FMath::Sin(Y*1.37+Step*.28)+2.*FMath::Cos(Y*.67+Row);
        const Point P=Corner+Point(-8.*Step+Wick,88.*Y/Width);
        const double Z=SoilHeight(P,Row)-(End||Y==0||Y==Width?10.:0.);
        V N(SoilHeight(P-Point(2,0),Row)-SoilHeight(P+Point(2,0),Row),
            SoilHeight(P-Point(0,2),Row)-SoilHeight(P+Point(0,2),Row),4.);
        const float Tone=.98+.18*FMath::Sin(P.X*.53+P.Y*.8)+.12*FMath::Cos(P.Y*.14-P.X*.21);
        int K=M.Add(V(P,Z),N.GetSafeNormal(),Surface(Dye(0x92623e,Tone),.7f));
        if(X&&Y){
            M.Face(K-Width-2,K-Width-1,K);
            M.Face(K-Width-2,K,K-1);
        }
    }
    for(int J=0;J<30;++J){
        Point P=Valley::Plant(Row,Column)+Point(G.FRandRange(-35,35),G.FRandRange(-35,35));
        V B(P,SoilHeight(P,Row)-.35);
        if(J%5==0){
            M.Rod(B,B+V(5,G.FRandRange(-5,5),.9),.38,.19,Surface(Dye(0xc5a168),.7f),4);
        }else{
            const double R=G.FRandRange(1.,J%3?2.3:4.2);
            const Color Tint=Surface(Dye(0x825236,G.FRandRange(.55,1.53)),.7f);
            M.Egg(B,V(R,R*.74,.53*R+.5),Tint,6,3,FRotator(0,J*137.,0));
            if(J%3==0)M.Egg(B+V(R,R*.36,0),V(R*.55,R*.4,R*.46),Tint,5,3);
        }
    }
}

// Small volunteer grasses spilling over the timber, separate from edible tops.
void Tuft(Clay& M,V Base,FRandomStream& G)
{
    for(int I=0;I<7;++I){
        const V D=FRotator(0,G.FRandRange(0,360),0).Vector(),Side(-D.Y,D.X,0);
        const double H=G.FRandRange(5,14);
        const V Knee=Base+D*2.+V(0,0,.72*H);
        const Color Green=Dye(I%2?0x88923f:0x647f3c);
        int K=M.Add(Base-Side*.38,-D,Surface(Green*.46f,0));
        M.Add(Base+Side*.38,-D,Surface(Green*.46f,0));
        M.Add(Knee-Side*.62,V(0,0,1),Surface(Green,.1f));
        M.Add(Knee+Side*.62,V(0,0,1),Surface(Green,.1f));
        M.Add(Base+D*G.FRandRange(4,10)+V(0,0,H),V(0,0,1),Surface(Green*1.4f,.38f));
        M.Face(K,K+2,K+3); M.Face(K,K+3,K+1); M.Face(K+2,K+4,K+3);
    }
}

void PailStand(Clay& M,Color Oak,Color Iron)
{
    const V Top=Valley::At(WellRestSpot(),WellRestHeight);
    for(int S:{-1,1}){
        M.Box(Top+V(19*S,0,-9),{8,48,8},Oak);
        for(int T:{-1,1}){
            const V Peg=Top+V(19*S,19*T,0);
            M.Box(Peg-V(0,0,29),{8,8,34},Oak);
            M.Rod(Peg-V(0,0,1),Peg+V(0,0,.3),1.2,1.2,Iron);
        }
    }
    for(int I=-1;I<=1;++I)
        M.Box(Top+V(0,18*I,-2.5),{54,17.8,5},Dye(I?0xa36c40:0xb47c49));

    // A damp ring at the pail foot, edged by oak rubbed pale with use.
    const V Center=Top+V(0,0,.15);
    V A(1,0,0);
    for(int I=1;I<=32;++I){
        const V B=FRotator(0,I*11.25,0).Vector();
        M.Quad(Center+A*14,Center+A*17,Center+B*17,Center+B*14,Surface(Dye(0x583521),.1f));
        M.Quad(Center+A*17,Center+A*19,Center+B*19,Center+B*17,Surface(Dye(0xe0b77c),.1f));
        A=B;
    }
}

void DiggingFork(Clay& M)
{
    // Lean the ash shaft across the top rail, beside the first row marker.
    const V Foot=Valley::At({-725,-2546}),Up(.37,0,1),Side(0,1,0);
    const Color Iron=Surface(Dye(0x485256),.8f),Ash=Dye(0xae7846);
    const V Neck=Foot+Up*22,Grip=Foot+Up*93;
    M.Rod(Neck-Side*10,Neck+Side*10,1.5,1.5,Iron);
    for(double I:{-9.,-3.,3.,9.}){
        const V Tine=Neck+Side*I;
        M.Rod(Tine,Tine-Up*14,1.1,.82,Iron,6);
        M.Rod(Tine-Up*14,Foot+Side*I-V(3,0,1),.82,.16,Iron,6);
    }
    M.Rod(Neck,Grip,1.9,1.6,Ash,10);
    M.Rod(Neck,Neck+Up*12,2.8,2.1,Iron);
    for(int S:{-1,1})M.Rod(Grip,Grip+Up*12+Side*(S*7.),1.65,1.26,Iron);
    M.Rod(Grip+Up*12-Side*8,Grip+Up*12+Side*8,2.,2.,Ash,10);
    for(int I=0;I<6;++I)M.Rod(Grip-Up*(I+.9),Grip-Up*I,1.84,1.9,Surface(Dye(0x98412b),.8f));
}

}

FVector Farm::Harvest::Center(int Row,int Index)
{
    FRandomStream G(238+Index+Row*2*Garden::Columns);
    const int Side=Index%2?1:-1;
    const Point P=Valley::Plant(Row,Index/2)+Point(20*Side+G.FRandRange(-7,7),13*Side+G.FRandRange(-6,6));
    return V(P,SoilHeight(P,Row)+Radius(Row)*.48-.6);
}

void AWalker::PlantGarden()
{
    auto* Root=Land->GetOwner();
    Clay Stakes,Grass;
    Stakes.Joinery=true;
    // Dry-stacked fieldstone and an oak windlass just beyond the gate.
    const V WellBase=Valley::At(CropWell());
    Map.Block(CropWell(),148,148);
    const Color Oak=Dye(0x69452e),Iron=Dye(0x393632),Cord=Dye(0xaa885c);
    FRandomStream Wear(371);
    for(int Course=0;Course<5;++Course){
        for(int I=0;I<16;++I){
            double A=(I+.5*(Course%2))*22.5+Wear.FRandRange(-1,1);
            FRotator Turn(0,A,Wear.FRandRange(-3,3));
            V C=WellBase+Turn.RotateVector({57,0,0})+V(0,0,6+17*Course);
            Stakes.Box(C,{Course==4?32.:27.,23.,Wear.FRandRange(17,20)},
                Surface(Dye(I%3?0x827967:0x706d61,Wear.FRandRange(.69,1.19)),.55f),Turn);
        }
    }
    Stakes.Rod(WellBase+V(0,0,7),WellBase+V(0,0,18),49,49,Dye(0x243331),24);
    for(int Side:{-1,1}){
        Stakes.Box(WellBase+V(61*Side,0,126),{13,15,101},Oak);
        Stakes.Box(WellBase+V(61*Side,0,164),{14,16,5},Iron);
    }
    const V Axle=WellBase+V(0,0,150);
    Stakes.Rod(Axle-V(76,0,0),Axle+V(80,0,0),7,7,Oak,12);
    Stakes.Box(Axle+V(81,0,-12),{5,6,32},Iron);
    Stakes.Rod(Axle+V(81,0,-25),Axle+V(98,0,-25),3,3,Oak);
    for(int I=-5;I<=5;++I)
        Stakes.Rod(Axle+V(2*I,0,0),Axle+V(2*I+1.8,0,0),8,8,Cord,14);
    Stakes.Rod(Axle+V(0,7,0),WellBase+V(0,7,96),1,1,Cord);
    const V Pail=WellBase+V(0,7,57);
    Stakes.Rod(Pail,Pail+V(0,0,25),12,15,Oak,14);
    Stakes.Rod(Pail+V(0,0,25),Pail+V(0,0,25.4),13,13,Dye(0x302720),14);
    for(int Ht:{4,21})
        Stakes.Rod(Pail+V(0,0,Ht),Pail+V(0,0,Ht+2),13+Ht*.12,13+Ht*.12,Iron,14);
    for(int Side:{-1,1})
        Stakes.Rod(Pail+V(15*Side,0,22),Pail+V(0,0,39),1,1,Iron);
    Map.Block(WellRestSpot(),54,54);
    PailStand(Stakes,Oak,Iron);
    FGardenMeshes Meshes;
    Meshes.Prepare();
    FRandomStream G(Map.Seed+828);
    for(int Row=0;Row<Garden::Rows;++Row){
        Clay Young;
        UProceduralMeshComponent* Roots=nullptr;
        UProceduralMeshComponent* Bed=nullptr;
        for(int I=0;I<Garden::Columns;++I){
            Clay Dirt;
            Soil(Dirt,Row,I,G);
            // Paired sections share one component per row. Only the visible
            // half is drawn, with no mesh uploads while pouring.
            auto Section=[&](int Index){
                if(!Bed){
                    Bed=Dirt.Mount(Root,Grain,Land,false);
                }else{
                    Bed->SetMaterial(Index,Grain);
                    Bed->CreateMeshSection_LinearColor(Index,Dirt.Points,Dirt.Indices,Dirt.Normals,{},Dirt.Colors,{},false,false);
                }
            };
            Section(2*I);
            for(auto& C:Dirt.Colors){C.R*=.23f; C.G*=.27f; C.B*=.36f;}
            Section(2*I+1);
            Bed->SetMeshSectionVisible(2*I+1,false);
            if(G.FRand()<.67){
                const Point P=Valley::Plant(Row,I)+Point(G.FRandRange(-34,34),I%2?34.:-34.);
                Tuft(Grass,V(P,SoilHeight(P,Row)-1.5),G);
            }
        }
        for(int I=0;I<2*Garden::Columns;++I){
            const V Center=Harvest::Center(Row,I);
            const V Base=Center-V(0,0,.48*Harvest::Radius(Row));
            const double Scale=G.FRandRange(.84,1.14),A=G.FRandRange(0,360);
            for(int J=0;J<5;++J)Leaf(Young,Base,G,Seed(Row),Scale*15.,A+J*137.51);

            Clay Full;
            RipePlant(Full,Full,Row,Center,Center+V(0,0,Harvest::Radius(Row)+Harvest::Neck),Harvest::Yaw(I));
            if(!Roots)Roots=Full.Mount(Root,Wind,Land);
            else{
                Roots->SetMaterial(I,Wind);
                Roots->CreateMeshSection_LinearColor(I,Full.Points,Full.Indices,Full.Normals,{},Full.Colors,{},false,false);
            }
        }
        auto& Bound=Meshes.Rows[Row];
        Bound.Soil=Bed;
        Bound.Sprouts=Young.Mount(Root,Wind,Land);
        Bound.Roots=Roots;
        V End=Valley::At(Valley::Plant(Row,0)+Point(35,-17));
        Stakes.Rod(End,End+V(3,0,45),2.3,1.7,Dye(0x896341),6);
        Stakes.Box(End+V(2,0,35),{3,20,14},Dye(0xaf8650),FRotator(5,0,-6));
        // A painted root on a weathered marker, visible from the lake path.
        for(int Face:{-1,1}){
            V Badge=End+V(2+1.9*Face,0,35);
            Stakes.Egg(Badge,{1,4.4,4.2},Surface(Dye(Seed(Row).Root),.8f),10,6);
            for(int S:{-1,1})Stakes.Egg(Badge+V(0,S*2.,4.5),{1,1.7,3},Surface(Dye(0x415728),.8f),7,4,FRotator(0,0,S*38));
        }
        for(int EndSide:{-1,1}){
            V Previous;
            for(int I=0;I<=Garden::Columns;++I){
                V B=Valley::At(Valley::Plant(Row,I)+Point(44,EndSide*41),4);
                if(I>0)Stakes.Rod(Previous,B,3.6,3.2,Dye(0x825736,G.FRandRange(.82,1.12)),7);
                if(I%2==0)Stakes.Rod(B-V(0,0,9),B+V(0,0,9),2.7,2.5,Dye(0x795336),6);
                Previous=B;
            }
        }
    }
    DiggingFork(Stakes);
    Stakes.Mount(Root,Grain,Land);
    Grass.Mount(Root,Wind,Land);

    // Reuse the loose pieces on every pull, including after restart.
    for(int Type=0;Type<UE_ARRAY_COUNT(Meshes.Crops);++Type){
        Clay Bulb,Tops;
        RipePlant(Bulb,Tops,Type,V::ZeroVector,V::ZeroVector,0.);
        Meshes.Crops[Type].Bulb=Bulb.Mount(Root,Lit,Land,false);
        Meshes.Crops[Type].Stem=Tops.Mount(Root,Lit,Land,false);
    }
    for(int I=0;I<UE_ARRAY_COUNT(Meshes.Crumbs);++I){
        Clay Clod;
        const double R=.45+.32*(I%3);
        Clod.Egg(V::ZeroVector,{R,.76*R,.84*R},Dye(I%2?0x583823:0x805030),6,4);
        Meshes.Crumbs[I]=Clod.Mount(Root,Lit,Land,false);
    }

    Clay Trug;
    // Willow ribs, a looped rim and a cloth beneath the picked roots.
    auto Rim=[](double A,double Z){return V((10+Z*.37)*FMath::Cos(A),(8+Z*.25)*FMath::Sin(A),Z);};
    for(int I=0;I<36;++I){
        double A=I*UE_PI/18.,B=(I+1)*UE_PI/18.;
        if(I%2==0)Trug.Rod(Rim(A,-6),Rim(A,4),.52,.41,Dye(0xad793d),5);
        Trug.Quad(Rim(A,-6),Rim(B,-6),Rim(B,4),Rim(A,4),Dye(0x82502c));
        for(int J=-5;J<=4;++J)Trug.Rod(Rim(A,J),Rim(B,J),.56,.61,Dye(J==4?0xe4c488:0xc39257,G.FRandRange(.78,1.14)),5);
    }
    Trug.Egg({0,0,2},{10,7,3},Dye(0xdac79f));
    auto* Basket=Trug.Mount(Root,Lit,Eye);
    Meshes.Basket=Basket;
    for(int Type=0;Type<UE_ARRAY_COUNT(Meshes.Crops);++Type){
        Clay Roots;
        for(int I=0;I<5;++I){
            V Center(-6.+3*I,I%2?3.:-3.,5.+.45*(I%3));
            const Color Skin=Dye(Seed(Type).Root,G.FRandRange(.86,1.12));
            const V Axis=V(.36,.14*(I-2),1.).GetSafeNormal();
            const FRotator Lean=FRotator(-19.,I*21.-30.,0);
            const double Width=Type==0?2.6:3.24;
            Roots.Egg(Center,{Width,Width,Type==2?3.86:2.92},Skin,14,9,Lean);
            if(Type==1)Roots.Egg(Center-Axis*1.32,{3.17,3.17,2.84},Dye(0xf2e6c7),14,8,Lean);
            if(Type==2)for(int Ring=0;Ring<2;++Ring)
                Roots.Egg(Center+Axis*(1.24*Ring),{3.31-.14*Ring,3.31-.14*Ring,.24},Dye(0xecaa4f),14,5,Lean);
            for(int N=0;N<4;++N){
                const double LeafAngle=90.*N+I*33.;
                const V Stem=Center+Axis*2.;
                const V Tip=Stem+FRotator(0,LeafAngle,0).RotateVector(V(1.3,0,2.+.4*N));
                Roots.Rod(Stem,Tip,.24,.13,Dye(Seed(Type).Rib),6);
                Leaf(Roots,Tip,G,Seed(Type),Type==0?5.3:6.8,LeafAngle);
            }
        }
        Meshes.Crops[Type].Picked=Roots.Mount(Root,Lit,Basket);
    }
    BindGarden(MoveTemp(Meshes));
}

void AWalker::BindGarden(FGardenMeshes&& Meshes)
{
    checkf(Meshes.IsComplete(),TEXT("Incomplete garden mesh bindings"));
    // Restore against the previous meshes, even if the pull continues on
    // the same section. New beds need their first soil and crop update.
    RootSelection.Restore([this](int Row,int Section,bool Visible){
        auto* Roots=GardenView.Rows[Row].Roots.Get();
        if(IsValid(Roots))Roots->SetMeshSectionVisible(Section,Visible);
    });
    GardenView=MoveTemp(Meshes);
    GardenReady=false;
    SelectHarvestStem(HarvestTypeIndex);
}

void AWalker::SelectHarvestStem(int Type)
{
    HarvestTypeIndex=Type;
    // Rehearsal measures grip against this same stem throughout the pull.
    Parts.Add(TEXT("HarvestStem"),GardenView.Crops[Type].Stem.Get());
}

void AWalker::ShowBasket(bool Visible,double Bob)
{
    auto* Trug=GardenView.Basket.Get();
    Trug->SetVisibility(Visible);
    Trug->SetRelativeLocation({58,-19,-14.+Bob});
    for(int Type=0;Type<UE_ARRAY_COUNT(GardenView.Crops);++Type)
        GardenView.Crops[Type].Picked->SetVisibility(Visible&&Day.InspectedCrop()==Type);
}
void AWalker::ShowGarden()
{
    // Day can reset without rebuilding the garden. Finish any old pull
    // before skipping unchanged beds, including on the first frame back.
    RootSelection.Update(Day.Plot,Day.Gesture,[this](int Row,int Section,bool Visible){
        GardenView.Rows[Row].Roots->SetMeshSectionVisible(Section,Visible);
    });
    for(int I=0;I<Garden::Rows;++I){
        const Crop C=Day.Plot.Beds[I];
        const int Wet=Day.Plot.WetCount(I);
        if(GardenReady&&Displayed[I]==C&&DisplayedWet[I]==Wet)continue;
        const auto& Row=GardenView.Rows[I];
        auto* Bed=Row.Soil.Get();
        for(int J=0;J<Garden::Columns;++J){
            if(GardenReady&&(J<DisplayedWet[I])==(J<Wet))continue;
            Bed->SetMeshSectionVisible(2*J,J>=Wet);
            Bed->SetMeshSectionVisible(2*J+1,J<Wet);
        }
        Displayed[I]=C;
        DisplayedWet[I]=Wet;
        Row.Sprouts->SetVisibility(C==Crop::Dry||C==Crop::Wet);
        Row.Roots->SetVisibility(C==Crop::Ripe);
    }
    GardenReady=true;
}

FString AWalker::GardenPrompt()const
{
    const auto& D=Day;
    if(D.Row<0)return {};
    const TCHAR* Verb=TEXT("Check");
    switch(D.Plot.Beds[D.Row]){
    case Crop::Dry:
        if(D.PourRow==D.Row)Verb=TEXT("Watering");
        else if(D.Plot.WaterLeft())Verb=D.Plot.WetCount(D.Row)?TEXT("Finish watering"):TEXT("Water");
        break;
    case Crop::Wet: Verb=TEXT("Check watered");break;
    case Crop::Bare: Verb=TEXT("Sow");break;
    case Crop::Ripe: Verb=TEXT("Harvest");break;
    }
    return FString::Printf(TEXT("%s %s"),Verb,Seed(D.Row).Name);
}

void AWalker::AdvanceGardenPour(double Dt)
{
    auto& D=Day;
    const int Row=D.PourRow;
    if(Row<0)return;
    auto Stop=[&](){D.Pour=0; D.PourRow=-1;};
    if(D.Moving||D.Jump>0||D.Inside){
        Stop();
        if(D.Plot.Beds[Row]==Crop::Dry){
            D.Hint=D.Plot.WetCount(Row)?TEXT("I can finish the row later."):TEXT("");
            D.HintTime=D.Hint.IsEmpty()?0.:1.7;
        }
        return;
    }
    D.Pour=FMath::Max(0.,D.Pour-Dt);
    if(D.Pour>.96)return;

    // Apply every crossed section once, including when a frame spans several.
    D.PourColumn=FMath::FloorToInt(D.PourPosition());
    while(D.Plot.WetCount(Row)<=D.PourColumn){
        if(!D.Plot.WetNext(Row)){Stop();return;}
        if(D.Plot.Beds[Row]==Crop::Wet){
            D.Hint=D.Plot.WaterLeft()?TEXT("That row will be ready in the morning."):
                                      TEXT("The row is watered. The can is empty.");
            D.HintTime=2.1;
        }else if(!D.Plot.WaterLeft()){
            D.Hint=TEXT("I can refill at the garden well or the lake.");
            D.HintTime=2.5;
            Stop();
            return;
        }
    }
    if(!D.Pour)Stop();
}

void AWalker::TendRow()
{
    auto& D=Day;
    if(D.Row<0||D.Gesture.Busy())return;
    if(D.Plot.Beds[D.Row]==Crop::Ripe){
        D.Gesture.Start(Handling::Harvest,D.Row);
        D.HandTarget=D.Target;
        SelectHarvestStem(D.Row%UE_ARRAY_COUNT(GardenView.Crops));
        const int First=2*FMath::Clamp(FMath::RoundToInt((Valley::Plant(D.Row,0).X-D.Target.X)/88.),0,Garden::Columns-1);
        const V A=Harvest::Center(D.Row,First),B=Harvest::Center(D.Row,First+1);
        D.Gesture.Destination=First+int(V::DistSquared(B,Position)<V::DistSquared(A,Position));
        D.Inspect=D.Touch=D.HintTime=0;
        D.Hint.Reset();
        return;
    }
    ++D.Plants;
    D.TouchPoint=D.Target;
    D.Touch=.85;
    D.HintTime=2.65;
    D.Inspect=0;
    if(D.Plot.Beds[D.Row]==Crop::Dry&&D.Plot.WaterLeft()){
        D.Touch=0;
        D.PourRow=D.Row;
        D.PourStart=D.PourColumn=D.Plot.WetCount(D.Row);
        D.Pour=1.2;
        D.HintTime=0;
        D.Hint.Reset();
        return;
    }
    switch(D.Plot.Use(D.Row)){
    case Tending::NeedsWater:
        D.Hint=TEXT("Dry soil. I can fill the can at the well by the garden gate.");
        break;
    case Tending::AlreadyWet:
        D.Hint=TEXT("Still damp. I'll check again in the morning.");
        break;
    case Tending::Watered:
        // Dry beds with water always take the timed path above.
        break;
    case Tending::Picked:
        // Ripe rows take the timed path above.
        break;
    case Tending::Sown:
        D.Hint=TEXT("Seeds tucked in. All they need is water.");
        break;
    }
}

void AWalker::FinishHarvest(int Row)
{
    if(Day.Plot.Beds[Row]!=Crop::Ripe)return;
    Day.Plot.Use(Row);
    ++Day.Plants;
    Day.Hint=FString::Printf(TEXT("Fresh %s for the soup. I can sow this row again."),Seed(Row).Name);
    Day.HintTime=2.65;
    Day.Inspect=3.5;
}
