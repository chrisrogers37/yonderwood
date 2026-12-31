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

int main()
{
    using namespace Farm;
    // The renderer reflects baked geometry after generating normals.
    for(double Side:{1.,-1.}){
        auto Mirror=[&](V P){return V{P.X,P.Y*Side,P.Z};};
        const V Bar=HandleGrip::Anchor<V>(Side);
        double PreviousLane=10.;
        for(int I=0;I<5;++I){
            Joint Held[5];
            V Width=HandleFingers::Pose(Held,I,1.);
            auto Tip=[&](const Joint (&Bones)[5]){return Mirror(Bones[4].Center)-Bar;};
            if(I<4){
                assert(PreviousLane-Tip(Held).Z>1.8);
                PreviousLane=Tip(Held).Z;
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

            V Last{};
            for(int K=0;K<=120;++K){
                Joint Bones[5];
                HandleFingers::Pose(Bones,I,K/120.);
                const V End=Tip(Bones);
                if(K)assert((End-Last).Size()<.22);
                Last=End;
                for(int J=2;J<=4;++J){
                    const V Link=Bones[J].Center-Bones[J-1].Center;
                    assert(std::abs(Link.Size()-(Held[J].Center-Held[J-1].Center).Size())<1.e-8);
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
