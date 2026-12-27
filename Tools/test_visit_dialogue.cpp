#include "../Game/Yonderwood/Source/Yonderwood/VisitDialogue.h"
#include <string_view>

using namespace Farm;

constexpr std::string_view First=PotterHello(false,false);
constexpr std::string_view Carrying=PotterHello(true,false);
constexpr std::string_view Returning=PotterHello(false,true);
constexpr std::string_view Request=EttaRequest();
constexpr std::string_view Gift=PotterThanks();

constexpr bool CheckLines()
{
    constexpr std::string_view Lines[]={
        Request,First,Carrying,Gift,PotterLater(),EttaThanks(),Returning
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
static_assert(Returning.find("Aldren")!=Returning.npos);
static_assert(Request.find("bridge")!=Request.npos&&Request.find("jug")!=Request.npos);
static_assert(Request.find("village")!=Request.npos);
static_assert(Gift.find("flowers")!=Gift.npos&&Gift.find("Etta")!=Gift.npos);

int main(){}
