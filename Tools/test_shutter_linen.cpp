#define YONDERWOOD_LINEN_ONLY
#include "../Game/Yonderwood/Source/Yonderwood/LoftWindow.h"
#include <cassert>
#include <cmath>

struct Point
{
    double X,Y,Z;
    Point(double X_,double Y_,double Z_):X(X_),Y(Y_),Z(Z_){}
    bool operator==(Point P) const {return X==P.X&&Y==P.Y&&Z==P.Z;}
};

// Exercise the same face stream that builds the loft mesh in Unreal.
static double Hem(double Seconds,double Open,double Yaw=0.)
{
    int Faces=0;
    double Left=0.,Right=0.;
    Point A0(0,0,0),B0=A0,C0=A0,D0=A0;
    LoftWindow::LinenQuads<Point>(Seconds,Open,Yaw,
        [&](Point A,Point B,Point C,Point D,bool Stripe){
            const int Cell=Faces/2,J=Cell%12,I=Cell/12%18,Side=Cell<216?-1:1;
            assert(Stripe==(J==10));
            if(Faces++%2){
                assert(A==D0&&B==C0&&C==B0&&D==A0);
                return;
            }
            A0=A; B0=B; C0=C; D0=D;
            // Signed projected area stays positive on each half after reflection.
            assert(Side*(B.X-A.X)*(A.Z-D.Z)>15.);
            assert(A.Z==B.Z&&D.Z==C.Z);
            assert(Side*A.X>=27.&&Side*D.X>=27.);
            assert(A.Y>=-3.&&D.Y>=-3.&&A.Y<=18.&&D.Y<=18.);
            if(J==0){
                assert(A.Z==0.&&std::abs(A.X-Side*(27.+31.*I/18.))<1e-10);
                assert(std::abs(A.Y-3.*std::sin(I/18.*21.))<1e-10);
            }
            if(Open==0.){
                assert(std::abs(A.X-Side*(27.+31.*I/18.+7.*std::sin(J/4.)))<1e-10);
                assert(std::abs(A.Y-3.*std::sin(I/18.*21.))<1e-10);
                assert(A.Z==-10.*J&&D.Z==-10.*(J+1));
            }
            if(Side<0&&I==0&&J==11)Left=D.Y;
            if(Side>0&&I==0&&J==11){
                Right=D.Y;
                assert(std::abs(D.Z+120.-Right*.17)<1e-10);
                assert(std::abs(D.X-27.-7.*std::sin(3.)-Right*.23)<1e-10);
            }
        });
    assert(Faces==864);
    if(Seconds==39.8&&Open==1.)assert(std::abs(Left-(Yaw==0.?9.991:11.155))<.001);
    return Right;
}

int main()
{
    const double Loft=Hem(39.8,1.),West=Hem(39.8,1.,-90.);
    assert(std::abs(Loft-10.727)<.001&&std::abs(West-10.847)<.001);
    assert(Hem(28.,1.)<1.5);
    for(double Yaw:{0.,-90.}){
        const double Full=Hem(39.8,1.,Yaw);
        double Previous=Full;
        for(int Step=59;Step>=0;--Step){
            const double Now=Hem(39.8,Step/60.,Yaw);
            assert(Now<Previous&&Previous-Now<.28);
            if(Step==30)assert(std::abs(Now-Full/2.)<1e-10);
            Previous=Now;
        }
        assert(Previous==0.&&Hem(46.7,0.,Yaw)==0.);
        assert(Hem(39.8,1.,Yaw)==Full);
    }
    // Reverse travel on active time, freezing both pose and wind mid-swing.
    for(int Frame=0;Frame<=72;++Frame){
        const double Time=39.8+Frame/60.,Open=std::abs(Frame-36)/36.;
        const double Before=Hem(Time,Open);
        Hem(Time,1.-Open,-90.);
        assert(Hem(Time,Open)==Before);
    }
}
