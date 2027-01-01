#include "../Game/Yonderwood/Source/Yonderwood/CanopyMesh.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Farm::Canopy;
namespace Places=Farm::Places;

struct Geometry
{
    int Rods=0,Leaves=0,Tips=0;
    int Vertices() const {return Rods*50+Leaves*7;}
    int Triangles() const {return Rods*20+Leaves*6;}
    // Clay source arrays only, excluding slack, the mounted section and GPU copy.
    int Bytes() const {return Vertices()*(6*8+4*4)+Triangles()*3*4;}
};

static Geometry Measure(const Site& Tree,bool Near)
{
    Geometry M;
    Crown(Tree.Shape,Tree.Seed(),Tree.Fork,[&](const Branch&){++M.Rods;},[&](const Spray& S){
        if(S.Fine&&!Near)return;
        ++M.Leaves;
        if(S.Fine)++M.Tips;
        for(int Level:{1,Levels/2,Levels}){
            const double Amount=S.Fine ? Growth(Level) : 1.;
            const auto V=Fold(S,Tree.Shape.Flex,Amount);
            assert(V.front().Weight==0&&V.front().Position.X==S.Root.X);
            assert(V[5].Weight==Amount*Tree.Shape.Flex);
            assert(V[5].Light>V[0].Light);
            for(const auto& P:V){
                assert(P.Position.Z>=225&&P.Weight>=0&&P.Weight<=1);
                assert(std::isfinite(P.Position.X)&&std::isfinite(P.Position.Y));
            }
            for(const auto& F:Faces){
                const auto A=V[F[0]].Position,B=V[F[1]].Position,C=V[F[2]].Position;
                const double Area=(B.X-A.X)*(C.Y-A.Y)-(B.Y-A.Y)*(C.X-A.X);
                assert(std::abs(Area)>1.e-9);
            }
        }
    });
    return M;
}

static void Check(const Site& Tree,int OldVertices,int OldTriangles)
{
    auto Far=Measure(Tree,false),Near=Measure(Tree,true);
    assert(Far.Rods==Near.Rods&&Near.Tips>0);
    assert(Far.Vertices()+7*Near.Tips==Near.Vertices());
    assert(Far.Triangles()+6*Near.Tips==Near.Triangles());
    std::printf("%s vertices %d/%d/%d triangles %d/%d/%d Clay bytes %d/%d/%d\n",
        Tree.Id.c_str(),OldVertices,Near.Vertices(),Far.Vertices(),
        OldTriangles,Near.Triangles(),Far.Triangles(),
        OldVertices*64+OldTriangles*12,Near.Bytes(),Far.Bytes());
}

// Check the permanent pine silhouette from two sides. The first trial
// left green tufts at the tips but almost no foliage around the leader.
// Count covered samples inside a tapered window above the lowest branches.
static double PineCover(const Site& Tree,bool Side)
{
    constexpr int N=24;
    bool Covered[N][N]{};
    const auto& P=Tree.Shape;
    Crown(P,Tree.Seed(),Tree.Fork,[](const Branch&){},[&](const Spray& S){
        if(S.Fine)return;
        const auto V=Fold(S,P.Flex,1.);
        for(int I=0;I<N;++I)for(int J=0;J<N;++J){
            if(Covered[I][J])continue;
            const double T=(I+.5)/N;
            const double Z=P.Height*(.45+.5*T);
            const double X=P.Radius*(.76-.52*T)*((2*J+1.)/N-1.);
            auto Edge=[&](int A,int B){
                const auto U=V[A].Position,W=V[B].Position;
                return ((Side?U.Y:U.X)-X)*(W.Z-Z)-((Side?W.Y:W.X)-X)*(U.Z-Z);
            };
            for(const auto& F:Faces){
                const auto A=Edge(F[0],F[1]),B=Edge(F[1],F[2]),C=Edge(F[2],F[0]);
                if((A>0&&B>0&&C>0)||(A<0&&B<0&&C<0)){
                    Covered[I][J]=true;
                    break;
                }
            }
        }
    });
    int Hits=0;
    for(const auto& Row:Covered)for(bool Hit:Row)if(Hit)++Hits;
    return double(Hits)/(N*N);
}

int main()
{
    const auto Oak=Form(Species::Oak,1.03);
    const double K=1.03*1.66;
    Check(At(Oak,{{-3460,-5380,0},0},{-21*K,13*K,Oak.ForkHeight},"farm.woodland","hollow-oak"),
          83850,49764);
    const auto Pine=Form(Species::Pine,764.288361072540);
    Check(At(Pine,{{-2270,-4765,0},0},{0,0,Pine.ForkHeight},"farm.threshold","west-2"),
          1344,448);
    const auto West=At(Pine,{}, {0,0,Pine.ForkHeight},"farm.threshold","west-2");
    for(bool Side:{false,true}){
        const double Cover=PineCover(West,Side);
        std::printf("West pine permanent cover %.3f\n",Cover);
        assert(Cover>.35&&Cover<.94);
    }
    const auto Willow=Form(Species::Willow,620);
    Check(At(Willow,{{-14545,3384.9574762801612,0},0},
        {.48*.093*620*std::sin(-14545*.053),.48*.12*620,Willow.ForkHeight},
        "glenoran.oran","shelf-west"),15680,6608);

    // Register the same profile twice without introducing a second player,
    // terrain constant or camera. Transform changes do not reseed an instance.
    const auto Hazel=Form(Species::Broadleaf,.94);
    const Point3 Fork{-21*.94,13*.94,Hazel.ForkHeight};
    const auto A=At(Hazel,{{0,0,0},0},Fork,"fixture.home","grove.1");
    const auto B=At(Hazel,{{1200,-300,40},90},Fork,"fixture.neighbor","grove.1");
    auto Moved=A;
    Moved.Pose=B.Pose;
    assert(A.Id!=B.Id&&A.Seed()!=B.Seed()&&Moved.Seed()==A.Seed());
    assert(Measure(Moved,true).Vertices()==Measure(A,true).Vertices());
    assert(Measure(A,false).Rods==Measure(B,false).Rods);
    const auto P=B.Pose.World({Fork.X,Fork.Y,Fork.Z});
    assert(std::abs(P.X-(1200-Fork.Y))<1.e-8&&std::abs(P.Y-(-300+Fork.X))<1.e-8);
    assert(P.Z==40+Fork.Z);
    Check(B,2874,1860);

    std::vector<Site> Sites;
    for(int I=0;I<160;++I){
        const auto Name=std::to_string(I);
        Sites.push_back(At(Hazel,{},Fork,I%2 ? "home" : "neighbor.outer-grove",Name));
    }
    for(int I=0;I<160;++I){
        const auto Expected=(I%2 ? "home." : "neighbor.outer-grove.")+std::to_string(I);
        assert(Sites[I].Id==Expected&&Sites[I].Seed()==DetailSeed(Expected));
    }
}
