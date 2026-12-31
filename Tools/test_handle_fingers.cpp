#include "../Game/Yonderwood/Source/Yonderwood/HandleFingers.h"
#include <cassert>

struct V
{
    double X,Y,Z;
    V operator+(V B)const{return {X+B.X,Y+B.Y,Z+B.Z};}
    V operator-(V B)const{return {X-B.X,Y-B.Y,Z-B.Z};}
    V operator*(double S)const{return {X*S,Y*S,Z*S};}
    double operator|(V B)const{return X*B.X+Y*B.Y+Z*B.Z;}
    V operator^(V B)const{return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double Size()const{return std::sqrt(*this|*this);}
    V GetSafeNormal()const{assert(Size()>1.e-8);return *this*(1./Size());}
};
struct Joint { V Center; double Radius; };

// Sample the same 41 rings of 16 vertices as HandForm::Digit. Keep this
// independent of Unreal so changes to a pose can be checked before baking.
double Sq(double X){return X*X;}
double Ease(double A,double B,double X)
{
    const double U=std::clamp((X-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}

V Center(const Joint (&Bones)[5],double T)
{
    T=std::clamp(T,0.,4.);
    const int I=std::min(3,int(T));
    const double U=T-I;
    const V A=Bones[I].Center,B=Bones[I+1].Center;
    const V Da=(B-Bones[std::max(0,I-1)].Center)*.5;
    const V Db=(Bones[std::min(4,I+2)].Center-A)*.5;
    return A+(B-A)*Ease(0.,1.,U)+Da*(U*Sq(1.-U))-Db*(Sq(U)*(1.-U));
}

V Skin(const Joint (&Bones)[5],V WidthAxis,bool Thumb,double T,double Angle)
{
    const int I=std::min(3,int(T));
    const V Axis=(Center(Bones,T+.012)-Center(Bones,T-.012)).GetSafeNormal();
    const V High=(Axis^WidthAxis).GetSafeNormal(),Across=High^Axis;
    const double Back=std::sin(Angle),Side=std::cos(Angle);
    double R=std::lerp(Bones[I].Radius,Bones[I+1].Radius,Ease(I,I+1,T));
    if(T>3.48)R*=std::sqrt(std::max(.003,1.-Sq((T-3.48)/.52)));
    R+=.094*(std::exp(-Sq((T-2.)*4))+.53*std::exp(-Sq((T-3.)*5)));
    R-=.048*Ease(.04,.82,-Back)*(std::exp(-Sq((T-1.91)*14))+std::exp(-Sq((T-2.94)*15)));
    R+=.046*std::max(0.,-Back)*Ease(2.82,3.52,T);
    const double Root=Thumb?.16*(1.-Ease(1.,2.55,T)):0.;
    const double Waist=.115*std::exp(-Sq((T-1.5)*3.4))+.094*std::exp(-Sq((T-2.5)*3.6));
    const double Tip=Ease(3.,3.45,T);
    const double Free=1.-Ease(3.,3.4,T)*(1.-Ease(0.,.48,Back));
    const double Flat=(.065+.115*Tip)*Sq(std::max(0.,Back));
    const double Width=R*(1.-Free*(Root+Waist+.065*Tip-.11*Sq(Back)));
    const double Height=.94*R*(1.-Free*(Root+.63*Waist+Flat-.1*Sq(Side)));
    return Center(Bones,T)+Across*(Width*Side)+High*(Height*Back);
}

void Check(Farm::HandleFingers::Profile Kind)
{
    using namespace Farm;
    using HandleFingers::Profile;
    constexpr double Pi=3.141592653589793;
    // The renderer reflects baked geometry after generating normals.
    for(double Side:{1.,-1.}){
        auto Mirror=[&](V P){return V{P.X,P.Y*Side,P.Z};};
        const V Bar=HandleGrip::Anchor<V>(Side);
        double PreviousLane=10.;
        V FingerTips[4];
        for(int I=0;I<5;++I){
            Joint Held[5];
            const V Width=HandleFingers::Pose(Held,I,1.,Kind);
            auto Tip=[&](const Joint (&Bones)[5]){return Mirror(Bones[4].Center)-Bar;};
            if(I<4){
                assert(PreviousLane-Tip(Held).Z>1.8);
                PreviousLane=Tip(Held).Z;
                FingerTips[I]=Tip(Held);
            }
            // Midpoint of the final cubic link, where the contact pad is
            // still full. Check the nail faces out and the thumb opposes.
            const V A=Held[3].Center,B=Held[4].Center,C=Held[2].Center;
            const V Pad=Mirror((A+B)*.5+(A-C)*.0625)-Bar;
            const V Out=V{Pad.X,Pad.Y,0.}.GetSafeNormal();
            const V Nail=Mirror(((B-A)^Width).GetSafeNormal());
            assert((Out|Nail)>.82);
            assert(I==4?Out.X<-.73:Out.Y*Side<-.85);
            const double Thickness=.94*((Held[3].Radius+Held[4].Radius)*.5+.046);
            assert(std::abs((Out|Pad)-Thickness-HandleGrip::Radius)<.08);

            // The closest point may be on the middle phalanx. Require the
            // pad itself to bear against the bar as well, on both hands.
            double Gap=10.,PadGap=10.;
            for(int R=0;R<=40;++R)for(int S=0;S<16;++S){
                const V P=Mirror(Skin(Held,Width,I==4,R/10.,S*Pi/8.))-Bar;
                const double Clearance=std::hypot(P.X,P.Y)-HandleGrip::Radius;
                assert(std::isfinite(Clearance));
                Gap=std::min(Gap,Clearance);
                if(R>=32&&R<=36&&S==12)PadGap=std::min(PadGap,Clearance);
            }
            assert(std::abs(Gap)<.08);
            assert(std::abs(PadGap)<.08);

            // Derive the normal at the centre of the actual nail plate.
            auto Plate=[&](int Row,int Column){
                const double F=Row/7.,U=Column/5.;
                const double T=std::lerp(I==4?3.075:3.12,3.8,F)+(.11-.185*F)*Sq(U);
                const V High=((Center(Held,T+.012)-Center(Held,T-.012))^Width).GetSafeNormal();
                return Skin(Held,Width,I==4,T,Pi*.5+U*(I==4?.84:.78))+High*(.024+.038*(1.-Sq(U))+.009*F);
            };
            const V Normal=Mirror(((Plate(4,1)-Plate(4,-1))^(Plate(5,0)-Plate(3,0))).GetSafeNormal());
            assert((Normal|Out)>.90);
            if(I==4){
                // Cup the handle with room for the thumb by the index
                // or middle finger, without folding one tip into another.
                double Separation=10.;
                for(V P:FingerTips)Separation=std::min(Separation,(P-Tip(Held)).Size());
                assert(Separation>1.35&&Separation<2.);
                const V Direction=Mirror((B-A).GetSafeNormal());
                assert(Direction.X>.4&&Direction.Y*Side<-.45);
                if(Kind==Profile::Upright){
                    assert(Tip(Held).Z>3.&&Direction.Z>-.5&&Direction.Z<-.15);
                    assert(Direction.Y*Side<-.7);
                }else if(Kind==Profile::Rung){
                    assert(Tip(Held).Z>2.3&&Tip(Held).Z<2.9);
                }else{
                    assert(Tip(Held).Z>1.6&&Tip(Held).Z<2.2);
                }
            }

            V Last{},LastNail{};
            for(int K=0;K<=120;++K){
                Joint Bones[5];
                const V Axis=HandleFingers::Pose(Bones,I,K/120.,Kind);
                const V PlateNormal=Mirror(((Bones[4].Center-Bones[3].Center)^Axis).GetSafeNormal());
                if(K)assert((PlateNormal|LastNail)>.99);
                LastNail=PlateNormal;
                const V End=Tip(Bones);
                if(K)assert((End-Last).Size()<.22);
                Last=End;
                for(int J=2;J<=4;++J){
                    const V Link=Bones[J].Center-Bones[J-1].Center;
                    assert(std::abs(Link.Size()-(Held[J].Center-Held[J-1].Center).Size())<1.e-8);
                    if(I==4){
                        const V Prior=Bones[J-1].Center-Bones[J-2].Center;
                        assert((Prior.GetSafeNormal()|Link.GetSafeNormal())>.6);
                    }
                    if(I<4&&J>2){
                        const V Prior=Bones[J-1].Center-Bones[J-2].Center;
                        assert((Prior^Link).Z<-.4);
                    }
                }
                if(!K)assert(I==4?End.Z>4.:End.X>5.);
                // The little finger gathers while index and thumb are
                // still opening the gap. The thumb locks down last.
                if(K==90){
                    if(I==3)assert((End-Tip(Held)).Size()<1.e-8);
                    if(I==0||I==4)assert((End-Tip(Held)).Size()>.15);
                }
                if(K==105)assert(((End-Tip(Held)).Size()<1.e-8)==(I<4));
            }
        }
    }
}

int main()
{
    using namespace Farm::HandleFingers;
    for(Profile Kind:{Profile::Bail,Profile::Upright,Profile::Rung})Check(Kind);
    Joint Legacy[5],Bail[5];
    for(int I=0;I<5;++I){
        Pose(Legacy,I,1.);
        Pose(Bail,I,1.,Profile::Bail);
        for(int J=0;J<5;++J)assert((Legacy[J].Center-Bail[J].Center).Size()<1.e-8);
    }
}
