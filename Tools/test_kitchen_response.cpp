#include "../Game/Yonderwood/Source/Yonderwood/EttaLines.h"
#include "../Game/Yonderwood/Source/Yonderwood/KitchenResponse.h"
#include "../Game/Yonderwood/Source/Yonderwood/Supper.h"
#include <cassert>
#include <cstring>
#include <set>
#include <string>

int main()
{
    std::set<std::string> lines;
    for(int recipe=0;recipe<8;++recipe){
        const char* line=Farm::SupperLine(recipe);
        assert(*line && std::strlen(line)<50 && lines.insert(line).second);
        for(int i=0;i<=440;++i){
            const double t=i*.01;
            auto beat=Farm::SupperResponse(recipe,t);
            assert(beat.Bowl>=0 && beat.Bowl<=1 && beat.Hand>=0 && beat.Hand<=1);
            assert(beat.Brow>=0 && beat.Brow<=1 && beat.Nod>=0 && beat.Nod<=1);
            if(i==0 || i==440)
                assert(!beat.Bowl && !beat.Hand && !beat.Brow && !beat.Nod && !beat.Tilt);
        }
        assert(Farm::SupperResponse(recipe,1.4).Bowl>.9);
        Farm::Supper meal;
        assert(meal.Join(true));
        meal.Advance(Farm::Supper::SitSeconds+2.6,recipe!=0);
        meal.Recipe=recipe;
        auto speaking=Farm::SupperResponse(meal.Recipe,meal.Elapsed);
        meal.Advance(0,recipe!=0);
        assert(Farm::SupperResponse(meal.Recipe,meal.Elapsed).Hand==speaking.Hand);
        meal.Stand();
        meal.Advance(Farm::Supper::StandSeconds,false);
        assert(meal.Join(true));
        meal.Advance(Farm::Supper::SitSeconds+2.6,false);
        assert(meal.Finished() && !Farm::SupperResponse(meal.Recipe,meal.Elapsed).Hand);
        assert(!speaking.Bowl && speaking.Hand>.7 && speaking.Brow>.5);
        assert(Farm::SupperResponse(recipe,3.4).Nod>.5);
    }
    assert(Farm::SupperResponse(1,2.6).Tilt!=Farm::SupperResponse(2,2.6).Tilt);
    assert(Farm::SupperResponse(7,2.6).Hand>Farm::SupperResponse(0,2.6).Hand);
    assert(std::strcmp(Farm::SupperLine(-1),Farm::SupperLine(0))==0);
}
