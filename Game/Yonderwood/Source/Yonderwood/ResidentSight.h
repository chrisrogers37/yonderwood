#pragma once
#include <algorithm>
#include <cmath>
#include <utility>

namespace Farm
{
// Positions in cm. Convert to stall axes once per query, without rotating
// the world-space target needed by the resident's existing pose.
struct ResidentSight
{
    struct Point
    {
        double X=0,Y=0,Z=0;
        bool Valid() const {return std::isfinite(X)&&std::isfinite(Y)&&std::isfinite(Z);}
    };

    // A closed, opaque volume in local coordinates, separate from foot collision.
    struct Box
    {
        Point Low,High;

        bool Valid() const
        {
            return Low.Valid() && High.Valid() &&
                   Low.X<=High.X && Low.Y<=High.Y && Low.Z<=High.Z;
        }

        bool Intersects(Point A,Point B) const
        {
            double Begin=0,End=1;
            auto Clip=[&](double From,double To,double Lo,double Hi){
                // Tolerate roundoff on a shared edge after world rotation.
                Lo-=1.e-8;
                Hi+=1.e-8;
                if(From==To)return From>=Lo && From<=Hi;
                double L=(Lo-From)/(To-From),H=(Hi-From)/(To-From);
                if(L>H)std::swap(L,H);
                Begin=std::max(Begin,L);
                End=std::min(End,H);
                return Begin<=End;
            };
            return Clip(A.X,B.X,Low.X,High.X) && Clip(A.Y,B.Y,Low.Y,High.Y)
                && Clip(A.Z,B.Z,Low.Z,High.Z);
        }
    };

    enum class Result { Unknown, OutsideCone, Blocked, Clear };
    struct View
    {
        Point Target{}; // Visitor eye relative to Origin, still in world axes.
        double Distance=-1; // Horizontal distance to anchor, including behind the resident.
        Result State=Result::Unknown;
        int Blocker=-1;
    };

    Point Origin{};
    double ForwardX=0,ForwardY=0;
    Point Eye{}; // Local +X forward, +Y right, +Z up. Independent of the animated head.

    View Observe(Point Visitor,const Box* Boxes=nullptr,int Count=0) const
    {
        const Point D{Visitor.X-Origin.X,Visitor.Y-Origin.Y,Visitor.Z-Origin.Z};
        const double Length=std::hypot(ForwardX,ForwardY);
        if(!D.Valid() || !Eye.Valid() || !std::isfinite(Length) || Length<=0 ||
           Count<0 || (Count>0 && !Boxes))return {};
        const double C=ForwardX/Length,S=ForwardY/Length;
        const Point End{C*D.X+S*D.Y,-S*D.X+C*D.Y,D.Z};
        const double Range=std::hypot(D.X,D.Y);
        const double X=End.X-Eye.X,Y=End.Y-Eye.Y;
        const double Span=std::hypot(X,Y);
        if(!End.Valid() || !std::isfinite(Range) || !std::isfinite(Span))return {};
        // Report a physical blocker even when the visitor is also behind us.
        for(int I=0;I<Count;++I){
            if(!Boxes[I].Valid())return {};
            if(Boxes[I].Intersects(Eye,End))return {D,Range,Result::Blocked,I};
        }
        constexpr double ConeCosine=.42261826174069944; // 65 degrees.
        if(Span<=1.e-8 || X+1.e-8<Span*ConeCosine)return {D,Range,Result::OutsideCone};
        return {D,Range,Result::Clear};
    }
};
}
