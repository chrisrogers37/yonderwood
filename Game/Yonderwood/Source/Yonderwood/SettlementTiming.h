#pragma once
#include "PlaceFrame.h"
#include <cmath>
#include <string>
#include <vector>

namespace Farm::Settlement
{
// The capture-free runner brackets the same road twice in one process.
// Boundaries retain the interval ending on the boundary in the previous leg.
// Timestamp input immediately before W. Acknowledge after a real simulation move.
struct Timing
{
    struct Stop
    {
        Places::Vec At;
        double Distance, Heading, Pitch;
        bool Hud;
    };
    struct Phase
    {
        std::string Name;
        std::vector<double> Intervals, Latencies;
        std::vector<Stop> Stops;
        unsigned long long Bytes=0, Frames=0;
        double ElapsedMs=0;
        int Components=0, Fixture=0, Instances=0, Crossings=0;
        bool Reached=false;
    };

    std::vector<Phase> Phases;
    bool Running=false, Ok=true;
    double Previous=0, Pressed=-1, StartDistance=0;
    bool Walking=false;
    unsigned long long FirstFrame=0;
    double Begin=0;

    void Frame(double now)
    {
        if (!Running) return;
        if (now<=Previous || !std::isfinite(now)) Ok=false;
        Phases.back().Intervals.push_back(1000*(now-Previous));
        Previous=now;
    }

    void Boundary(const std::string& name,double now,unsigned long long bytes,
                  int components,int fixture,int instances,int crossings,unsigned long long frame)
    {
        if (Running)
        {
            auto& p=Phases.back();
            // Verify the interval stream independently against the engine's
            // game-frame counter and the two wall-clock boundaries.
            p.Frames=frame>=FirstFrame ? frame-FirstFrame : 0;
            p.ElapsedMs=1000*(now-Begin);
            if (p.Frames==0 || p.Frames!=p.Intervals.size() ||
                Previous!=now || !(p.ElapsedMs>0)) Ok=false;
            p.Bytes=bytes;
            p.Components=components;
            p.Fixture=fixture;
            p.Instances=instances;
            p.Crossings=crossings;
            p.Reached=Ok && !Walking && !p.Stops.empty() && p.Stops.size()==p.Latencies.size();
        }
        Running=name!="end";
        if (Running)
        {
            auto& p=Phases.emplace_back();
            p.Name=name;
            FirstFrame=frame;
            Begin=Previous=now;
        }
    }

    void Press(double now,double distance)
    {
        if (!Running) return;
        if (Walking || now<Previous) Ok=false;
        Pressed=now;
        StartDistance=distance;
        Walking=true;
    }

    void Moved(double now,double distance)
    {
        if (!Running || Pressed<0 || distance<=StartDistance) return;
        if (now<Pressed) Ok=false;
        Phases.back().Latencies.push_back(1000*(now-Pressed));
        Pressed=-1;
    }

    void Release(Places::Vec at,double distance,double heading,double pitch,bool hud)
    {
        if (!Running) return;
        if (!Walking || Pressed>=0) Ok=false;
        Phases.back().Stops.push_back({at,distance-StartDistance,heading,pitch,hud});
        Walking=false;
    }
};
}
