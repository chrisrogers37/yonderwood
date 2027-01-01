#include "../Game/Yonderwood/Source/Yonderwood/CanopyCrown.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace Farm::Canopy;

static bool Same(Point3 A,Point3 B)
{
    return A.X==B.X && A.Y==B.Y && A.Z==B.Z;
}

// Estimate gaps across a disk through the crown's middle from both eye
// heights. Approximate folded sprays with diamonds, ignoring wood and
// neighbouring trees. Packaged views are the final check on transmitted light.
static double Sky(const Profile& P,const std::vector<Spray>& Leaves,double Eye)
{
    const double Distance=.7*P.Height-Eye;
    auto Project=[&](Point3 V){
        double Scale=Distance/(V.Z-Eye);
        return Point3{(V.X-75)*Scale+75,V.Y*Scale,0};
    };
    int Open=0,Total=0;
    for(int I=-12;I<=12;++I)for(int J=-12;J<=12;++J){
        if(I*I+J*J>144)continue;
        const double X=I*P.Radius/16,Y=J*P.Radius/16;
        auto Cross=[&](Point3 A,Point3 B){return (A.X-X)*(B.Y-Y)-(A.Y-Y)*(B.X-X);};
        bool Hit=false;
        for(const auto& S:Leaves){
            const auto A=Project(S.Root),B=Project(S.Tip);
            for(int Sign:{-1,1}){
                const auto C=Project({(S.Root.X+S.Tip.X)*.5+Sign*S.Wing.X,
                                      (S.Root.Y+S.Tip.Y)*.5+Sign*S.Wing.Y,
                                      (S.Root.Z+S.Tip.Z)*.5});
                const double AB=Cross(A,B),BC=Cross(B,C),CA=Cross(C,A);
                if((AB>0&&BC>0&&CA>0)||(AB<0&&BC<0&&CA<0))Hit=true;
            }
            if(Hit)break;
        }
        ++Total;
        if(!Hit)++Open;
    }
    return double(Open)/Total;
}

static void Check(Profile P,int Budget,int OldVertices,int OldFaces)
{
    const bool Pine=P.Kind==Species::Pine;
    const bool Willow=P.Kind==Species::Willow;
    const Point3 Fork=Pine ? Point3{0,0,P.ForkHeight} :
                      Willow ? Point3{25,36,P.ForkHeight} : Point3{-20,15,P.ForkHeight};
    for(unsigned Seed=1;Seed<=64;++Seed){
        std::vector<Point3> Wood{Fork};
        std::vector<Spray> Leaves;
        auto Attached=[&](Point3 V){
            for(auto Q:Wood)if(Same(V,Q))return true;
            return false;
        };
        int Fine=0;
        Crown(P,Seed,Fork,[&](const Branch& B){
            assert(Attached(B.From)||(Pine&&B.From.X==0&&B.From.Y==0&&B.From.Z<=Fork.Z&&B.From.Z>0));
            assert(!Same(B.From,B.To)&&B.StartRadius>B.EndRadius&&B.EndRadius>0);
            if(Willow&&Same(B.From,Fork)){
                assert(B.StartRadius>=.9*P.ForkRadius&&B.StartRadius<=P.ForkRadius);
            }
            if(Willow&&Same(B.From,Fork)&&Fork.Z<200){
                assert(B.To.Z>=230);
                assert(std::hypot(B.To.X-Fork.X,B.To.Y-Fork.Y)<P.BaseRadius);
            }
            Wood.push_back(B.To);
        },[&](const Spray& S){
            assert(Attached(S.Root)&&S.Root.Z>225);
            const double Width=std::hypot(S.Wing.X,S.Wing.Y);
            assert(Width>0&&S.Wing.Z==0&&S.Tip.Z-.12*Width>225);
            assert(S.Tip.Z<P.Height*1.4&&S.Light>.9&&S.Light<1.5);
            assert(S.Tint==P.Tip||S.Tint==P.Leaf);
            if(S.Fine)++Fine;
            Leaves.push_back(S);
        });
        const int Count=int(Leaves.size()),Branches=int(Wood.size())-1;
        assert(Count<=Budget&&Fine>0&&Fine<Count/2);
        const int Vertices=50*Branches+7*Count,Faces=20*Branches+6*Count;
        assert(Vertices<=(Pine?2:1)*OldVertices&&Faces<=(Pine?3:1)*OldFaces);
        if(Seed>4)continue;
        const double Up=Sky(P,Leaves,171),Low=Sky(P,Leaves,106);
        if(Seed==1)std::printf("H %.0f rods %d sprays %d fine %d vertices %d -> %d triangles %d -> %d sky %.2f %.2f\n",
            P.Height,Branches,Count,Fine,OldVertices,Vertices,OldFaces,Faces,Up,Low);
        assert(Up>.06&&Low>.06&&Up<.75&&Low<.75);
    }
}

int main()
{
    // Grove and Riverside before the canopy trial. Only crown rods and foliage,
    // excluding trunks and roots. Clay uses ten vertices per capped side.
    constexpr int OakFans=13*(22+32*9),Quads=13*32*10*2;
    Check(Form(Species::Oak,1.03),400,13*(120+32*50)+7*OakFans+4*Quads,
          13*(48+32*20)+6*OakFans+2*Quads);
    constexpr int SmallFans=6*(12+5*5);
    for(double S:{.8,1.,1.3})
        Check(Form(Species::Broadleaf,S),90,6*(120+100)+7*SmallFans,6*(48+40)+6*SmallFans);
    // Up to two permanent inner tufts per bough. Retain the original
    // 2x vertex and 3x triangle bounds, even at maximum density.
    for(double H:{330.,760.,990.,1280.})
        Check(Form(Species::Pine,H),130,7*16*4*3,7*16*4);
    constexpr int Tassels=7*8*5*6;
    for(double H:{420.,620.,730.,860.})
        Check(Form(Species::Willow,H),250,7*(160+8*50)+7*Tassels,7*(64+8*20)+3*Tassels);
}
