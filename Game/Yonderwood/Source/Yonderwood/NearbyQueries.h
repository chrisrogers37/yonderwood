#pragma once

#include "FootingPath.h"
#include "NearbyBells.h"
#include "NearbySupport.h"
#include "NearbyTarget.h"
#include "PlaceDefinition.h"
#include <unordered_map>

namespace Farm::Nearby
{
// In the place definition +X points out toward the visitor. In the narrow
// cone check +X points from the visitor to the hand contact.
inline Target BellTarget(const Places::Frame& place,const Places::Instance& bell)
{
    return {{place.World(bell.At),std::remainder(place.Heading(bell.Yaw)+180.,360.)}};
}

inline Box SweptBox(Footing::XY from,Footing::XY to,double radius)
{
    return {std::min(from.X,to.X)-radius,std::min(from.Y,to.Y)-radius,
            std::max(from.X,to.X)+radius,std::max(from.Y,to.Y)+radius};
}

// Keep the exact narrow phase used by the controller. A box beside the
// middle of the move may be absent from the destination cell.
inline bool ClearPath(const Index& index,Footing::XY from,Footing::XY to,double radius)
{
    bool clear=true;
    const bool supported=index.Visit(SweptBox(from,to,radius),[&](Handle,const Box& box){
        if(clear)clear=FootingPath::ClearsBox(from,to,{box.MinX,box.MinY},{box.MaxX,box.MaxY},radius);
    });
    return supported && clear;
}

// Keep the registration as well as the qualified name. An old aim must not
// activate a replacement that happens to have the same name.
struct Hit
{
    std::string Id;
    Handle Registration=0;
    Places::Vec Spot{};
    double Score=0.;
    explicit operator bool() const {return Registration!=0;}
};

class Queries
{
    struct Bell {std::string Id; Target Socket;};
    struct Screen {Places::Frame Pose; Places::Vec Half;};
    Index Terrain, Targets, Screens;
    std::unordered_map<Handle,Patch> Patches;
    std::unordered_map<Handle,Bell> Fixtures;
    std::unordered_map<std::string,Handle> ByName;
    std::unordered_map<Handle,Screen> Solids;
    Bells State;

    bool Live(const Hit& hit) const
    {
        const auto it=ByName.find(hit.Id);
        return it!=ByName.end() && it->second==hit.Registration;
    }

    bool Hidden(Places::Vec eye,Places::Vec spot) const
    {
        bool hidden=false;
        Screens.Visit({std::min(eye.X,spot.X),std::min(eye.Y,spot.Y),
                       std::max(eye.X,spot.X),std::max(eye.Y,spot.Y)},
            [&](Handle key,const Box&){
                const auto& wall=Solids.find(key)->second;
                if(!hidden)hidden=Occludes(eye,spot,wall.Pose,wall.Half);
            });
        return hidden;
    }

public:
    Handle AddPatch(const Patch& patch)
    {
        if(!patch.Pose.Valid() || !(patch.Local.MinX<=patch.Local.MaxX &&
            patch.Local.MinY<=patch.Local.MaxY))return 0;
        const auto key=Terrain.Insert(patch.WorldBounds());
        if(key)Patches.emplace(key,patch);
        return key;
    }

    bool RemovePatch(Handle key){return Terrain.Erase(key) && Patches.erase(key)!=0;}

    std::optional<Surface> Ground(double x,double y,std::size_t* count=nullptr) const
    {
        std::optional<Surface> best;
        int priority=0;
        if(count)*count=0;
        Terrain.Visit({x,y,x,y},[&](Handle key,const Box&){
            if(count)++*count;
            const auto& patch=Patches.find(key)->second;
            // At a closed seam choose the lower region number for equal priority.
            if(best && (patch.Priority<priority ||
               (patch.Priority==priority && patch.Region>=best->Floor.Region)))return;
            if(auto here=patch.Sample(x,y)){best=here;priority=patch.Priority;}
        });
        return best;
    }

    // A solid is a sight blocker and a footprint. Test oriented rectangles
    // in their own frame after rejecting distant cells.
    Handle AddScreen(Places::Frame pose,Places::Vec half)
    {
        if(!pose.Valid() || !half.Valid() || half.X<=0 || half.Y<=0 || half.Z<=0)return 0;
        const Patch base{pose,{-half.X,-half.Y,half.X,half.Y},0,0,0,0,0,0};
        const auto key=Screens.Insert(base.WorldBounds());
        if(key)Solids.emplace(key,Screen{pose,half});
        return key;
    }

    bool RemoveScreen(Handle key){return Screens.Erase(key) && Solids.erase(key)!=0;}

    bool Clear(Footing::XY from,Footing::XY to,double radius) const
    {
        bool clear=true;
        const bool supported=Screens.Visit(SweptBox(from,to,radius),[&](Handle key,const Box&){
            if(!clear)return;
            const auto& wall=Solids.find(key)->second;
            const auto a=wall.Pose.Local({from.X,from.Y,0});
            const auto b=wall.Pose.Local({to.X,to.Y,0});
            clear=FootingPath::ClearsBox({a.X,a.Y},{b.X,b.Y},
                {-wall.Half.X,-wall.Half.Y},{wall.Half.X,wall.Half.Y},radius);
        });
        return supported && clear;
    }

    bool Blocked(double x,double y,double radius) const{return !Clear({x,y},{x,y},radius);}

    bool AddBell(const std::string& id,const Target& socket)
    {
        const auto& p=socket.Pose.Origin;
        const double r=socket.Reach;
        if(!Places::ValidId(id) || id.find('.')==std::string::npos || !socket.Pose.Valid() ||
           !(r>0. && socket.Cosine>=0. && socket.Cosine<=1.) || ByName.count(id))return false;
        const auto key=Targets.Insert({p.X-r,p.Y-r,p.X+r,p.Y+r});
        if(!key)return false;
        Fixtures.emplace(key,Bell{id,socket});
        ByName.emplace(id,key);
        State.Register(id);
        return true;
    }

    bool RemoveBell(const std::string& id)
    {
        const auto it=ByName.find(id);
        if(it==ByName.end())return false;
        State.Unregister(id);
        Targets.Erase(it->second);
        Fixtures.erase(it->second);
        ByName.erase(it);
        return true;
    }

    Hit Pick(const Sight& sight,double previous=.65,std::size_t* count=nullptr) const
    {
        Hit best;
        double distance=0;
        const auto eye=sight.Eye;
        if(count)*count=0;
        Targets.Visit({eye.X,eye.Y,eye.X,eye.Y},[&](Handle key,const Box&){
            if(count)++*count;
            const auto& bell=Fixtures.find(key)->second;
            const double score=Rank(bell.Socket,sight);
            if(score<=previous || score<=0)return;
            const auto spot=bell.Socket.Pose.Origin;
            const double d=std::hypot(spot.X-eye.X,spot.Y-eye.Y,spot.Z-eye.Z);
            // Keep prior actions on exact ties. Collinear fixtures prefer the
            // foreground, including when its cooldown prevents activation.
            if(best && (score<best.Score-1.e-12 ||
               (std::abs(score-best.Score)<=1.e-12 && (d>distance ||
                (d==distance && bell.Id>=best.Id)))))return;
            if(Hidden(eye,spot))return;
            best={bell.Id,key,spot,score};
            distance=d;
        });
        return best;
    }

    bool Ready(const Hit& hit,const FarmObjects& hand) const
    {return Live(hit) && State.CanRing(hit.Id,hand);}
    bool Ring(const Hit& hit,FarmObjects& hand)
    {return Live(hit) && State.Ring(hit.Id,hand);}
    std::string Advance(double dt){return State.Advance(dt);}
    const Bells& Instances() const {return State;}
};
}
