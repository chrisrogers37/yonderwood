#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace BakersCart
{
const V X(1,0,0),Y(0,1,0),Z(0,0,1);
const V Axle(8,0,41.7);
const Color Iron=Surface(Dye(0x393337),.8f),Brass=Surface(Dye(0xcd984c),.8f);
const Color Green=Dye(0x38695b),Oak=Dye(0x92532d);

void Wheel(Clay& M,double Side)
{
    V Out=Y*Side,Hub=Axle+Out*52;
    // Six curved pieces of ash held under one continuous iron tyre.
    auto Radius=[](int I){return FRotator(I*10.,0,0).Vector();};
    for(int I=0;I<36;++I){
        V U=Radius(I),W=Radius(I+1);
        Color Ash=Lumber(Dye(I/6%2?0xb87441:0xa76234),W-U);
        V A=Hub+U*35,B=Hub+W*35,C=Hub+U*42,D=Hub+W*42;
        V Edge=Y*3.6;
        M.Quad(A-Edge,B-Edge,B+Edge,A+Edge,Ash);
        // Dried road mud catches on the tyre, leaving a rubbed track down the centre.
        Color Mud=Surface(Dye(I%5?0x67513b:0x826341),.8f);
        V Band=Y*1.95;
        M.Quad(C-Edge,C-Band,D-Band,D-Edge,Mud);
        M.Quad(C-Band,C+Band,D+Band,D-Band,Iron);
        M.Quad(C+Band,C+Edge,D+Edge,D+Band,Mud);
        V L=A+U*5.6,R=B+W*5.6;
        M.Quad(A-Edge,L-Edge,R-Edge,B-Edge,Ash);
        M.Quad(L-Edge,C-Edge,D-Edge,R-Edge,I%4?Iron:Mud);
        M.Quad(A+Edge,B+Edge,R+Edge,L+Edge,Ash);
        M.Quad(L+Edge,R+Edge,D+Edge,C+Edge,I%4?Iron:Mud);
        if(I%3)continue;
        M.Rod(Hub+U*7,Hub+U*36,2.6,1.75,Oak);
        M.Rod(Hub+U*10,Hub+U*13,2.8,2.6,Green);
        V Peg=Hub+U*38+Out*3.5;
        M.Rod(Peg,Peg+Out*.8,1,.74,Brass,6);
    }
    M.Rod(Hub-Out*7,Hub+Out*8,9,8,Oak,16);
    M.Rod(Hub+Out*5,Hub+Out*8.3,8.8,8.4,Iron,16);
    M.Rod(Hub+Out*8,Hub+Out*10,5,4,Brass,12);
    M.Rod(Hub+Out*9,Hub+Out*12,2.6,2.3,Iron,6);
}

void Body(Clay& M)
{
    M.Joinery=true;
    M.Rod(Axle-Y*53,Axle+Y*53,5.7,5.7,Dye(0x62402a),12);
    for(int I=-2;I<=2;++I)
        EasedBoard(M,{0,16.*I,58},X*72,Y*7.9,5,Dye(I%2?0x996332:0xac6f42));
    for(double S:{-1.,1.}){
        Wheel(M,S);
        V Runner(0,S*29,51);
        EasedBoard(M,Runner-X*3,X*73,Z*4.5,8,Oak);
        // The legs take the weight off the handles when the cart is parked.
        V Foot(-76,S*29,0),Shoulder=Runner-X*68;
        M.Rod(Foot-Z,Shoulder,3.6,4.7,Oak);
        M.Rod(Foot-Z,Foot+Z*5,4,4.6,Iron);
        M.Rod(Foot+Z*17,Runner-X*40,2.8,3.4,Oak);
        V Grip=Shoulder+V(-88,0,18);
        M.Rod(Shoulder,Grip,4.7,3.3,Oak);
        M.Rod(Grip,Grip-X*22,3.5,3.2,Dye(0xc1814c),12);
        for(int I=0;I<5;++I)
            M.Rod(Grip-X*I,Grip-X*(I+.86),3.8,3.8,Surface(Dye(0xd3a861),.8f));

        for(int I=0;I<2;++I){
            double H=67+17*I;
            Color Paint=I?Green:Dye(0xac663a);
            EasedBoard(M,{0,38*S,H},X*72,Z*5.5,4,Paint);
            EasedBoard(M,{70*S,0,H},Y*36,Z*5.5,4,Paint);
        }
        // Loading the board and sheaf has scraped the paint back to oak.
        // Keep the flour print clear on the near rail.
        auto Scuff=[&](double At,double Length,double Depth){
            V A(At,40.12*S,88.8),Along=X*S;
            Color Raw=Lumber(Dye(0xc08b55),X);
            M.Tri(A, A+Along*Length, A+Along*4-Z*Depth,Raw);
            M.Tri(A-Z*3.2,A+Along*7-Z*2.9,A+Along*2-Z*3.7,Raw);
        };
        Scuff(-48,11,2.3);
        Scuff(-34,13,1.2);
        Scuff(51,9,1.8);
        for(double T:{-1.,1.}){
            V Post(64*T,43*S,73);
            EasedBoard(M,Post,Z*22,X*3.8,6,Oak);
            M.Box(Post+Z*18,{8.4,6.8,4},Iron);
            for(double H:{-15.,-6.,11.})
                M.Rod(Post+Z*H+Y*(S*3),Post+Z*H+Y*(S*4),1.34,1,Brass,6);
        }
    }
}

void Sack(Clay& M,V Base,double Height,double Lean,uint32 Canvas,bool Mended=false)
{
    // The mill's madder stripes follow the folds, even where a sack slumps.
    struct Ring {double H,R;};
    constexpr Ring Shape[]={{0,.8},{.08,.94},{.27,1},{.49,.97},{.53,.96},{.56,.95},
        {.63,.91},{.66,.88},{.7,.83},{.79,.57},{.85,.26},{.91,.28},{1,.48},{1,.39},{.88,.19}};
    constexpr int Count=32;
    V Previous[Count],Row[Count];
    for(int J=0;J<UE_ARRAY_COUNT(Shape);++J){
        double H=Shape[J].H;
        V Centre=Base+Z*(Height*H)+X*(Lean*H*H);
        for(int I=0;I<Count;++I){
            double A=2*UE_PI*I/Count;
            double Fold=FMath::Cos(9*A+H*3)+.4*FMath::Sin(5*A+Lean);
            double R=Shape[J].R*(1+Fold*(.03+.12*Ease(.91,1,H)));
            Row[I]=Centre+V(20*R*FMath::Cos(A),17*R*FMath::Sin(A),2*Fold*Ease(.92,1,H));
        }
        bool Stripe=J==4||J==6||J==8;
        Color Cloth=Dye(Stripe?0x9b4535:Canvas,J>13?.52:.68+.32*Ease(.08,.63,H));
        if(J)for(int I=0;I<Count;++I){
            int K=(I+1)%Count;
            // A scrap of unbleached linen sewn across a tear in the stripes.
            bool Patch=Mended&&I>=22&&I<25&&J>=4&&J<=8;
            M.Quad(Previous[I],Previous[K],Row[K],Row[I],Patch?Dye(0xb79869):Cloth);
            if(!Patch||I==23)continue;
            int Edge=I==22?I:K;
            V Seam=(Previous[Edge]+Row[Edge])*.5-Y*.08;
            M.Rod(Seam-X*.75,Seam+X*.75+Z*.35,.16,.14,Dye(0x603c29),5);
        }
        for(int I=0;I<Count;++I)Previous[I]=Row[I];
    }
    V Tie=Base+Z*(Height*.88)+X*(Lean*.77);
    M.Rod(Tie-Z*1.6,Tie+Z*1.6,5.9,6,Dye(0x923622),16);
    V Knot=Tie-Y*5.8;
    M.Egg(Knot,{1.7,1.4,1.6},Dye(0xc15d35));
    for(double S:{-1.,1.})M.Rod(Knot,Knot+V(3*S,-3,-6+S),.58,.44,Dye(0xaf402b),6);
}

void Sheaf(Clay& M)
{
    // Fan the heads out over the tailboard from a narrow hemp binding.
    FRandomStream G(827);
    V Tie(-58,0,100);
    for(int I=0;I<28;++I){
        V Spread=FRotator(0,137.5*I,0).Vector()*FMath::Sqrt((I+.5)/28);
        V Waist=Tie+Spread*7;
        V Tip=V(-76,0,G.FRandRange(127,146))+Spread*24;
        V Dir=(Tip-Waist).GetSafeNormal();
        Color Straw=Dye(I%2?0xdba13e:0xeabe60);
        M.Rod(V(-55,0,60)+Spread*11,Waist,.95,.8,Straw,5);
        M.Rod(Waist,Tip,.8,.53,Straw,5);
        for(int J=0;J<9;++J){
            V Seed=Tip-Dir*(1.24*J);
            V Barb=(Dir+Y*(J%2?.56:-.56)).GetSafeNormal();
            M.Egg(Seed+Barb*1.35,{2.5,1.07,.92},Straw,6,4,Barb.Rotation());
            M.Rod(Seed+Barb*2,Seed+Barb*3+Dir*6,.19,.04,Dye(0xf5d787),4);
        }
    }
    for(int I=-2;I<=2;++I)
        M.Rod(Tie+Z*(I*1.4),Tie+Z*(I*1.4+1.3),8.4,8.3,Dye(0x966135),16);
}

void BakingBoard(Clay& Wood,Clay& Food)
{
    EasedBoard(Wood,{55,0,91},Y*39.5,X*12,3,Dye(0xc2864d));
    int First=Food.Points.Num();
    V Loaf(55,13,97);
    Color Crust=Dye(0xd68136),Score=Dye(0xffce84),Currant=Dye(0x3c2117);
    Food.Egg(Loaf,{9,20,7},Crust,16,9);
    for(int I=First;I<Food.Points.Num();++I){
        V D=Food.Points[I]-Loaf;
        float Toast=float(Ease(0,7,D.Z)+.32*Ease(12,20,FMath::Abs(D.Y)));
        Food.Colors[I]=FMath::Lerp(Dye(0xe9a352),Dye(0x913b17),FMath::Min(Toast,1.f));
    }
    // A few crust crumbs on the empty corner of the board.
    for(int I=0;I<9;++I){
        V P(64.+I%3,3.+(I*5)%14,92.76);
        Food.Egg(P,{.42+.16*(I%3),.37,.32},I%3?Score:Crust,5,3);
    }
    for(int I=-1;I<=1;++I)
        Food.Egg(Loaf+Y*(I*9)+Z*(6.5-I*I),{6,1.6,1.3},Score,9,5,FRotator(0,-21,0));

    // Someone has given the last bread roll ears and two currant eyes.
    V Bun(55,-23,96);
    Food.Egg(Bun,{8.5,9,6},Crust,16,9);
    for(double S:{-1.,1.}){
        V Ear=Bun+V(4*S,2,8);
        FRotator Tilt(S>0?56:-74,0,0);
        Food.Egg(Ear,{6.8,2.1,2.7},Crust,12,7,Tilt);
        Food.Egg(Ear-Y*1.8,{4.7,.7,1.25},Score,10,5,Tilt);
        Food.Egg(Bun+V(3.3*S,-7,2.65),V(1.18),Currant);
    }
    Food.Egg(Bun-Y*9+Z*.6,{1.1,.8,.75},Currant);
    Food.Finish(.45f,First);
}
}

void AWalker::MarketCart()
{
    using namespace BakersCart;
    const V Base(-12788,-224,-560);
    Clay Wood,Load;
    Body(Wood);
    Sheaf(Load);
    Sack(Load,{-20,17,60},82,-5,0xc2a67b);
    Sack(Load,{21,17,60},72,4,0xe1cd9f);
    Sack(Load,{-20,-17,60},61,5,0xe6d5b5,true);
    Sack(Load,{21,-17,60},68,-2,0xd5b587);
    Load.Finish(.1f);
    BakingBoard(Wood,Load);
    auto* LandOwner=Land->GetOwner();
    Wood.Mount(LandOwner,Grain,Land)->SetRelativeLocation(Base);
    Load.Mount(LandOwner,Handwork,Land,true,true)->SetRelativeLocation(Base);

    // Leave the grass between the wheels and the doorstep walkable.
    Map.Block(XY(Base),144,92);
    Map.Block(XY(Base+Axle),84,114);
    Map.Block(XY(Base-X*125),106,65);
}
