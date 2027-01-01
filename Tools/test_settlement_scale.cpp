#include "../Game/Yonderwood/Source/Yonderwood/SettlementScale.h"
#ifdef NDEBUG
#error "Run the settlement scale checks and baseline with assertions enabled."
#endif
#include <algorithm>
#include <cassert>
#include <chrono>
#include <iostream>
#include <set>

using namespace Farm::Places;
using namespace Farm::Settlement;

static Region Pair(bool reverse=false, Frame frame={{-14900,-650,-560},0})
{
    Region r{"fixture",{Home(frame),Neighbor({frame.Origin,frame.Yaw+90})},
             {{"fixture.crossing.road",{"fixture.home","road",true},{"fixture.neighbor","road",false}}}};
    if (reverse) std::swap(r.Places.front(),r.Places.back());
    return r;
}

static void Same(const Place& a, const Place& b)
{
    assert(a.Id==b.Id && a.Pose.Yaw==b.Pose.Yaw && Scale::SamePoint(a.Pose.Origin,b.Pose.Origin));
    assert(a.Routes.size()==1 && a.Routes.front().Id=="road" && a.Routes.front().Points.size()==2);
    assert(std::equal(a.Routes.front().Points.begin(),a.Routes.front().Points.end(),
                      b.Routes.front().Points.begin(),b.Routes.front().Points.end(),Scale::SamePoint));
    assert(a.Objects.size()==b.Objects.size());
    for (std::size_t i=0; i<a.Objects.size(); ++i)
    {
        const auto& x=a.Objects[i];
        const auto& y=b.Objects[i];
        assert(x.Type==y.Type && x.Id==y.Id && Scale::SamePoint(x.At,y.At) && x.Yaw==y.Yaw);
    }
}

static void Reject(Region r, int count=10)
{
    const auto* data=r.Places.data();
    const auto size=r.Places.size();
    assert(!Populate(r,count,42));
    assert(r.Places.size()==size && r.Places.data()==data);
}

static void Exercise(Frame frame, unsigned seed)
{
    Region large=Pair(false,frame);
    assert(Populate(large,100,seed));
    for (int count : {1,10,100})
    for (bool reverse : {false,true})
    {
        Region r=Pair(reverse,frame);
        const auto original=r;
        assert(Populate(r,count,seed));
        assert(r.Places.size()==std::size_t(count+1));
        assert(r.Crossings.size()==1 && r.Crossings.front().Id=="fixture.crossing.road");
        assert(Scale::Connected(r.Crossings.front().A,r.Crossings.front().B));
        Same(r.Places[0],original.Places[0]);
        Same(r.Places[1],original.Places[1]);
        std::set<std::string> keys;
        std::set<double> headings;
        for (std::size_t i=2; i<r.Places.size(); ++i)
        {
            const auto& place=r.Places[i];
            Same(place,large.Places[i]);
            assert(place.Id=="fixture.synthetic-"+std::to_string(i-1));
            assert(place.Objects.size()==1 && place.Objects[0].Id=="yard.bell" && place.Objects[0].Type==Kind::Bell);
            assert(keys.insert(Join(place.Id,place.Objects[0].Id)).second);
            assert(place.Pose.Valid() && std::remainder(place.Pose.Yaw-frame.Yaw,90.)==0);
            headings.insert(std::fmod(place.Pose.Yaw+360.,360.));
            const auto origin=place.Pose.Origin;
            assert(std::hypot(origin.X-frame.Origin.X,origin.Y-frame.Origin.Y)>=199999.);
            for (std::size_t j=2; j<i; ++j)
            {
                auto other=r.Places[j].Pose.Origin;
                assert(std::hypot(origin.X-other.X,origin.Y-other.Y)>=49999.);
            }
        }
        if (count==1) continue;
        assert(headings.size()==4);
        Reject(r);
        r.Places[2].Objects[0].At.Z=0;
        assert(r.Places[3].Objects[0].At.Z==118 && r.Places[reverse?0:1].Objects[0].At.Z==118);
    }
}

// Optional CPU baseline. Each cycle copies the same pair, populates and
// destroys the result. Byte counts omit heap text, spare capacity and allocator overhead.
static void Baseline()
{
    using Clock=std::chrono::steady_clock;
    for (int count : {1,10,100})
    {
        const Region base=Pair();
        Region sample=base;
        assert(Populate(sample,count,42));
        std::size_t bytes=sizeof(Region)+sample.Crossings.size()*sizeof(Crossing), objects=0;
        for (const auto& p : sample.Places)
        {
            bytes+=sizeof(Place)+p.Objects.size()*sizeof(Instance);
            objects+=p.Objects.size();
            for (const auto& road : p.Routes) bytes+=sizeof(Route)+road.Points.size()*sizeof(Vec);
        }
        std::cout<<"count="<<count<<" places="<<sample.Places.size()<<" objects="<<objects
                 <<" element_bytes="<<bytes<<" ns_per_cycle=";
        for (int run=0; run<5; ++run)
        {
            auto start=Clock::now();
            for (int i=0; i<1000; ++i)
            {
                auto r=base;
                assert(Populate(r,count,42));
                assert(r.Places.size()==sample.Places.size());
            }
            std::cout<<std::chrono::duration<double,std::nano>(Clock::now()-start).count()/1000.<<" ";
        }
        std::cout<<"\n";
    }
}

int main(int argc, char** argv)
{
    Exercise({{-14900,-650,-560},0},42);
    Exercise({{900,817,42},90},0);
    Exercise({{-200,300,-45},-45},~0u);
    auto a=Pair(), b=Pair();
    b.Crossings.clear();
    assert(Populate(a,10,42) && Populate(b,10,43));
    assert(!Scale::SamePoint(a.Places[2].Pose.Origin,b.Places[2].Pose.Origin));
    assert(b.Crossings.empty());
    for (int count : {-1,0,2,9,11,99,101}) Reject(Pair(),count);
    auto bad=Pair();
    bad.Places[0]=bad.Places[1]; Reject(bad);
    bad=Pair(); bad.Places[1].Objects.clear(); Reject(bad);
    bad=Pair(); bad.Places[1].Objects.push_back(bad.Places[0].Objects.back()); Reject(bad);
    bad=Pair(); bad.Places[1].Routes[0].Points.clear(); Reject(bad);
    bad=Pair(); bad.Places[1].Pose.Yaw=0; Reject(bad);
    bad=Pair(); bad.Crossings[0].B.AtEnd=true; Reject(bad);
    bad=Pair(); bad.Places[0].Pose.Origin.X=NAN; Reject(bad);
    bad=Pair(false,{{400000,0,0},0});
    const auto before=bad;
    assert(!Populate(bad,100,42)); // Late overflow cannot publish the valid prefix.
    assert(bad.Places.size()==2);
    Same(bad.Places[0],before.Places[0]); Same(bad.Places[1],before.Places[1]);
    if (argc==2 && std::string(argv[1])=="--baseline") Baseline();
}
