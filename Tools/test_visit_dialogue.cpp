#include "../Game/Yonderwood/Source/Yonderwood/EttaLines.h"
#include "../Game/Yonderwood/Source/Yonderwood/PotterLines.h"
#include "../Game/Yonderwood/Source/Yonderwood/FergusLines.h"
#include <string_view>

using namespace Farm;

constexpr std::string_view First=PotterHello(false,false);
constexpr std::string_view Carrying=PotterHello(true,false);
constexpr std::string_view Returning=PotterHello(false,true);
constexpr std::string_view Company=PotterHello(false,false,true,false);
constexpr std::string_view Herbs=PotterHello(false,false,false,true);
constexpr std::string_view Bench=EttaChamomile();
constexpr std::string_view Request=EttaRequest();
constexpr std::string_view Gift=PotterThanks();

constexpr bool CheckLines()
{
    constexpr std::string_view Lines[]={
        Request,First,Carrying,Gift,PotterLater(),EttaThanks(),Returning,Company,Herbs,Bench,
        EttaLater(),EttaSeedsHint(),EttaJamHint(),FergusBusy(),FergusGreeting(false),FergusGreeting(true)
    };
    for(auto& Line:Lines){
        if(Line.empty()||Line.size()>68||Line.front()==' '||Line.back()==' ')return false;
        for(char C:Line)if(C<' '||C>'~')return false;
        for(auto& Other:Lines)if(&Line!=&Other&&Line==Other)return false;
    }
    return true;
}

static_assert(CheckLines());
static_assert(First.find("wheel")!=First.npos);
static_assert(Carrying.find("gold diamonds")!=Carrying.npos);
static_assert(Returning=="Cade! No jar this time. You came to see me!");
static_assert(Company.find("company")!=Company.npos);
static_assert(Herbs.find("chamomile")!=Herbs.npos);
static_assert(Bench.find("bench")!=Bench.npos && Bench.find("chamomile")!=Bench.npos);
static_assert(PotterHello(false,false,true,true)==Herbs);
static_assert(PotterHello(true,false,true,true)==Carrying);
static_assert(PotterHello(false,true,true,true)==Returning);
static_assert(Request.find("bridge")!=Request.npos&&Request.find("jug")!=Request.npos);
static_assert(Request.find("village")!=Request.npos);
static_assert(Gift.find("flowers")!=Gift.npos&&Gift.find("Etta")!=Gift.npos);

int main(){}
