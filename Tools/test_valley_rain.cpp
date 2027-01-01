#include "../Game/Yonderwood/Source/Yonderwood/ValleyRain.h"
#include <array>
#include <cassert>
#include <cstdio>

using namespace Farm::ValleyRain;
using Field=std::array<Streak,Count>;

static Field Frame(double Time,double Weight,double Eye=0.,bool Roof=false)
{
    Field Result{};
    int Slots=0, Checks=0;
    double CX=0.,CY=0.,Bottom=0.,Radius=0.;
    auto Covered=[&](double X,double Y,double Z,double R){
        ++Checks;
        CX=X; CY=Y; Bottom=Z; Radius=R;
        return Roof && Z<=390. && std::abs(X)<=350.+R && std::abs(Y)<=350.+R;
    };
    Visit(Eye,Eye,165.+Eye,Time,Farm::ValleyAir::Sample(Time),Farm::ValleyAir::Sample(Time-TrailSeconds).Travel,Weight,Covered,
        [&](int I,const Streak& S){
            assert(I==Slots++ && S.Veil==(I>=NearCount));
            Result[I]=S;
            if(S.Alpha==0.){
                assert(S.HalfWidth==0. && S.DZ==0.);
                return;
            }
            assert(Weight>0. && S.Alpha>0. && S.Alpha<=(S.Veil?.067:.4));
            assert(S.DX>0. && S.DY==.32*S.DX && S.DZ<0.);
            const double D=std::hypot(S.X-Eye,S.Y-Eye);
            assert(D>(S.Veil?700.:75.) && D<(S.Veil?3800.:950.));
            assert(S.HalfWidth>0. && S.HalfWidth<.005*D);
            // At 88 degrees and 1080p keep the centre of a nearby ribbon
            // above two pixels wide after feathering, before temporal AA.
            const double pixels=1920.*S.HalfWidth/(std::tan(44.*std::acos(-1.)/180.)*D);
            if(!S.Veil)assert(pixels*.54>2. && pixels<4.6);
            assert(std::abs(S.Z-165.-Eye)<(S.Veil?1500.:550.));
            assert(Bottom==S.Z+S.DZ);
            for(double End : {0.,1.})
                assert(std::hypot(S.X+End*S.DX-CX,S.Y+End*S.DY-CY)+S.HalfWidth<=Radius+1e-9);
        });
    assert(Slots==Count && Checks<=Count);
    if(Weight<=0.)assert(Checks==0);
    return Result;
}

int main()
{
    // Force an image swap. Both sides of the seam are outside the fade.
    assert(Offset(950.,-.001,1900.)<-949.);
    assert(Offset(950.,.001,1900.)>949.);
    const auto First=Frame(0.,1.);
    Frame(0.,0.);
    Frame(1.,-1.);
    int MinNear=Count, MinFar=Count, MinHidden=Count;
    for(double Time : {0.,.01,1.,8.,42.,36500.}){
        const auto A=Frame(Time,1.), Paused=Frame(Time,1.), Light=Frame(Time,.25);
        const auto Under=Frame(Time,1.,0.,true), Later=Frame(Time+.01,1.);
        const auto Left=Frame(Time,1.,-.001), Right=Frame(Time,1.,.001);
        int Close=0, Far=0, Hidden=0, Moving=0;
        for(int I=0;I<Count;++I){
            const auto& S=A[I];
            assert(Paused[I].Alpha==S.Alpha && Paused[I].X==S.X && Paused[I].Z==S.Z);
            assert(Light[I].Alpha==S.Alpha*.25 && Light[I].Y==S.Y);
            assert(std::abs(Left[I].Alpha-Right[I].Alpha)<.00002);
            if(Left[I].Alpha>0. && Right[I].Alpha>0.){
                assert(std::abs(Left[I].X-Right[I].X)<1e-8);
                assert(std::abs(Left[I].Z-Right[I].Z)<1e-8);
            }
            if(!S.Alpha)continue;
            if(Under[I].Alpha==0.)++Hidden;
            else{
                assert(Under[I].Alpha==S.Alpha);
                if(S.Veil)++Far;
                else ++Close;
            }
            if(Later[I].Alpha>0.){
                const double DX=Later[I].X-S.X;
                assert(DX>0. && std::abs(Later[I].Y-S.Y-.32*DX)<1e-8);
                assert(S.Z-Later[I].Z>=5.19 && S.Z-Later[I].Z<=6.81);
                assert(std::abs(DX/(S.Z-Later[I].Z)-S.DX/(-S.DZ))<.002);
                ++Moving;
            }
        }
        MinNear=std::min(MinNear,Close);
        MinFar=std::min(MinFar,Far);
        MinHidden=std::min(MinHidden,Hidden);
        assert(Moving>300);
    }
    assert(MinNear>150 && MinFar>50 && MinHidden>10);
    const auto Reset=Frame(0.,1.);
    for(int I=0;I<Count;++I)
        assert(First[I].Z==Reset[I].Z && First[I].Alpha==Reset[I].Alpha);
    std::printf("Rain slots %d, sheltered minima near %d, veil %d, blocked %d\n",
                Count,MinNear,MinFar,MinHidden);
}
