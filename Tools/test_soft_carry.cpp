#include "../Game/Yonderwood/Source/Yonderwood/SoftCarry.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

using Farm::BlanketFold;
using Farm::CarryResponse;
using namespace Farm::SoftCarry;

static void CheckBend()
{
    BlanketFold Fold;
    Fold.Advance(.05,0.,0.,false);
    for(double Across:{-1.,1.})for(double Along:{-1.,1.}){
        const Cloth C{0.,0.,Across,Along};
        for(double Side:{-1.,1.}){
            const auto Palm=C.Drape(Fold,Side*22.,8.);
            assert(Palm.Drop==0.&&Palm.Dx==0.&&Palm.Dy==0.);
        }
        // Check the normal against finite differences through centre, lip and ends.
        auto At=[&](double X,double Y){return C.Drape(Fold,X,Y).Drop;};
        for(double X:{-28.4,-19.,0.,10.,24.})for(double Y:{-19.5,8.,18.8}){
            const auto B=C.Drape(Fold,X,Y);
            constexpr double H=.0001;
            assert(std::abs(B.Dx-(At(X+H,Y)-At(X-H,Y))/(2.*H))<1.e-7);
            assert(std::abs(B.Dy-(At(X,Y+H)-At(X,Y-H))/(2.*H))<1.e-7);
            if(std::abs(X)>22.)assert(B.Drop==Fold.Drape(X,Y).Drop);
        }
    }
}

static void TurnAndStop(int Hz)
{
    CarryResponse State;
    BlanketFold Fold;
    WoolStep(State,{0.,0.,0.,0.},false,false,true);
    Cloth Mesh{};
    bool Bent=false;
    int LastUpdate=0;
    for(int I=1;I<=5*Hz;++I){
        const double T=double(I)/Hz;
        const double Yaw=180.*std::clamp(T-1.,0.,1.);
        const CarryResponse::Sample Now{T,0.,0.,Yaw};
        const double Active=WoolStep(State,Now,false,T>.38,T<=.38);
        const bool Changed=Fold.Advance(Active,std::max(0.,.85-T),0.,false);
        const auto Flow=FoldPose(State,Fold.Draw,{0.,1.,-1.,0.});
        if(Changed||Flow.BendChanged(Mesh)){
            Mesh=Flow;
            LastUpdate=I;
            if(!Changed&&Mesh.Across<-.5)Bent=true;
        }
        if(T>1.)assert(!Changed); // the bend must animate even without a stride
        if(I==2*Hz){
            assert(Mesh.Across<-.99);
            const double Pause=WoolStep(State,Now,false,true,false);
            assert(!Fold.Advance(Pause,.85,200.,true));
            for(double Sign:{-1.,1.}){
                const auto C=FoldPose(State,Fold.Draw,{0.,Sign,-Sign,0.});
                assert(C.Right==Flow.Right);
                const double Diff=.46*(C.Drape(Fold,10.,8.).Drop-C.Drape(Fold,-10.,8.).Drop);
                assert(Sign*Diff<-.50&&Sign*Diff>-.54);
            }
        }
    }
    assert(Bent&&LastUpdate<5*Hz);
    assert(Mesh.Across==0.&&Mesh.Along==0.);
    assert(std::abs(.46*Mesh.Drape(Fold,0.,8.).Drop-1.909)<1.e-8);
}

static void CheckOwnership()
{
    CarryResponse State;
    WoolStep(State,{0.,0.,0.,0.},false,false,true);
    WoolStep(State,{.05,16.,0.,0.},false,false,true);
    assert(State.Current().Forward==0.);
    WoolStep(State,{.10,32.,0.,0.},false,true,false);
    const auto Lift=FoldPose(State,.5,{0.,1.,-1.,0.});
    assert(Lift.Forward<0.&&Lift.Forward==.5*State.Current().Forward&&Lift.Along>0.);
    WoolStep(State,{.15,48.,0.,0.},false,false,false); // inspection breaks the hold
    assert(State.Current().Forward==0.);
    assert(WoolStep(State,{.20,64.,0.,0.},false,true,false)==0.);
    State.Advance(1,{.25,80.,0.,0.},{1.,0.});
    State.Advance(1,{.30,96.,0.,0.},{1.,0.});
    const auto Pail=State.Current();
    WoolStep(State,{.35,96.,0.,0.},true,false,false);
    assert(Pail.Forward<0.&&State.Current().Forward==Pail.Forward);
}

static void CheckInspection()
{
    CarryResponse State;
    BlanketFold Fold;
    WoolStep(State,{0.,0.,0.,0.},false,true,false);
    const double Dt=WoolStep(State,{.05,16.,0.,0.},false,true,false);
    AdvanceFold(Fold,Dt,false,.25,16.,true);
    assert(Fold.Draw>0.&&Fold.Draw<1.&&Fold.Sway!=0.);
    WoolStep(State,{.10,32.,0.,0.},false,false,false);
    const CarryResponse::Sample Resume{.6,180.,0.,140.};
    const double Seed=WoolStep(State,Resume,false,true,false);
    assert(Seed==0.&&State.Current().Forward==0.&&State.Current().Right==0.);
    assert(AdvanceFold(Fold,Seed,true,0.,180.,true));
    assert(Fold.Draw==1.&&Fold.Bob==0.&&Fold.Sway==0.);
    assert(Fold.Drape(0.,8.).Drop==4.15);
    assert(!AdvanceFold(Fold,WoolStep(State,Resume,false,true,false),false,.47,99.,true));
    assert(Fold.Draw==1.&&Fold.Drape(0.,8.).Drop==4.15);
}

static void CheckReturn(int Hz)
{
    constexpr double Press=4.9,Contact=Press+Landing;
    assert(!Returning(Press,-1.)&&!Returning(Press-.01,Contact));
    assert(Returning(Press,Contact)&&ReturnTouch(Press,Contact)==0.);
    assert(Returning(Contact,Contact)&&ReturnTouch(Contact,Contact)==.47);
    assert(Returning(Press+.85,Contact)&&!Returning(Press+.851,Contact));
    assert(std::abs(ReturnTouch(Press+.85,Contact)-.85)<1.e-12);
    assert(ReturnWeight(1.,100.)==1.);
    assert(ReturnWeight(-1.,-90.)==0.&&ReturnWeight(1.,20.)==0.);
    // From (960,-1440) facing east at -34 degrees the long axis points
    // straight away. Both grips must still travel to the centred shelf.
    const double Range=(1100.-960.)/std::cos(34.*std::acos(-1.)/180.);
    const double Weight=ReturnWeight(1.,Range);
    assert(Weight==1.);
    CarryResponse State;
    BlanketFold Fold;
    WoolStep(State,{Press,0.,0.,0.},false,true,false);
    AdvanceFold(Fold,0.,true,0.,0.,false);
    double Last=1.;
    bool Landed=false;
    for(int I=1;I<=Hz;++I){
        const double T=Press+double(I)/Hz;
        if(!Returning(T,Contact))break;
        const double Touch=ReturnTouch(T,Contact);
        const bool Holding=T<Contact;
        const CarryResponse::Sample Now{T,0.,0.,90.*(T-Press)};
        const double Active=WoolStep(State,Now,false,Holding,!Holding);
        AdvanceFold(Fold,Active,false,Touch,0.,false);
        assert(Fold.Draw<=Last);
        Last=Fold.Draw;
        const double Height=ShelfThickness(T,Contact);
        if(Holding){
            assert(Height==1.&&BlanketFold::Reach(Touch)==1.);
        }else{
            if(!Landed)assert(Height<1.&&T-Contact<=1./Hz+1.e-10);
            Landed=true;
            assert(Fold.Draw==0.&&Fold.Drape(0.,8.).Drop==0.);
        }
        const auto Pose=FoldPose(State,Fold.Draw,{0.,1.,-1.,0.});
        for(double Side:{-1.,1.}){
            const auto Grip=Pose.Drape(Fold,Side*22.,8.);
            assert(Grip.Drop==0.&&Grip.Dx==0.&&Grip.Dy==0.);
        }
        // Paused redraw with perturbed inputs must preserve both mesh and pose.
        const double Frozen=WoolStep(State,Now,false,Holding,!Holding);
        assert(Frozen==0.&&!AdvanceFold(Fold,Frozen,false,.1,120.,true));
        assert(Fold.Draw==Last&&FoldPose(State,Fold.Draw,{0.,1.,-1.,0.}).Right==Pose.Right);
        assert(ReturnTouch(T,Contact)==Touch&&ShelfThickness(T,Contact)==Height);
    }
    assert(Landed);
}

int main()
{
    CheckBend();
    CheckOwnership();
    CheckInspection();
    for(int Hz:{15,20,30,60,90,120,144,240}){
        TurnAndStop(Hz);
        CheckReturn(Hz);
        double Previous=1.;
        for(int I=0;I<=Hz;++I){
            const double Touch=ReturnTouch(double(I)/Hz,Landing);
            const double Projection=ArmProjection(Touch,.4,1.);
            assert(Projection>0.&&Projection<=Previous);
            assert(ArmProjection(Touch,.4,0.)==1.&&ArmProjection(Touch,1.,1.)==1.);
            if(Touch>=.4)assert(std::abs(Projection-.4)<1.e-12);
            Previous=Projection;
        }
        assert(Previous==.4);
        double Last=ShelfThickness(5.,5.);
        assert(Last==.925);
        for(int I=1;I<=Hz;++I){
            const double Scale=ShelfThickness(5.+double(I)/Hz,5.);
            assert(Scale>=Last&&Scale<=1.);
            Last=Scale;
        }
        assert(Last==1.);
    }
    assert(ShelfThickness(5.1,-1.)==1.&&ShelfThickness(4.9,5.)==1.);
    assert(std::abs(ShelfThickness(5.12,5.)-.9625)<1.e-12);
}
