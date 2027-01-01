#include "../Game/Yonderwood/Source/Yonderwood/ValleyMist.h"
#include <cassert>
#include <initializer_list>

int main()
{
    using Farm::ValleyMist::Blend;
    for(float light:{0.f,.25f,.5f,.75f,1.f})
    for(float shade:{0.f,.35f,.71f}){
        const float twilight=4.f*light*(1.f-light);
        const auto clear=Blend(.15,0,0,light,shade);
        assert(clear.StartCm==1950.f);
        assert(clear.Density==.025f+.012f*twilight+.005f*(1.f-light)+.009f*shade);
        assert(clear.Directional==light*(.075f+.19f*twilight)*(1.f-shade));

        // Valley fixtures at the same daylight and moving shade.
        const auto cloud=Blend(.8,0,.08,light,shade);
        const auto rain=Blend(1,.85,.16,light,shade);
        const auto mist=Blend(.55,0,.8,light,shade);
        assert(clear.Density<cloud.Density && cloud.Density<rain.Density);
        assert(rain.Density<mist.Density && mist.Density>clear.Density+.05f);
        assert(clear.StartCm>cloud.StartCm && cloud.StartCm>rain.StartCm);
        assert(rain.StartCm>mist.StartCm);
        assert(mist.Directional<=rain.Directional && rain.Directional<=clear.Directional);
        if(light>0)assert(mist.Directional<clear.Directional);

        // Walk the normalized extremes of imported channels, including
        // simultaneous rain and mist. The shared sampler already eases time.
        for(double cover:{0.,.5,1.}){
            auto last=Blend(cover,0,0,light,shade);
            for(int i=1;i<=1000;++i){
                const double t=i/1000.;
                const auto now=Blend(cover,t,t,light,shade);
                assert(now.Density>=last.Density && now.Density<=.14f);
                assert(now.StartCm<=last.StartCm && now.StartCm>=1300.f);
                assert(now.Directional<=last.Directional && now.Directional>=0);
                assert(now.Density-last.Density<.00012f);
                assert(last.StartCm-now.StartCm<.75f);
                assert(last.Directional-now.Directional<.0002f);
                last=now;
            }
        }
    }
}
