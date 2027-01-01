#pragma once
#include "CanopySpecies.h"
#include <cmath>
#include <cstdint>

namespace Farm::Canopy
{
struct Point3 { double X,Y,Z; };
struct Branch { Point3 From,To; double StartRadius,EndRadius; };
// Wing is the horizontal half-width. Fine sprays grow from the same fixed
// buds as the permanent foliage, so they need no separate support mesh.
struct Spray { Point3 Root,Tip,Wing; unsigned Tint; double Light; bool Fine; };

// Emit a local recipe once, independent of scatter, wind and camera position.
// Fork includes the trunk's lean, measured from ground at the tree's base.
template<class BranchCallback,class SprayCallback>
void Crown(const Profile& P,std::uint32_t Seed,Point3 Fork,BranchCallback Limb,SprayCallback Leaf)
{
    auto Random=[&](double Low,double High){
        Seed=1664525u*Seed+1013904223u;
        return Low+(High-Low)*double(Seed>>8)/16777216.;
    };
    auto Offset=[](Point3 Base,double Angle,double Reach,double Rise){
        return Point3{Base.X+Reach*std::cos(Angle),Base.Y+Reach*std::sin(Angle),Base.Z+Rise};
    };
    auto Fan=[&](Point3 Bud,double Angle,double Reach,double Rise,double Width,bool Fine){
        Point3 Tip=Offset(Bud,Angle,Reach,Rise);
        // Allow for the downward fold at the outer edge and a little breeze.
        const double Floor=235.+.12*Width;
        if(Tip.Z<Floor)Tip.Z=Floor;
        Point3 Wing{-Width*std::sin(Angle),Width*std::cos(Angle),0};
        const bool Bright=Fine || Random(0,1)<(Rise<0 ? .55 : .28);
        const double Light=Random(.93,1.26)+(Rise<0 ? .14 : 0);
        Leaf(Spray{Bud,Tip,Wing,Bright ? P.Tip : P.Leaf,Light,Fine});
    };

    const double Phase=Random(0,6.283185307);
    for(int I=0;I<P.Branches;++I){
        const double A=Phase+I*P.Turn+Random(-.18,.18);
        const double T=double(I)/P.Branches;
        if(P.Kind==Species::Pine){
            // Spiral up the leader. Low whorls sweep down and the last turn
            // points up. Short pines keep their whorls above the path.
            const double Low=.32*P.Height>265 ? .32*P.Height : 265;
            const double Z=Low+(Fork.Z-Low)*T;
            const Point3 Start{Fork.X*Z/Fork.Z,Fork.Y*Z/Fork.Z,Z};
            const double Scale=1.-.67*T;
            const double Length=P.Clump*Scale*1.08;
            const double Reach=P.Radius*Scale*Random(.45,.68);
            const Point3 Bud=Offset(Start,A,Reach,Length*(.31*T-.25));
            Limb(Branch{Start,Bud,.006*P.Height*Scale,.002*P.Height*Scale});
            for(int J=-1;J<=1;++J){
                if(J==1 && Random(0,1)>P.Density)continue;
                const double Angle=A+J*Random(.48,.95);
                const double Rise=Length*Random(-1.48,-.58);
                const double Width=Length*Random(.48,.74);
                Fan(Bud,Angle,Length*(J==0 ? 1.26 : .94),Rise,Width,J==1);
            }
            // A rising inner spray bridges the bough and the leader. Keep
            // the lower trunk visible and gather needles toward the spire.
            const double Inward=A+3.141592654+Random(-.28,.28);
            Fan(Bud,Inward,Reach*.34,Length*Random(1.02,1.68),Length*.48,false);
            if(T>=.36){
                const double Upright=A+Random(-.5,.5);
                Fan(Bud,Upright,Length*.36,Length*Random(1.37,2.1),Length*.49,false);
            }
            continue;
        }

        const bool Willow=P.Kind==Species::Willow;
        const bool Oak=P.Kind==Species::Oak;
        // Long low scaffolds alternate with shorter uprights. Keep a bare
        // run before the first twig so the fork reads against the sky.
        const double Spread=P.Radius*Random(.58,.78)*(1.-.56*T*T);
        const double Base=Willow ? .56 : .38;
        const double Rise=(P.Height-Fork.Z)*(Base+(.85-Base)*T+Random(-.06,.06));
        // A leaning willow forks below the standing eye. Rise steeply
        // through head height before reaching over the path.
        const double JointReach=Willow && Fork.Z<200 ? .14 : .49;
        Point3 Joint=Offset(Fork,A+Random(-.36,.36),Spread*JointReach,Rise*(Willow?.63:.31));
        if(Willow && Joint.Z<230.)Joint.Z=230.;
        const Point3 End=Offset(Fork,A,Spread,Rise);
        Limb(Branch{Fork,Joint,P.ForkRadius*(Willow?.96:.71),P.ForkRadius*.46});
        Limb(Branch{Joint,End,P.ForkRadius*.46,P.ForkRadius*.22});
        const int Twigs=Oak||Willow ? 5 : 3;
        const int Fans=Willow ? 7 : Oak ? 6 : 5;
        for(int J=0;J<Twigs;++J){
            const double B=A+J*P.Turn+Random(-.27,.27);
            const double Length=P.Clump*Random(.7,1.18);
            const double Lift=Length*Random(-.27,.76);
            Point3 Bud=Offset(End,B,Length*.81,Lift);
            if(Bud.Z<245.)Bud.Z=245.;
            Limb(Branch{End,Bud,P.ForkRadius*.19,P.ForkRadius*.064});
            for(int K=0;K<Fans;++K){
                const bool Fine=K>=Fans-2;
                if(Fine && Random(0,1)>P.Density)continue;
                const double Angle=B+K*P.Turn+Random(-.35,.35);
                const double Span=Length*Random(.79,1.37)*(Fine ? .66 : 1.)*(Oak ? .77 : 1.);
                const bool Pendant=Willow && K>=2;
                const double Drop=Pendant ? Random(-2.92,-1.28) : Random(-.62,.79);
                const double Width=Span*(Pendant ? Random(.14,.29) : Random(.32,.62));
                Fan(Bud,Angle,Span*(Pendant ? .45 : 1.),Span*Drop,Width,Fine);
            }
        }
    }
}
}
