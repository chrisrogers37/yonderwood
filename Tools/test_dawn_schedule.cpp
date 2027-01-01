#include "../Game/Yonderwood/Source/Yonderwood/DawnSchedule.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
#include <vector>

using namespace Farm::Distant;

static void boundaries()
{
    const double before=std::nextafter(7.,0.), after=std::nextafter(7.,8.);
    DawnSchedule jobs(before);
    std::string id="fixture.home.garden";
    assert(jobs.Add(id));
    id.clear();
    assert(!jobs.Add(id) && !jobs.Add("fixture.home.garden"));
    assert(jobs.NextSecond()==25200);
    int calls=0;
    auto receive=[&](DawnEvent event){
        ++calls;
        assert(EventKey(event)=="fixture.home.garden/dawn/25200");
        assert(!jobs.Add("fixture.neighbor.garden"));
        assert(!jobs.AdvanceTo(31.,[](DawnEvent){ assert(false); }));
    };
    assert(jobs.AdvanceTo(before,receive) && calls==0);
    assert(jobs.AdvanceTo(7.,receive) && calls==1);
    assert(jobs.AdvanceTo(7.,receive) && jobs.AdvanceTo(after,receive));
    assert(calls==1 && jobs.Delivered()==1 && jobs.NextSecond()==111600);
    assert(!jobs.AdvanceTo(7.,receive));
    assert(DawnSchedule(7.).NextSecond()==111600);
    assert(DawnSchedule(after).NextSecond()==111600);
}

static void compareRoutes()
{
    const std::string home="fixture.home.yard.bell", other="fixture.neighbor.yard.bell";
    DawnSchedule jump(16.7), nearby(16.7);
    assert(jump.Add(other) && jump.Add(home));
    assert(nearby.Add(home) && nearby.Add(other));
    std::vector<std::string> away, present;
    auto record=[&](DawnEvent event){ present.push_back(EventKey(event)); };
    assert(jump.AdvanceTo(79.,[&](DawnEvent event){ away.push_back(EventKey(event)); }));
    for(int second=60120;second<=111600;++second)
        assert(nearby.AdvanceTo(second/3600.,record));
    assert(nearby.Delivered()==2);
    DawnSchedule restored(31.);
    assert(restored.Add(other) && restored.Add(home));
    for(int second=111600;second<=284400;++second)
        assert(restored.AdvanceTo(second/3600.,record));
    assert(restored.Delivered()==4 && jump.Delivered()==6);
    assert(away==present);
    assert((away==std::vector<std::string>{
        home+"/dawn/111600",other+"/dawn/111600",
        home+"/dawn/198000",other+"/dawn/198000",
        home+"/dawn/284400",other+"/dawn/284400"}));
    assert(restored.AdvanceTo(79.,record) && present==away);
    assert(restored.NextSecond()==370800 && jump.NextSecond()==370800);
}

static void limits()
{
    DawnSchedule jobs(0.);
    auto unexpected=[](DawnEvent){ assert(false); };
    for(double bad:{-1.,std::numeric_limits<double>::quiet_NaN(),
                    std::numeric_limits<double>::infinity(),std::numeric_limits<double>::max()}){
        assert(!jobs.AdvanceTo(bad,unexpected));
        assert(jobs.NextSecond()==25200 && jobs.Delivered()==0);
        DawnSchedule invalid(bad);
        assert(invalid.NextSecond()==-1 && !invalid.AdvanceTo(7.,unexpected));
    }
    constexpr int hours=3650*24;
    DawnSchedule empty(0.);
    assert(empty.AdvanceTo(hours,unexpected) && empty.Delivered()==0);
    assert(jobs.Add("fixture.home.garden"));
    int day=0;
    assert(jobs.AdvanceTo(hours,[&](DawnEvent event){
        assert(event.DueSecond==25200+86400*day);
        ++day;
    }));
    assert(day==3650 && jobs.Delivered()==3650);
    assert(empty.NextSecond()==315385200 && jobs.NextSecond()==empty.NextSecond());
}

int main()
{
    boundaries();
    compareRoutes();
    limits();
    std::cout<<"Dawn schedule passed. Two recipients, 224282 steps or one jump, six deliveries. "
                "Ten years, one recipient, 3650 deliveries.\n";
}
