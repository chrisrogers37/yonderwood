#include "../Game/Yonderwood/Source/Yonderwood/PailPlacement.h"
#include <cassert>

int main()
{
    // Repeat every choice of carrying one pail to either trough. A
    // second delivery must never move the pail already on the ground.
    for(int edge=-1;edge<=1;++edge)for(int sequence=0;sequence<4096;++sequence){
        Farm::PailPlacement P;
        assert(P.At[0].Yard==0&&P.At[1].Yard==1);
        for(int i=0;i<6;++i){
            const int Id=(sequence>>(2*i))&1,Yard=(sequence>>(2*i+1))&1;
            const auto Prior=P.At[Id],Other=P.At[1-Id];
            const double X=edge?160.:0.,Y=edge?70.*edge:150.;
            P.Place(Id,Yard,X,Y);
            const auto Now=P.At[Id];
            assert(Now.Yard==Yard&&Now.Edge==edge);
            assert(Other.Edge==P.At[1-Id].Edge&&Other.Yard==P.At[1-Id].Yard&&Other.Second==P.At[1-Id].Second);
            assert(Now.Yard!=Other.Yard||Now.Edge!=Other.Edge||Now.Second!=Other.Second);
            if(Prior.Yard==Yard&&Prior.Edge==edge)assert(Now.Second==Prior.Second);
        }
        P={};
        assert(P.At[0].Yard==0&&!P.At[0].Second&&P.At[1].Yard==1&&!P.At[1].Second);
    }
    Farm::PailPlacement P;
    P.Place(0,0,-160.,-22.);
    assert(P.At[0].Edge==1&&!P.At[0].Second);
    P.Place(1,0,166.,0.);
    assert(P.At[1].Edge==1&&P.At[1].Second);
    P.Place(0,0,-135.,-78.);
    assert(P.At[0].Edge==-1&&!P.At[0].Second);
    P.Place(1,0,0.,135.);
    assert(P.At[1].Edge==0&&!P.At[1].Second);
}
