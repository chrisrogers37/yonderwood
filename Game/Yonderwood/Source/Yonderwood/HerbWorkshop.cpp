#include "Evening.h"
#include "Woodwork.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace Farm
{
// The kitchen and shed share the same cuts and knots. Front points into
// the room, so the loose ends show on whichever wall carries the rail.
void StoredHerbs(Clay& M,V Hook,V Front,int Bundle,double Scale)
{
    FRandomStream G(9381+Bundle*173);
    const V Z(0,0,Scale),Side=Z^Front;
    const V Tie=Hook-Z*G.FRandRange(10.,15.);
    const Color Flax=Dye(0xe0ba80);
    const int Kind=Bundle%4;
    const uint32 Leaves[]={0x839370,0x79936e,0x939951,0x597c64};
    for(int J=0;J<11;++J){
        const double Angle=2.4*J+Bundle+G.FRandRange(-.24,.24);
        const V Out(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const double Fan=FMath::Sqrt(J+1.)*G.FRandRange(2.,3.1);
        const V Neck=Tie+Out*(.14*Fan*Scale);
        const V End=Neck+Z*G.FRandRange(3.,7.)-Out*(Scale*.66);
        const V Tip=Tie+Out*(Fan*Scale)-Z*(G.FRandRange(26.,37.)-.44*Fan);
        const V Joint=FMath::Lerp(Neck,Tip,.52)+Out*G.FRandRange(-1.,1.);
        const V Axis=(Tip-Joint).GetSafeNormal();
        const Color Stem=Dye(J%3?0xa2975a:0xbab075,G.FRandRange(.81,1.17));
        M.Rod(End,Neck,.34*Scale,.29*Scale,Stem,5);
        M.Rod(Neck,Joint,.29*Scale,.21*Scale,Stem,5);
        M.Rod(Joint,Tip,.21*Scale,.11*Scale,Stem,4);

        // Paired leaves curl down the stalk, with an offset midrib.
        const int Pairs=Kind==3?6:Kind==1?4:2;
        for(int K=0;K<Pairs;++K){
            const V Base=K<2?FMath::Lerp(Neck,Joint,.37+.35*K)
                            :FMath::Lerp(Joint,Tip,.16+.25*(K-2));
            const V Ray=FRotator(0,K*68.,0).RotateVector(Out);
            const V Edge=(Z^Ray)*(Kind==1?1.56:Kind==3?.47:.82);
            for(int S:{-1,1}){
                const V Mid=Base+Ray*(S*Scale*2.6)-Z*2.5;
                const V Ridge=Mid+Ray*(S*Scale*.58)+Z*.44;
                const V Point=Mid+Ray*(S*Scale*1.3)-Z*G.FRandRange(2.9,5.1);
                const Color Green=Dye(Leaves[Kind],G.FRandRange(.78,1.24));
                M.Quad(Base,Mid-Edge,Point,Ridge,Green);
                M.Quad(Base,Ridge,Point,Mid+Edge,Green*.76f);
            }
        }
        if(Kind==0){
            // Separate whorls of violet buds, closing up towards the tip.
            for(int K=0;K<5;++K){
                const V Node=Tip-Axis*(Scale*K*(1.45+.21*K));
                const V Ray=FRotator(0,K*111.,0).RotateVector(Out);
                for(int S:{-1,1}){
                    const V Bud=(Axis+Ray*(S*.6)).GetSafeNormal();
                    M.Egg(Node+Bud*(.76*Scale),V(1.21,.77,.66)*Scale,
                          Dye((J+S+K)%4?0x9979b4:0xc099d5),5,3,Bud.Rotation());
                }
            }
        }else if(Kind==2){
            // Little ochre flower heads on forked stems.
            for(int K=0;K<3;++K){
                const V Ray=FRotator(0,K*120.,0).RotateVector(Out);
                const V Head=Tip+Ray*(1.14*Scale)-Z*(1.85+.45*K);
                M.Rod(Tip,Head,.14*Scale,.1*Scale,Stem,4);
                M.Egg(Head,V(1.13,1.13,.88)*Scale,Dye(K?0xdaa246:0xe8bf66),6,3);
            }
        }
    }
    // A loop around the peg, three overlapping turns and two cut tails.
    for(int S:{-1,1})M.Rod(Hook+Side*(S*.72),Tie+Side*(S*1.6),.32*Scale,.29*Scale,Flax,5);
    V Last=Tie+Front*(Scale*1.72)-Z*.76;
    for(int K=1;K<=36;++K){
        const double A=K*UE_PI/6.;
        V Next=Tie+(Front*(Scale*FMath::Cos(A))+Side*FMath::Sin(A))*1.72+Z*(K*.046-.76);
        M.Rod(Last,Next,.36*Scale,.36*Scale,K%5?Flax:Dye(0xbd8d50),5);
        Last=Next;
    }
    const V Knot=Tie+Front*(Scale*1.85);
    M.Egg(Knot,V(.95,1.02,.84)*Scale,Flax,7,4);
    for(int S:{-1,1}){
        const V Bend=Knot+Front*Scale+Side*(S*2.2)-Z*1.3;
        M.Rod(Knot,Bend,.32*Scale,.27*Scale,Flax,5);
        M.Rod(Bend,Bend+Side*(S*.8)-Z*G.FRandRange(2.,5.),.27*Scale,.18*Scale,Flax,5);
    }
}

// Six centimetres high. Follow the cloth around the rolled front edge,
// into the crease between layers and all the way back under the fold.
void FoldedLinen(Clay& M,V Bottom,Color Linen,Color Stripe)
{
    const V Profile[]={{-12,0,0},{12,0,0},{13,0,1.2},{12,0,2.6},{9,0,2.9},
                       {12,0,3.3},{12.5,0,5.1},{11.6,0,6},{-12,0,6},
                       {-14,0,5.25},{-15,0,3.4},{-14.6,0,1.35}};
    constexpr int Count=UE_ARRAY_COUNT(Profile);
    auto PointAt=[&](int I,int J){
        const V P=Profile[I];
        const double Ripple=FMath::Sin(J*1.08+Bottom.Z);
        return Bottom+P+V(.55*Ripple,J*1.5-13.5,.04*Ripple*(P.Z/6.));
    };
    for(int J=0;J<18;++J){
        const Color Band=J==1||J==3||J==16?Stripe:Linen;
        for(int I=0;I<Count;++I){
            const int B=(I+1)%Count;
            M.Quad(PointAt(I,J),PointAt(I,J+1),PointAt(B,J+1),PointAt(B,J),
                   I==3||I==4?Band*.55f:Band);
        }
    }
    for(int I=0;I<Count;++I){
        const int B=(I+1)%Count;
        M.Tri(Bottom+V(0,-13.5,3),PointAt(I,0),PointAt(B,0),Linen*.87f);
        M.Tri(Bottom+V(0,13.5,3),PointAt(B,18),PointAt(I,18),Linen*.87f);
    }
}
}

namespace
{
void DryingRack(Clay& Wood,Clay& Herbs,V Rail,int First)
{
    Wood.Rod(Rail-V(0,49,0),Rail+V(0,49,0),2,2.3,Dye(0x71482d));
    for(int I=0;I<4;++I)
        StoredHerbs(Herbs,Rail+V(0,I*25.-37,0),{-1,0,0},First+I,.91);
}

void Crockery(Clay& Pots,V Base,double H,Color Glaze,double Facing)
{
    const V Z(0,0,H);
    const Color Slip=Dye(0xe1bd83);
    Pots.Rod(Base,Base+Z*.64,H*.24,H*.31,Glaze,14);
    Pots.Rod(Base+Z*.64,Base+Z*.79,H*.31,H*.19,Glaze,14);
    Pots.Rod(Base+Z*.79,Base+Z*.92,H*.19,H*.19,Glaze,14);
    for(double T:{.18,.56,.86}){
        double R=H*(T>.8?.22:.25+.11*T);
        Pots.Rod(Base+Z*T,Base+Z*(T+.04),R,R,Slip,14);
    }
    Pots.Rod(Base+Z*.92,Base+Z,H*.15,H*.17,Dye(0xa06737),12);
    // A slip-painted sprig between the bands on each herb crock.
    auto Mark=[&](double Angle,double T){
        V Radial=FRotator(0,Facing+Angle,0).Vector();
        return Base+Z*T+Radial*(H*(.24+.11*T)+.09);
    };
    Pots.Quad(Mark(-2,.26),Mark(2,.26),Mark(2,.51),Mark(-2,.51),Slip);
    for(int S:{-1,1}){
        double T=S<0?.28:.35;
        Pots.Quad(Mark(0,T),Mark(S*14.,T+.016),Mark(S*21.,T+.15),Mark(S*5.,T+.11),Slip);
    }
}

// Keep the middle board bare for the chamomile. The flat section of linen
// supports the reel and cut stems. Only the overhang gathers into folds.
void SortingCloth(Clay& M,V Top)
{
    const V Profile[]={{19,0,.27},{-14,0,.27},{-29,0,.27},{-31.5,0,.17},
                       {-32.5,0,-.74},{-32.7,0,-4},{-32.8,0,-10},{-33,0,-14}};
    auto Fold=[&](int I,int J){
        const double Loose=FMath::Max(0.,(I-4.)/3.);
        const double Wave=FMath::Sin(J*1.23)+.33*FMath::Cos(2.*J);
        return Top+Profile[I]+V(-Loose*(1.5+Wave),31.+J*2.,Loose*(.63*Wave+.14*J));
    };
    for(int J=0;J<24;++J){
        const Color Thread=Dye(J==1||J==3||J==20||J==22?0x547876:0xe2c999);
        for(int I=0;I<7;++I)
            M.Quad(Fold(I,J),Fold(I,J+1),Fold(I+1,J+1),Fold(I+1,J),I==6?Thread*.87f:Thread);
        M.Rod(Fold(7,J),Fold(7,J+1),.28,.28,Thread,5);
    }
    // Trimmings from the violet spikes, ready to strip into the mortar.
    const V Up(0,0,1);
    for(int I=0;I<3;++I){
        const V Cut=Top+V(-22.+I*2.4,43.+I,.56);
        const V Head=Top+V(-17.+I*5.,69.+I*2.,1.);
        const V Along=(Head-Cut).GetSafeNormal();
        M.Rod(Cut,Head,.31,.14,Dye(0x8d8645),6);
        for(int K=0;K<5;++K){
            V Bud=Head-Along*(K*1.7);
            for(int S:{-1,1})M.Egg(Bud+(Along^Up)*(S*.52),V(1.04,.69,.73),
                                     Dye((I+S+K)%3?0x8862a4:0xb190c7),6,3,Along.Rotation());
        }
    }
}

void BenchTools(Clay& Tools,V Top)
{
    const V Z(0,0,1);
    // A hollow stone mortar, with its pestle leaning over the lip.
    const V Bowl=Top+V(-4,-61,0);
    const Color Stone=Dye(0x918678),Ash=Dye(0xb98047);
    Tools.Rod(Bowl,Bowl+Z*3,8,7,Stone*.77f,16);
    V A(1,0,0);
    for(int I=1;I<=20;++I){
        V B=FRotator(0,18.*I,0).Vector();
        V Rim=Bowl+Z*14,Floor=Bowl+Z*4;
        Tools.Quad(Bowl+Z*3+A*7,Bowl+Z*3+B*7,Rim+B*12,Rim+A*12,Stone);
        Tools.Quad(Rim+A*12,Rim+B*12,Rim+B*10,Rim+A*10,Stone*1.25f);
        Tools.Quad(Rim+A*10,Rim+B*10,Floor+B*5,Floor+A*5,Stone*.69f);
        Tools.Tri(Floor,Floor+A*5,Floor+B*5,Stone*.47f);
        A=B;
    }
    // A trace of crushed leaf inside the mortar and on the worn board.
    FRandomStream Crumbs(681);
    Tools.Egg(Bowl+Z*6.4,{6.1,6.1,2.3},Dye(0x716933),16,6);
    for(int I=0;I<48;++I){
        const V Ray=FRotator(0,I*137.5,0).Vector();
        const double Radius=Crumbs.FRandRange(.6,5.);
        const V P=I<30?Bowl+Ray*Radius+Z*(8.7-.037*Radius*Radius)
                      :Bowl+V(-8,17,.22)+Ray*(Radius*1.58);
        Tools.Egg(P,{Crumbs.FRandRange(.48,1.32),.47,.23},
                  Dye(I%5==0?0x9878ad:I%2?0x8b984f:0xb5ad61),5,3,Ray.Rotation());
    }
    V Handle=Bowl+V(3,-13,28);
    Tools.Rod(Bowl+Z*4,Handle,1.9,2.6,Ash,12);
    Tools.Egg(Handle,V(2.6),Ash);
    // Twine on a turned bobbin and a loose end curling onto the board.
    V Reel=Top+V(5,58,.27);
    Tools.Rod(Reel,Reel+Z*14,2,2,Ash,12);
    for(double H:{0.,11.})Tools.Rod(Reel+Z*H,Reel+Z*(H+1),5,5,Ash,14);
    for(int I=0;I<14;++I){
        V Thread=Reel+Z*(1+I*.72);
        Tools.Rod(Thread,Thread+Z*.74,4.3,4.6,Dye(0xd6b472,I%3?.86:1.),14);
    }
    V End=Reel+V(-4,0,3);
    for(int I=1;I<=24;++I){
        const double T=I/24.;
        const V Next=Reel+V(-4.-8*T-2.3*FMath::Sin(8*T),-22*T,.31+2.69*FMath::Exp(-18*T));
        Tools.Rod(End,Next,.31,.31,Dye(0xbb8945),6);
        End=Next;
    }
}
}

FVector AWalker::HerbBenchSpot()
{
    return Valley::At({1000,-2010},90);
}

void AWalker::HerbWorkshop()
{
    FRandomStream G(Map.Seed+8193);
    Clay Wood,Goods,Glass,Cloth;
    Wood.Joinery=true;
    const V X(1,0,0),Y(0,1,0),Z(0,0,1);
    const V Top=HerbBenchSpot(),Base=Top-Z*90;
    const Color Oak=Dye(0x74472d),Honey=Dye(0xaa7347),Iron=Surface(Dye(0x39332d),.8f);
    // Lean-to on the barn's -Y wall. Local +Y reaches the barn at 440.
    // Span the yard entrance with a lintel, keeping the floor clear of posts.
    const Color Sill=Dye(0x513a29), Pine=Dye(0x825538);
    auto GrainTone=[&](){return Dye(0x79543b,G.FRandRange(.81,1.17));};
    auto HeightAt=[](double D){return 238.+(D+170.)*.11;};
    auto Beam=[&](V A,V B,double Size){
        Hew(Wood,G,Base+A,Base+B,Size,Size,Sill);
    };
    for(int I=0;I<31;++I)
        Wood.Box(Base+V(-165,-160+I*20.,-4),{436,19.85,8},GrainTone());
    Wood.Box(Base+V(-165,140,-25),{431,610,40},Sill);
    Wood.Box(Base+V(-408,130,-20),{49,212,18},Dye(0x847969));
    // Each plank follows the lean-to pitch. Open entrance is 180 cm wide.
    for(double DX:{-380.,50.}){
        for(int I=0;I<31;++I){
            const double D=-160+I*20.;
            const double Bottom=DX<0 && D>40 && D<220 ? 216. : -4.;
            const double H=HeightAt(D);
            Wood.Box(Base+V(DX,D,(H+Bottom)*.5),{10,19.9,H-Bottom},
                     DX<0?GrainTone():Dye(0x586049,G.FRandRange(.72,1.17)));
        }
        Beam({DX,-185,HeightAt(-185)-6},{DX,442,HeightAt(442)-6},15);
        for(double D:{-170.,40.,220.,425.})
            Beam({DX,D,-8},{DX,D,HeightAt(D)},15);
    }
    Map.Block(XY(Base+V(-380,-65,0)),22,215);
    Map.Block(XY(Base+V(-380,330,0)),22,220);
    Map.Block(XY(Base+V(50,135,0)),18,615);
    Beam({-380,25,216},{-380,235,216},18);
    for(double D:{-154.,240.}){
        Beam({-388,D,46},{-388,D+165,46},9);
        Beam({-388,D,198},{-388,D+165,198},9);
        Beam({-388,D,46},{-388,D+165,198},9);
    }
    // Garden-facing window, cill and mullions over the drying shelves.
    for(int I=0;I<22;++I){
        double DX=-375+I*20.;
        Wood.Box(Base+V(DX,-170,47),{19.8,10,110},GrainTone());
        bool Window=I>=4 && I<=11;
        double Low=Window?194.:102.;
        Wood.Box(Base+V(DX,-170,(Low+238)*.5),{19.8,10,238-Low},GrainTone());
    }
    for(double DX:{-305.,-225.,-145.})Beam({DX,-170,100},{DX,-170,198},7);
    for(double H:{100.,195.})Beam({-318,-170,H},{-132,-170,H},12);
    Map.Block(XY(Base+V(-165,-170,0)),434,14);
    // Seat the high edge under the existing barn eaves.
    for(int I=0;I<=7;++I){
        double DX=-380+I*61.;
        Beam({DX,-205,223},{DX,441,294},12);
    }
    V High=Base+V(-170,440,306);
    V Fall(0,-25,-2.75);
    for(int I=0;I<26;++I)
        EasedBoard(Wood,High+Fall*(I+.5),X*254,Fall*.5,5,Oak);
    Tiling(Wood,G,High-X*243+Z*4+Fall*.5,X,Fall,26,26,19.4);
    Beam({-425,-208,230},{86,-208,230},13);

    // Slatted storage for supplies and a hanging rail alongside the window.
    const V Rack=Base+V(-220,-140,0);
    for(double DX:{-90.,90.})for(double DY:{-17.,17.})
        Wood.Box(Rack+V(DX,DY,45),{7,7,92},Sill);
    for(double H:{12.,53.,90.})for(int I=-2;I<=2;++I)
        Wood.Box(Rack+V(0,I*9.,H),{194,8.7,4},Pine);
    for(int I=0;I<3;++I){
        V Bin=Rack+V(-60+I*60.,0,14);
        for(int J=0;J<3;++J)Wood.Box(Bin+Z*(5+J*10.),{53,36,9},GrainTone());
        Wood.Box(Bin+V(0,18,21),{15,2,4},Sill);
        Crockery(Goods,Bin+Z*41,23+I*3,Dye(0x795f45),90.);
    }
    Map.Block(XY(Rack),194,46);
    V RailBracket=Base+V(-80,-141,192);
    Beam({-80,-167,204},{-80,-96,204},6);
    DryingRack(Wood,Cloth,RailBracket+Y*44,16);
    // Preserve the former 11 stalks per bunch in the joinery seed.
    for(int I=0;I<4;++I)for(int J=0;J<11*(I%2?7:8);++J)G.FRand();
    for(int I=0;I<2;++I)
        FoldedLinen(Cloth,Rack+V(-57.+I,-.6*I,92.+5.94*I),Dye(0xe2c999),Dye(0x547876));
    Wood.Rod(RailBracket-Y,RailBracket+Z*13,1,1,Iron);
    Wood.Rod(RailBracket+Y*83,RailBracket+Y*83+Z*13,1,1,Iron);
    Wood.Rod(RailBracket+Y*83+Z*13,RailBracket+Y*9+Z*13,2,2,Oak);
    for(double H:{27.,210.})Beam({39,-160,H},{39,420,H},8);

    for(double S:{-1.,1.}){
        for(double DX:{-22.,24.}){
            V Foot=Base+V(DX,S*84,0);
            Wood.Box(Foot+Z*39,{10,10,94},Oak);
        }
        Wood.Box(Base+V(0,S*84,30),{52,7,8},Oak);
        Wood.Box(Base+V(S*23,0,78),{6,177,13},Oak);
    }
    Wood.Box(Base+Z*30,{8,177,8},Oak);
    // Keep the middle plank clear for the fresh bunch.
    EasedBoard(Wood,Top-Z*2.5,Y*96,X*17,5,Honey);
    for(double S:{-1.,1.}){
        EasedBoard(Wood,Top+V(S*24.5,0,-2.5),Y*96,X*7.5,5,Honey*float(1+S*.12));
        for(double T:{-1.,1.})Wood.Egg(Top+V(S*23,T*84,-.3),{1,1,.59},Iron,8,4);
    }
    Map.Block(XY(Base),64,192);
    SortingCloth(Cloth,Top);
    BenchTools(Goods,Top);
    for(double H:{128.,167.}){
        V Shelf=Base+V(30,51,H);
        EasedBoard(Wood,Shelf,Y*55,X*11,4,Honey);
        for(double S:{-1.,1.}){
            V Bracket=Shelf+Y*(S*44);
            Wood.Rod(Bracket+V(10,0,-19),Bracket+V(-8,0,-2),2,2,Oak);
        }
        const uint32 Glazes[]={0x4a807b,0xa45631,0x456066,0xb78049};
        for(int I=0;I<5;++I)
            Crockery(Goods,Shelf+V(0,I*20.-41,2),G.FRandRange(17,27),Dye(Glazes[G.RandRange(0,3)]),180.);
    }
    V Rail=Base+V(14,-55,197);
    for(double S:{-1.,1.})Wood.Rod(Rail+Y*(S*45),Rail+Y*(S*45)+X*29,1.7,1.7,Iron);
    DryingRack(Wood,Cloth,Rail,22);

    // A small caged oil lamp keeps the table readable after sunset.
    V Lamp=Base+V(-9,88,193);
    Wood.Rod(Lamp+Z*14,Lamp+Z*72,.85,.85,Iron);
    Wood.Rod(Lamp-Z*11,Lamp-Z*8,8,9,Iron,12);
    Wood.Rod(Lamp+Z*8,Lamp+Z*14,11,3,Iron,12);
    for(double S:{-1.,1.})for(double T:{-1.,1.}){
        V CageBar=Lamp+V(S*5.4,T*5.4,0);
        Wood.Rod(CageBar-Z*9,CageBar+Z*9,.73,.73,Iron);
    }
    Glass.Rod(Lamp-Z*8,Lamp+Z*8,7,7,Dye(0xffbc61),12);
    // The barn-side bay shares the remedy shed roof. Keep its props out
    // of the chamomile interaction and leave the central aisle clear.
    const V Bench=Base+Y*244;
    FRandomStream Tools(Map.Seed+8194);
    for(double S:{-1.,1.}){
        for(double DX:{-26.,26.})
            Wood.Box(Bench+V(DX,S*81,39),{12,12,98},Oak);
        Wood.Box(Bench+V(S*26,0,69),{8,180,17},Oak);
    }
    Map.Block(XY(Bench),72,190);
    for(int I=-2;I<=2;++I)
        EasedBoard(Wood,Bench+V(I*14.,0,87),Y*95,X*6.95,8,
                   Dye(0x94683e,Tools.FRandRange(.85,1.15)));
    // Timber offcuts, a mallet, and a peg rail for the chisels.
    for(int I=0;I<5;++I)
        Wood.Box(Bench+V(-3,I*2.,7+I*7.),{38,139.-I*6,6},Dye(0xa77c50,1-I*.06));
    Wood.Rod(Bench+V(-25,-45,94),Bench+V(14,-12,94),2,2.7,Honey,9);
    Wood.Box(Bench+V(12,-14,98),{12,24,14},Oak,FRotator(0,40,0));
    Wood.Box(Bench+V(32,0,151),{8,172,11},Oak);
    for(int I=0;I<5;++I){
        V Peg=Bench+V(23,-61+I*21.,151);
        Wood.Rod(Peg-X*4,Peg+X*8,2,2,Oak,8);
        Wood.Rod(Peg+Z*2,Peg+Z*19,3,3.8,Honey,9);
        Goods.Box(Peg-Z*10,{2,4.+I,22},Iron);
        Goods.Box(Peg+Z*3,{7,7,4},Iron);
    }
    for(int I=0;I<3;++I){
        V Board=Bench+V(-26+I*12.,69,94+I*5.);
        Wood.Box(Board,{26,47,5},Dye(0xb58954,1-I*.12));
    }

    auto* Root=Land->GetOwner();
    Wood.Mount(Root,Grain,Land);
    Goods.Mount(Root,Lit,Land);
    Cloth.Finish(.2f);
    Cloth.Mount(Root,Handwork,Land,true,true);
    Glass.Mount(Root,Glow,Land,false);
    auto* Light=NewObject<UPointLightComponent>(Root);
    Light->SetupAttachment(Land);
    Light->SetRelativeLocation(Lamp);
    Light->SetAttenuationRadius(450);
    Light->SetCastShadows(false);
    Light->SetLightColor(Dye(0xffc176));
    Light->SetIntensity(1250);
    Light->RegisterComponent();
}
