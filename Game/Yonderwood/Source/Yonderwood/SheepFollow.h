#pragma once

namespace Farm
{
enum class Sheep {Grazing,Following,Lost,Waiting,Settled,Staying};

constexpr Sheep SheepOnRequest(Sheep State)
{
    if(State==Sheep::Following)return Sheep::Staying;
    if(State==Sheep::Staying)return Sheep::Following;
    return State;
}

// Cottage waiting is temporary. A deliberate stay ends only on invitation.
constexpr Sheep SheepOnWalk(Sheep State,double Gap,bool AtGate)
{
    if(State==Sheep::Following&&Gap>980&&!AtGate)return Sheep::Lost;
    if(State==Sheep::Waiting&&Gap<960)return Sheep::Following;
    if((State==Sheep::Grazing||State==Sheep::Lost)&&Gap<375)return Sheep::Following;
    return State;
}
}
