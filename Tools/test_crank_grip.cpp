#include "../Game/Yonderwood/Source/Yonderwood/VillageSound.h"
#include "../Game/Yonderwood/Source/Yonderwood/CrankGrip.h"
#include <cassert>
#include <cstdio>

struct V
{
    double X,Y,Z;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(double S)const{return {X*S,Y*S,Z*S};}
    double operator|(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    V operator^(V B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double Size()const{return std::sqrt(*this|*this);}
    V GetSafeNormal()const{return Size()>1.e-8?*this*(1./Size()):V{};}
    V GetClampedToMaxSize(double M)const{return Size()>M?GetSafeNormal()*M:*this;}
};
constexpr double Radians=3.141592653589793/180.;

// Match the right handle rig's elbow target and wrist pivot in Arms.cpp.
double Bend(V Palm,V Forward,double Load)
{
    const V Wrist=Palm-Forward*6.;
    const V Target=V{-12.,41.+4.*Load,-53.+5.*Load}-Wrist;
    const double Along=Target|Forward;
    const double Across=(Target-Forward*Along).Size();
    return std::atan2(Across,std::max(-Along,.58*Across+1.))/Radians;
}

void Sweep(bool Positive)
{
    // Both cameras from village_motion, with the same shaft lift as ShowWell.
    const double Pitch=(Positive?-17.:-21.)*Radians,Yaw=(Positive?-131.:110.)*Radians;
    const V Eye=Positive?V{-13698.,13.,-389.}:V{-13710.,-167.,-389.};
    const V X{std::cos(Pitch)*std::cos(Yaw),std::cos(Pitch)*std::sin(Yaw),std::sin(Pitch)};
    const V Y{-std::sin(Yaw),std::cos(Yaw),0.},Z=X^Y;
    auto Local=[&](V World){return V{World|X,World|Y,World|Z};};
    const V Axis=Local({1.,0.,0.});
    double Peak=0.;
    Farm::CrankGrip::Pose<V> Previous{};
    for(int I=0;I<=192;++I){
        const double Age=I/240.,Angle=450.*Radians*Farm::Windlass::Lift(Age);
        const V Pin=Local(V{-13751.,-74.+37.*std::sin(Angle),-401.-37.*std::cos(Angle)}-Eye);
        const auto G=Farm::CrankGrip::Solve(Age,Positive,Pin,Axis);
        const V Pad=G.Palm+G.Forward*3.65-G.Back*3.1;
        const V GripAxis=G.Forward^G.Back;
        assert(std::abs(GripAxis.Size()-1.)<1.e-8);
        assert(G.Load>=0.&&G.Load<=G.Curl&&G.Curl<=1.);
        if(Age<=.11||Age>=.65)assert(G.Curl==0.);
        if(Age<=.2||Age>=.57)assert(G.Load==0.);
        if(Age>=.25&&Age<=.49)assert(G.Curl>=.98);
        if(Age>=.36&&Age<=.45)assert(G.Load>.55);
        if(Age>=.2&&Age<=.53){
            assert((Pad.GetSafeNormal()-Pin.GetSafeNormal()).Size()<1.e-8);
            assert(std::abs(GripAxis|(Pin^Axis).GetSafeNormal())<1.e-8);
        }
        if(I==0||I==192)assert(G.Reach==0.);
        if(I){
            assert((Previous.Palm-G.Palm).Size()<2.);
            assert((Previous.Forward|G.Forward)>.998);
            assert((Previous.Back|G.Back)>.998);
        }
        Peak=std::max(Peak,Bend(G.Palm,G.Forward,G.Load));
        Previous=G;
    }
    std::printf("Peak wrist bend from %cY %.2f degrees\n",Positive?'+':'-',Peak);
    assert(Peak<22.);
}

int main()
{
    Sweep(true);
    Sweep(false);
    // Turn away with the handle, including a complete turn behind the eye.
    for(int I=-180;I<=180;++I){
        const double A=I*Radians;
        const V Pin{90.*std::cos(A),90.*std::sin(A),0.};
        const auto G=Farm::CrankGrip::Solve(.35,true,Pin,V{-std::sin(A),std::cos(A),0.});
        assert(G.Back.Z>.5&&G.Forward.X>0.);
        if(std::abs(I)>=60)assert(G.Reach==0.&&G.Curl==0.&&G.Load==0.);
    }
    // The same shaft described from the opposite endpoint retains the
    // chosen approach and the exact same hand pose.
    const V Pin{73.,9.,-13.},Axis{.6,.8,0.};
    const auto A=Farm::CrankGrip::Solve(.35,true,Pin,Axis);
    const auto B=Farm::CrankGrip::Solve(.35,false,Pin,Axis*(-1.));
    assert((A.Palm-B.Palm).Size()<1.e-8&&(A.Back-B.Back).Size()<1.e-8);
    // Step across the end of the pin without swapping the original grip.
    V Last{};
    for(int I=-100;I<=100;++I){
        const V Pin{70.,double(I)*.5,-20.};
        const auto G=Farm::CrankGrip::Solve(.35,true,Pin,V{1.,0.,0.});
        assert(G.Back.Z>.5);
        if(I>-100)assert((Last|G.Back)>.998);
        Last=G.Back;
    }
}
