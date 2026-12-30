#include "Evening.h"
#include "Woodwork.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace Farm;

namespace
{
void MendRail(Clay& Wood,Clay& Detail,Point Post,double Span)
{
    const V Start=Valley::At(Post,103*.79),End=Valley::At(Post+Point(0,Span),103*.79);
    const V Along=(End-Start).GetSafeNormal(),Out(-1,0,0),Up=Along^Out;
    const V Mid=FMath::Lerp(Start,End,.37);
    EasedBoard(Wood,Mid+Out*5.4,Along*37,Up*4.1,3.4,Dye(0xb8864e));
    for(int Side:{-1,1}){
        V Tied=Mid+Along*(Side*25.);
        for(int I=-2;I<=2;++I){
            V A=Tied+Along*(I*1.28);
            V Last=A+Out*7.6;
            for(int J=1;J<=12;++J){
                double T=J*UE_PI/6.;
                V P=A+Out*(.95+6.65*FMath::Cos(T))+Up*(6.2*FMath::Sin(T));
                Detail.Rod(Last,P,.71,.71,Dye(I%2?0x866137:0xba8b4b),6);
                Last=P;
            }
        }
        Detail.Rod(Tied+Out*8.15-Along*4.-Up*2,Tied+Out*8.15+Along*4.+Up*2,.91,.61,Dye(0x946739));
    }
    // A snag of pale wool caught where the binding ends.
    V Snag=Mid+Along*27.+Out*7.5;
    for(int I=0;I<8;++I){
        V P=Snag+V(0,FMath::Sin(I*2.)*1.32,-I*1.13);
        Detail.Egg(P,V(2.25-.18*I),Dye(0xe4dbbf,.86+.14*FMath::Cos(4.*I)),7,4);
    }
}

void Clover(Clay& M,FRandomStream& G,Point Base)
{
    for(int I=0;I<15;++I){
        const V Foot=Valley::At(Base+Point(G.FRandRange(-7,7),G.FRandRange(-14,14)),-2);
        const V Tip=Foot+V(G.FRandRange(-6,6),G.FRandRange(-8,8),G.FRandRange(11,28));
        M.Rod(Foot,Tip,.29,.18,Dye(0x608033),5);
        if(I%3==0){
            for(int J=0;J<7;++J){
                V P=Tip+FRotator(0,J*60.,0).Vector()*(J?1.12:0.);
                M.Egg(P,{.97,.97,J?1.6:2.2},Dye(J?0xc16b82:0xf2b9ac),5,4);
            }
        }else for(int J=0;J<3;++J){
            auto R=FRotator(16,I*23.+J*120,0);
            M.Egg(Tip+R.Vector()*2.1,{2.6,1.86,.37},Dye(0x608536,G.FRandRange(.73,1.25)),7,4,R);
        }
    }
}
}

void AWalker::PaddockBadge()
{
    Clay Wood,Detail;
    const V Pivot=BadgeSpot();
    FRandomStream G(Map.Seed+171);
    MendRail(Wood,Detail,XY(Pivot),155);
    MendRail(Wood,Detail,{-665,-355},-155);
    for(Point P:{Point(-676,-65),Point(-681,-34),Point(-654,75),Point(-681,-379)})
        Clover(Detail,G,P);

    auto* Root=Land->GetOwner();
    Wood.Mount(Root,Grain,Land);
    Detail.Mount(Root,Lit,Land);
}
