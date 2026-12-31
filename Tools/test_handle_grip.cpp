#include "../Game/Yonderwood/Source/Yonderwood/HandleGrip.h"
#include "../Game/Yonderwood/Source/Yonderwood/BucketMotion.h"
#include <cassert>
#include <cmath>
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
    V GetSafeNormal()const{return Size()>1.e-4?*this*(1./Size()):V{};}
};
namespace Grip=Farm::HandleGrip;
constexpr double Rad=3.141592653589793/180.;

void Check(Grip::Pose<V> G,V Pad,double Side)
{
    const V Anchor=Grip::Anchor<V>(Side);
    assert(Anchor.X==3.65&&Anchor.Y==-3.1*Side&&Anchor.Z==0.);
    assert((G.Palm+G.Forward*Anchor.X+G.Back*Anchor.Y-Pad).Size()<1.e-8);
    assert(std::abs(G.Forward.Size()-1.)<1.e-8);
    assert(std::abs(G.Back.Size()-1.)<1.e-8);
    assert(std::abs(G.Back|G.Forward)<1.e-8);
}

double Bend(Grip::Pose<V> G,double Load)
{
    const V Wrist=G.Palm-G.Forward*6.;
    const V Target=V{-12.,41.+4.*Load,-53.+5.*Load}-Wrist;
    return std::acos(std::clamp(-(Target.GetSafeNormal()|G.Forward),-1.,1.))/Rad;
}

// Sample the two ends of the garden sweep at both camera pitch limits.
// Rotate the actual 12 cm stalk in WateringTin.h with ShowCanMotion's turn.
void GardenTurn(double Across,double Sweep,double Brace)
{
    Grip::Pose<V> Last{};
    for(int I=0;I<=100;++I){
        const double Pour=I*.01;
        const double P=(3.*Pour+Brace*(1.-Pour))*Rad;
        const double Y=(28.+15.*Across)*Pour*Rad,R=-(29.+5.*Sweep)*Pour*Rad;
        const V X{std::cos(P)*std::cos(Y),std::cos(P)*std::sin(Y),std::sin(P)};
        const V Right{-std::sin(Y),std::cos(Y),0.},Up=X^Right;
        const V Side=Right*std::cos(R)-Up*std::sin(R);
        const V Axis=Right*std::sin(R)+Up*std::cos(R);
        const V Base{62.+5.*Pour,15.+(16.+12.*Across)*Pour,-30.+35.*Pour-2.*(1.-Pour)};
        const V Pad=Base-X*4.+Side*19.+Axis*12.;
        const auto G=Grip::Upright(Pad,Axis);
        Check(G,Pad,1.);
        const V Row=G.Forward^G.Back;
        // The row stays on the screen line. Hold some depth even at full
        // tilt so the upper and lower fingers don't twist off the stalk.
        assert(std::abs(Row|(Pad^Axis).GetSafeNormal())<1.e-8);
        assert((Row|Axis)>.8);
        assert(Bend(G,.65)<30.);
        if(I==100)assert(Bend(G,.65)<24.);
        const auto Reversed=Grip::Upright(Pad,Axis*(-1.));
        assert((G.Palm-Reversed.Palm).Size()<1.e-8);
        if(I){
            assert((G.Forward|Last.Forward)>std::cos(2.*Rad));
            assert((G.Back|Last.Back)>std::cos(2.*Rad));
        }
        Last=G;
    }
}

void LiftAndLower(double YardYaw,double Height)
{
    // Both the front pickup (vertical on screen) and the far-side pickup
    // turn towards the same carry. Replay the motion in both directions.
    const V Yard{180.,0.,Height},Carry{60.,26.,-8.6};
    Farm::BucketMotion Motion;
    Motion.Pickup(0.);
    Grip::Pose<V> Last{};
    for(int I=0;I<=124;++I){
        const auto F=Motion.At(std::min(I,124-I)*.01,false);
        const double T=F.PickupBlend(Yard.X,Carry.X);
        const V Rod=Yard+(Carry-Yard)*T+V{0.,0.,11.*F.Settle};
        const V Start{57.,34.,-48.};
        const V Hand=Start+(Rod.GetSafeNormal()*std::min(89.,Rod.Size())-Start)*F.Approach;
        const double A=(8.+(YardYaw-8.)*F.Ground)*Rad;
        const double Pitch=(32.+10.*F.Ground)*Rad;
        const V Bar{std::sin(A)*std::cos(Pitch),std::cos(A),std::sin(A)*std::sin(Pitch)};
        const auto G=Grip::Pail(Hand,Bar,F.Ground);
        Check(G,Hand,1.);
        assert(Bend(G,.22)<25.);
        if(I){
            assert((G.Forward|Last.Forward)>.994);
            assert((G.Back|Last.Back)>std::cos(8.*Rad));
        }
        Last=G;
    }
}

int main()
{
    static_assert(Grip::Radius==1.5);
    // The same rung from both hands. Reversing its endpoints changes nothing.
    for(double Side:{1.,-1.}){
        for(double Height:{-49.,-15.,18.,39.}){
            const V Pad{69.,18.*Side,Height};
            const auto G=Grip::Solve(Pad,V{0.,1.,0.},Side);
            Check(G,Pad,Side);
            assert(G.Forward.X>0.&&G.Back.Z*Side>0.);
            assert(std::abs((G.Forward^G.Back).Y+Side)<1.e-8);
            const auto Reversed=Grip::Solve(Pad,V{0.,-2.,0.},Side);
            assert((G.Palm-Reversed.Palm).Size()<1.e-8);
        }
    }
    // The eye starts turning away just before the last hand releases.
    // Keep both palms wrapped on the timber as it leaves screen horizontal.
    for(double Side:{1.,-1.}){
        const V Pad{81.,18.*Side,-32.};
        V LastBack{};
        for(int I=0;I<=10;++I){
            const double Turn=I*.5*Rad,Pitch=-9.*Rad;
            const V Axis{std::sin(Turn)*std::cos(Pitch),-std::cos(Turn),-std::sin(Turn)*std::sin(Pitch)};
            const auto G=Grip::Solve(Pad,Axis,Side);
            Check(G,Pad,Side);
            assert(((G.Forward^G.Back)|Axis)*Side>.99999);
            if(I)assert((G.Back|LastBack)>.999);
            LastBack=G.Back;
        }
    }
    for(double Brace:{-18.,21.})
        for(double Across:{-1.,1.})
            for(double Sweep:{0.,1.})GardenTurn(Across,Sweep,Brace);
    // Rotate the garden can from upright through its side pour and lake roll.
    const V Tin{60.,34.,-19.};
    V Last{};
    for(int I=-50;I<=50;++I){
        const double A=I*Rad;
        const V Bar{0.,std::sin(A),std::cos(A)};
        const auto G=Grip::Upright(Tin,Bar);
        Check(G,Tin,1.);
        assert(((G.Forward^G.Back)|Bar)>.99999);
        if(I>-50)assert((G.Back|Last)>.998);
        Last=G.Back;
    }
    // Combined yaw, pitch and roll at the lake scoop.
    const V Dipped{72.81,11.48,3.29},Shaft{-.65,-.72,.25};
    const auto Scoop=Grip::Upright(Dipped,Shaft);
    Check(Scoop,Dipped,1.);
    assert(((Scoop.Forward^Scoop.Back)|Shaft.GetSafeNormal())>.99999);
    // A high sideways garden pour can put the rod almost in line with the
    // forearm. Preserve the screen line instead of forcing the wrist back.
    const V High{58.,48.,6.},Tilted{.56,-.26,.79};
    const auto Pour=Grip::Upright(High,Tilted);
    Check(Pour,High,1.);
    assert(Bend(Pour,.3)<25.);
    assert(std::abs((Pour.Forward^Pour.Back)|(High^Tilted).GetSafeNormal())<1.e-8);
    // Sweep the lifted pail through all camera brace angles. The old fixed
    // wrist pitch left a pronounced kink while the pins turned under the bail.
    double Peak=0.;
    for(int I=-18;I<=32;++I){
        const double A=I*Rad,T=31.*Rad;
        const V Bar{std::cos(A)*std::sin(T),std::cos(T),std::sin(A)*std::sin(T)};
        const V Pad{60.,16.,11.};
        const auto G=Grip::Pail(Pad,Bar,0.);
        Check(G,Pad,1.);
        assert(((G.Forward^G.Back)|Bar)<-.99999);
        Peak=std::max(Peak,Bend(G,.5));
        if(I>-18)assert((G.Back|Last)>.998);
        Last=G.Back;
    }
    std::printf("Peak wrist bend during the raised pour %.2f degrees\n",Peak);
    assert(Peak<22.);
    // A yard pail can be two metres away. Match its image at arm's length.
    const V Hand{88.,0.,4.},YardAxis{.743,0.,.669};
    auto Pickup=Grip::Pail(Hand,YardAxis,1.);
    Check(Pickup,Hand,1.);
    assert(std::abs((Pickup.Forward^Pickup.Back)|(Hand^YardAxis).GetSafeNormal())<1.e-8);
    assert(Bend(Pickup,.22)<8.);
    LiftAndLower(90.,8.);
    LiftAndLower(90.,-6.);
    LiftAndLower(8.,-6.);
    for(double A:{-82.,-60.,-40.,-20.,0.,25.,45.,80.,97.})LiftAndLower(A,-6.);
    // Pass through end-on as the camera turns, including both vertical poles.
    for(double P:{0.,.5,1.}){
        for(V Pad:{V{74.,0.,0.},V{0.,0.,70.},V{0.,0.,-70.},V{0.,0.,0.}}){
            for(int I=-180;I<=180;++I){
                const double A=I*Rad;
                const V Bar{std::cos(A),std::sin(A),0.};
                const auto G=Grip::Pail(Pad,Bar,P);
                Check(G,Pad,1.);
                assert((Grip::Solve(Pad,Bar).Palm-Grip::Solve(Pad,Bar*(-1.)).Palm).Size()<1.e-8);
                if(I>-180)assert((G.Back|Last)>.97);
                Last=G.Back;
            }
        }
    }
}
