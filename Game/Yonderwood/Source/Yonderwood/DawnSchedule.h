#pragma once
#include "Garden.h"
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <utility>

namespace Farm::Distant
{
struct DawnEvent
{
    std::string_view Instance;
    std::int64_t DueSecond;
};

inline std::string EventKey(DawnEvent Event)
{
    return std::string(Event.Instance)+"/dawn/"+std::to_string(Event.DueSecond);
}

// All recipients share a single cursor. Setup stores O(instances) names.
// A frame costs O(1) plus one call per due delivery, with no event history.
class DawnSchedule
{
    std::set<std::string> Instances;
    double Hour;
    std::int64_t Next;
    std::uint64_t Count=0;
    bool Dispatching=false;

    // Bound catch-up to a century even for malformed input. The snapshot
    // format has its own narrower bound. Only integral dawn hours become seconds.
    static bool Valid(double Value) { return Value>=0. && Value<=100.*365*24; }
    static std::int64_t NextAfter(double Value)
    {
        return static_cast<std::int64_t>(Garden::NextHour(Value,Garden::Morning))*3600;
    }

public:
    explicit DawnSchedule(double StartHour)
        : Hour(StartHour), Next(Valid(StartHour) ? NextAfter(StartHour) : -1) {}

    std::int64_t NextSecond() const { return Next; }
    std::uint64_t Delivered() const { return Count; }

    bool Add(std::string Instance)
    {
        if(Next<0 || Dispatching || Instance.empty())return false;
        return Instances.insert(std::move(Instance)).second;
    }

    // Use a non-throwing callback. Copy the key during dispatch if retaining it.
    template<class Callback>
    bool AdvanceTo(double AbsoluteHour,Callback&& Receive)
    {
        if(Next<0 || Dispatching || !Valid(AbsoluteHour) || AbsoluteHour<Hour)return false;
        Hour=AbsoluteHour;
        if(Hour<Next/3600.)return true;
        if(Instances.empty()){
            Next=NextAfter(Hour);
            return true;
        }
        Dispatching=true;
        for(;Next/3600.<=Hour;Next+=86400){
            for(const auto& Instance:Instances){
                Receive(DawnEvent{Instance,Next});
                ++Count;
            }
        }
        Dispatching=false;
        return true;
    }
};
}
