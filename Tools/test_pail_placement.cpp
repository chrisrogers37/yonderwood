#include "../Game/Yonderwood/Source/Yonderwood/PailPlacement.h"
#include <cassert>

void CheckWell(int Id,int Yard)
{
    Farm::PailPlacement P;
    const int Other=1-Id;
    assert(P.Occupant(-1)==-1);
    assert(!P.Full[Id]&&!P.Full[Other]);
    assert(!P.Empty(Id));
    assert(P.RestAtWell(Id));
    assert(!P.Full[Id]&&P.Occupant(-1)==Id);

    // Lift, fill, and put back on the same support.
    assert(P.Occupant(Id)==-1);
    assert(P.Fill(Id)&&!P.Fill(Id));
    assert(P.RestAtWell(Id));
    assert(P.Full[Id]&&!P.Full[Other]);

    // Returning the second pail manually leaves its water at its old spot.
    assert(P.Fill(Other));
    assert(P.Occupant(Other)==Id&&!P.RestAtWell(Other));
    assert(P.At[Other].Yard==Other&&P.Full[Other]);
    assert(P.Occupant(-1)==Id&&P.Full[Id]);

    // Pour once. The other pail remains in place even at the same trough.
    assert(P.Empty(Id)&&!P.Empty(Id));
    P.Place(Id,Yard,0.,150.);
    assert(P.Occupant(-1)==-1&&P.At[Id].Yard==Yard);
    assert(P.At[Id].Second==(Yard==Other));
    assert(P.At[Other].Yard==Other&&!P.At[Other].Second);
    assert(!P.Full[Id]&&P.Full[Other]);

    assert(P.RestAtWell(Other)&&P.Fill(Id));
    P={};
    assert(!P.Full[0]&&!P.Full[1]&&P.Occupant(-1)==-1);
    assert(P.At[0].Yard==0&&P.At[1].Yard==1);
}

int main()
{
    for(int Id=0;Id<2;++Id)for(int Yard=0;Yard<2;++Yard)CheckWell(Id,Yard);

    Farm::PailPlacement Invalid;
    const int InvalidIds[]={-1,2};
    for(int Id:InvalidIds){
        assert(!Invalid.RestAtWell(Id)&&!Invalid.Fill(Id)&&!Invalid.Empty(Id));
        Invalid.Place(Id,0,160.,0.);
    }
    Invalid.Place(0,Farm::PailPlacement::Well,0.,0.);
    assert(Invalid.At[0].Yard==0&&Invalid.At[1].Yard==1);
    assert(!Invalid.Full[0]&&!Invalid.Full[1]);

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
