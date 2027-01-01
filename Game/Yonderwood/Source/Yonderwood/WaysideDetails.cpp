#include "Evening.h"
#include "Woodwork.h"
#include "Glenoran.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace Wayside
{
const V Up(0,0,1);

// Fallen alder leaves. A raised fold catches light along the midrib.
void Leaf(Clay& M,V A,V Along,V Side,Color Face)
{
    const V B=A+Along,Mid=A+Along*.43,Crest=Mid+Up*(.12*Side.Size());
    M.Tri(A,Mid+Side,Crest,Face);
    M.Tri(Crest,Mid+Side,B,Face);
    M.Tri(A,Crest,Mid-Side,Face*.83f);
    M.Tri(Crest,B,Mid-Side,Face*.83f);
}

void Clump(Clay& M,FRandomStream& G,V Foot,double Height,uint32 Flowers)
{
    for(int I=0;I<11;++I){
        V Along=FRotator(0,I*137.5,0).Vector();
        double Length=G.FRandRange(.26,.68)*Height;
        Leaf(M,Foot,Along*Length+Up*(Length*G.FRandRange(.35,1.26)),
             (Along^Up)*(.185*Length),Dye(I%3?0x648030:0x384f23,G.FRandRange(.74,1.17)));
    }
    for(int I=0;I<3;++I){
        V Out=FRotator(0,120*I+G.FRandRange(-20,20),0).Vector();
        V Top=Foot+(Up*G.FRandRange(.69,1.15)+Out*.31)*Height;
        M.Rod(Foot,Top,.52,.35,Dye(0x748442),4);
        const V N=(Up+Out*1.3).GetSafeNormal(),U=Up^Out,W=N^U;
        double R=FMath::Clamp(.13*Height,2.,5.);
        for(int K=0;K<5;++K){
            double A=K*2.*UE_PI/5.;
            V Axis=U*FMath::Cos(A)+W*FMath::Sin(A);
            V Edge=(N^Axis)*(.37*R);
            V Tip=Top+Axis*R+N*(.28*R);
            M.Quad(Top,Tip-Axis*(.26*R)+Edge,Tip,Tip-Axis*(.26*R)-Edge,Dye(Flowers,G.FRandRange(.89,1.25)));
        }
        M.Egg(Top+N*(R*.17),V(.28*R),Dye(0xf7bb49),6,3);
    }
}

// A short potter's run of coiled earthenware jars outside the houses.
void Tub(Clay& Pots,Clay& Green,FRandomStream& G,V Base,double R,uint32 Bloom)
{
    // Roll the lip back into the soil. The smaller pots are dipped in ochre.
    const bool Small=R<20;
    const Color ClayRed=Dye(Small?0x984f35:0xb26643),Glaze=Dye(Small?0xb47835:0x315c56);
    const Color Slip=Dye(0xeac991);
    struct Course { double Radius,Height; Color Tint; };
    const Course Profile[]={
        {.66,-.09,ClayRed},{.72,.11,ClayRed*.53f},{.69,.16,ClayRed*.75f},
        {.91,.57,ClayRed},{.99,.85,ClayRed},{1,.89,Slip},{1,1.06,Glaze},
        {.98,1.11,Slip},{.91,1.26,ClayRed},{1,1.31,Glaze*.72f},
        {1.01,1.4,Glaze},{.95,1.45,Slip},{.87,1.43,Glaze},{.85,1.28,ClayRed*.6f}
    };
    constexpr int Sides=18;
    const double Phase=Base.X*.019;
    for(int I=0;I<Sides;++I){
        auto At=[&](int J,int K){
            const double A=2*UE_PI*J/Sides;
            const double H=Profile[K].Height+.017*FMath::Sin(3*A+Phase);
            return Base+V(FMath::Cos(A)*Profile[K].Radius,FMath::Sin(A)*Profile[K].Radius,H)*R;
        };
        const float Heat=1.f+.12f*FMath::Sin(float(2*UE_PI*I/Sides+Phase));
        constexpr int Last=UE_ARRAY_COUNT(Profile)-1;
        for(int K=1;K<=Last;++K)
            Pots.Quad(At(I,K-1),At(I+1,K-1),At(I+1,K),At(I,K),Surface(Profile[K].Tint*Heat,.8f));
        Pots.Tri(At(I,Last),At(I+1,Last),Base+Up*(R*1.42),Dye(0x3d3022));
    }
    for(int J=0;J<5;++J){
        V Off=FRotator(0,90*J,0).Vector()*(J==4?0.:R*.64);
        Clump(Green,G,Base+Off+Up*(R*1.24),R*(J==4?2.47:1.37),J==3?0xf4dabb:Bloom);
    }
}

// One cord from eave to eave. Seams follow the folds on both sides.
void MarketLine(AWalker& Walker,Clay& Work,FRandomStream& G)
{
    const V A(-12366,-56,-233),B(-12602,-1425,-229);
    const Color Cord=Dye(0x906139),Braid=Dye(0xf0cf8b);
    const V Across=(B-A).GetSafeNormal(),Normal=(Across^Up).GetSafeNormal();
    auto Line=[&](double T){return FMath::Lerp(A,B,T)-Up*(88*T*(1.-T));};
    for(V P:{A,B}){
        Work.Box(P,{12,17,16},Dye(0x573921));
        Work.Egg(P,{7,11,5},Dye(0x312825));
    }
    for(int I=0;I<36;++I)Work.Rod(Line(I/36.),Line((I+1)/36.),1.14,1.14,Cord,6);
    const uint32 Dyes[]={0x516953,0xa34d37,0xd8b780,0x455869,0xbc8238};
    for(int I=0;I<15;++I){
        const double T=(I+1)/16.,H=G.FRandRange(32,43),W=G.FRandRange(18,24);
        V Pin=Line(T);
        Clay Cloth;
        const Color DyeLot=Dye(Dyes[I%5],.89f+.09f*(I%3));
        const Color Faded=FMath::Lerp(DyeLot,Braid,.09f);
        auto At=[&](double U,double F){
            return Across*(W*U+F*2)-Up*(H*F)+Normal*(F*(9+2*FMath::Sin(5*U+F+I)));
        };
        for(int S=0;S<6;++S){
            double U=-1.+S/3.,J=U+1./3.;
            V L=At(U,.75),R=At(J,.75);
            Cloth.Quad(At(U,0),At(J,0),R,L,DyeLot);
            Cloth.Quad(L,R,At(J,1.-.25*FMath::Abs(J)),At(U,1.-.25*FMath::Abs(U)),Faded);
            for(double Side:{-1.,1.}){
                V Pad=Normal*(Side*.36);
                Cloth.Quad(At(U,.09)+Pad,At(J,.09)+Pad,At(J,.14)+Pad,At(U,.14)+Pad,Braid);
            }
        }
        for(double S:{-1.,1.}){
            Work.Rod(Pin+At(S*.83,0)-Up*4,Pin+At(S*.83,0)+Up*3,1.65,1.35,Cord);
            for(int K=0;K<5;++K){
                double F=.21+.09*K;
                V Mid=At(0,F)+Normal*(S*2.4);
                V Tip=At((K%2?-.24:.24),F+.10)+Normal*(S*2.4);
                Cloth.Rod(Mid,Tip,1.64,.25,Braid,5);
                Cloth.Rod(Mid,At(0,F+.11)+Normal*(S*2.4),.58,.58,Braid,4);
            }
        }
        // Local weave stays fixed to the panel as it swings about the pin.
        Cloth.Finish(.1f);
        auto* Panel=Cloth.Mount(Walker.Land->GetOwner(),Walker.Handwork,Walker.Land,true,true);
        Panel->SetRelativeLocation(Pin);
        Walker.MarketFlags.Add(Panel);
    }
}
}

void AWalker::WaysideDetails()
{
    using namespace Wayside;
    FRandomStream G(Map.Seed+1057);
    Clay VergeStone,Green,Pottery;
    auto* Root=Land->GetOwner();
    MarketLine(*this,Pottery,G);
    for(Point P:{Point(-12205,-101),Point(-13012,-106),Point(-13359,-1380),
                 Point(-14400,-202),Point(-13480,-1215),Point(-13135,558)}){
        V Foot=Valley::At(P);
        Tub(Pottery,Green,G,Foot,26,0xc25241);
        Tub(Pottery,Green,G,Foot+V(-41,20,0),17,0xac83bd);
        Map.Block(P+Point(-14,5),68,47);
    }
    // Leaf litter gathers against the outside of a rut. At the edges,
    // wood anemones give way to yellows as the trees thin toward town.
    auto Verge=[&](const TArray<Point>& Lane,bool Bank){
        for(int I=1;I<Lane.Num();++I){
            Point D=Lane[I]-Lane[I-1],U=D.GetSafeNormal(),N(-U.Y,U.X);
            for(double S:{-1.,1.}){
                for(double T=4;T<D.Size();T+=G.FRandRange(13,48)){
                    Point P=Lane[I-1]+U*T;
                    Point Track=P+N*(S*G.FRandRange(34,82));
                    V Start=Valley::At(Track,1.6);
                    for(int L=0;L<3;++L){
                        double A=G.FRandRange(-180,180);
                        V Along=FRotator(G.FRandRange(-8,22),A,0).Vector();
                        Leaf(VergeStone,Start,Along*G.FRandRange(6,13),(Up^Along)*G.FRandRange(1.6,4),
                             Dye(L==0?0xbd813c:L==1?0x846838:0xd2a14e,G.FRandRange(.58,1.04)));
                        Start+=Along*G.FRandRange(3,8);
                    }
                    if(G.FRand()>.24)continue;
                    Point VergeP=P+N*(S*G.FRandRange(118,210));
                    uint32 Bloom=Bank?0x9677bd:P.X<-10600?0xf0bc4b:0xfff1c3;
                    for(int K=-1;K<3;++K){
                        Point Q=VergeP+U*(K*19)+N*G.FRandRange(-13,13);
                        Clump(Green,G,Valley::At(Q,-3),G.FRandRange(21,47),K==0?0xe4d9d2:Bloom);
                    }
                }
            }
        }
    };
    Verge({{-6760,-717},{-7300,-610},{-8410,-620},{-9480,-240},
           {-10460,60},{-11320,-170},{-11940,-460}},false);
    Verge({{-13560,820},{-13760,1320},{-14060,1820},{-14060,2340},{-13810,2920}},true);
    // Short dry-stone returns frame the lane to the water, with the first
    // kingfisher kept clear. Leave a wide opening at each end.
    for(double S:{-1.,1.}){
        Point Along=Point(-.354,.935).GetSafeNormal(),Side(Along.Y,-Along.X);
        V U(Along,0),N(Side,0);
        Point Start=Point(-13605,973)+Side*(S*245);
        for(int K=0;K<6;++K){
            Point P=Start+Along*(K*81.);
            V Base=Valley::At(P,-10);
            double H=(K==0||K==5?54.:71.)+G.FRandRange(-5,4);
            VergeStone.Box(Base+Up*(H*.5),{82,31,H-4},Dye(0x64584a),U.Rotation());
            for(double J:{-1.,1.})
                Rubble(VergeStone,G,Base-U*40.5+N*(J*14),U,Up,J*N,81,H,4);
            for(int I=-1;I<=1;++I){
                V Crown=Base+Up*H+U*(27*I);
                VergeStone.Box(Crown,{26,42,G.FRandRange(12,19)},Dye(0x9c927b,G.FRandRange(.65,.97)),
                          FRotator(G.FRandRange(-7,7),U.Rotation().Yaw+G.FRandRange(-4,4),2));
                VergeStone.Egg(Crown+Up*7+N*G.FRandRange(-14,14),{11,13,5},Dye(0x727432),7,4);
            }
            Map.Block(P,59,82);
            Clump(Green,G,Valley::At(P-Side*(S*29)),G.FRandRange(43,66),0xddd9c8);
        }
    }
    // Long grass in the shelter of buildings, cropped short beside the verge.
    // Stay off the paving and leave the doorsteps and the cart tracks bare.
    FRandomStream Margin(Map.Seed+9003);
    for(int I=0;I<2900;++I){
        Point P(Margin.FRandRange(-14480,-11940),Margin.FRandRange(-1350,-66));
        if((P.X<-13200&&P.Y>-588)||Map.Path(P)<160||!Map.CanStand(P,8))continue;
        if(P.X>-13000&&P.Y>-400&&P.Y<-140)continue;
        double Patch=FMath::PerlinNoise2D(P*.009);
        if(Patch<-.09)continue;
        V Base=Valley::At(P,-1.4);
        double H=Margin.FRandRange(6,13)*(1.+Patch);
        if(I%29==0)Clump(Green,Margin,Base,H+8,I%2?0xf5ebce:0xc394d5);
        for(int K=0;K<5;++K){
            V D=FRotator(0,K*137.5+I*12,0).Vector();
            V A=Base+D*6;
            Color Shade=Dye(K%3?0x879745:0x677930,Margin.FRandRange(.69,1.1));
            V Tip=A+(Up+D*.48)*H;
            V Wide=Up^D;
            int J=Green.Add(A-Wide,Up,Surface(Shade*.46f,0));
            Green.Add(A+Wide,Up,Surface(Shade*.53f,0));
            Green.Add(Tip,Up,Surface(Shade,.4f));
            Green.Face(J,J+1,J+2);
        }
    }
    Pottery.Mount(Root,Grain,Land);
    VergeStone.Mount(Root,Lit,Land);
    Green.Mount(Root,Wind,Land,false);
}
