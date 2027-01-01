#include "../Game/Yonderwood/Source/Yonderwood/ClimateImport.h"
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>

using namespace Farm::Climate;
using std::string;

static string Change(string Input, const string& From, const string& To)
{
    const auto Position = Input.find(From);
    assert(Position != string::npos);
    return Input.replace(Position, From.size(), To);
}

int main(int Argc, char** Argv)
{
    // Mutate a controlled example, independent of contributor edits to Tuning.
    const string Raw = R"({
  "schema": 1,
  "revision": "valley-1",
  "profiles": [{
    "id": "climate.valley",
    "period_seconds": 14400,
    "transition_seconds": 1200,
    "events": {
      "clear": {"percent": 45, "cloud": 0.15, "precipitation": 0, "mist": 0, "wind": 0.85},
      "overcast": {"percent": 30, "cloud": 0.8, "precipitation": 0, "mist": 0.08, "wind": 1},
      "rain": {"percent": 15, "cloud": 1, "precipitation": 0.85, "mist": 0.16, "wind": 1.35},
      "mist": {"percent": 10, "cloud": 0.55, "precipitation": 0, "mist": 0.8, "wind": 0.55}
    }
  }],
  "regions": [{"id":"weather.valley","profile":"climate.valley"},{"id":"weather.home","profile":"climate.valley"},{"id":"weather.neighbor","profile":"climate.valley"}],
  "places": [{"id":"valley.farm","region":"weather.valley"},{"id":"valley.glenoran","region":"weather.valley"},{"id":"fixture.home","region":"weather.home"},{"id":"fixture.neighbor","region":"weather.neighbor"}]
})";
    Catalog Live;
    string Error;
    int Accepted = 0, Rejected = 0;
    auto Load = [&](const string& Json) {
        bool Ok = Import(Json, Live, Error);
        if (!Ok) std::cerr << Error << '\n';
        assert(Ok && Error.empty());
        ++Accepted;
    };
    for (int Arg = 1; Arg < Argc; ++Arg)
    {
        std::ifstream File(Argv[Arg], std::ios::binary);
        if (!File)
        {
            std::cerr << "Cannot open " << Argv[Arg] << '\n';
            return 1;
        }
        const string Input{std::istreambuf_iterator<char>(File), {}};
        if (File.bad() || !Import(Input, Live, Error))
        {
            std::cerr << Argv[Arg] << ": " << Error << '\n';
            return 1;
        }
        std::cout << Live.Revision << " loaded " << Live.Profiles.size() << " profiles\n";
    }
    Load(Raw);
    assert(Live.Revision == "valley-1");
    assert(Live.ForPlace("valley.farm") == Live.ForPlace("valley.glenoran"));
    const auto* Valley = Live.ForRegion("weather.valley");
    assert(Valley && Valley == Live.ForRegion("weather.home"));
    assert(Valley->PeriodSeconds == 14400 && Valley->TransitionSeconds == 1200);
    assert((Valley->Bins == std::array<std::uint16_t,4>{4500,3000,1500,1000}));
    assert(Valley->Conditions[2].Precipitation == 0.85);
    string Base;
    for (char C : Raw)
        if (string(" \r\n\t").find(C) == string::npos) Base += C;
    auto Reject = [&](const string& Json, const string& Path) {
        Error.clear();
        bool Ok = Import(Json, Live, Error);
        if (Ok || Error.find(Path) == string::npos) std::cerr << "Expected " << Path << ", got " << Error << '\n';
        assert(!Ok && Error.find(Path) != string::npos);
        assert(Live.ForRegion("weather.valley") == Valley && Live.Revision == "valley-1");
        assert(Live.Profiles.size() == 1 && Live.Regions.size() == 3 && Live.Places.size() == 4);
        ++Rejected;
    };

    Reject("", "$");
    Reject(Change(Base, "valley-1", "uncommitted") + "{}", "$");
    Reject(Change(Base, "valley-1", R"(valley-\u00xx)"), "revision");
    Reject(Change(Base, "valley-1", R"(valley-\u0000)"), "revision");
    Reject(Change(Base, "valley-1", R"(valley-\u00e9)"), "revision");
    Reject(Base.substr(0, Base.size() - 1), "$");
    Reject(Base + string(1024 * 1024, ' '), "1 MiB");
    Reject(Change(Base, "{", "{\"schema\":1,"), "schema");
    Reject(Change(Base, "{", R"({"\u0073chema":1,)"), "duplicate");
    Reject(Change(Base, "schema", "format"), "format");
    Reject(Change(Base, "\"schema\":1", "\"schema\":2"), "schema");
    Reject(Change(Base, "valley-1", ""), "revision");
    Reject(Change(Base, "valley-1", string(97, 'a')), "revision");
    Reject(Change(Base, "climate.valley", "bio.valley"), "profiles[0].id");
    Reject(Change(Base, "valley.farm", "valley..farm"), ".id");
    Reject(Change(Base, "fixture.home", "test.home"), "fixture.home");
    Reject(Change(Base, "fixture.home", "fixture.neighbor"), "duplicate");
    Reject(Change(Base, "weather.neighbor", "weather.home"), "duplicate");
    Reject(Change(Base, "\"profile\":\"climate.valley\"", "\"profile\":\"climate.unknown\""), ".profile");
    Reject(Change(Base, "\"region\":\"weather.valley\"", "\"region\":\"weather.unknown\""), ".region");
    Reject(Change(Base, "\"region\":\"weather.valley\"", "\"region\":\"weather.home\""), "valley.glenoran");
    Reject(Change(Base, "period_seconds", "period_hours"), "period_hours");
    for (auto Value : {"0", "1", "86401", "4294967298", "2.0", "2e4", "04000", "\"14400\"", "14400s"})
        Reject(Change(Base, "14400", Value), "period_seconds");
    for (auto Value : {"0", "14400", "14401", "-1", "1.1"})
        Reject(Change(Base, "1200", Value), "transition_seconds");
    Reject(Change(Base, "overcast", "snow"), "events.snow");
    Reject(Change(Base, "overcast", "clear"), "events.clear");
    Reject(Change(Base, "\"percent\":45,", ""), "clear.percent");
    Reject(Change(Base, "\"percent\":45", "\"percent\":45,\"percent\":45"), "duplicate");
    for (auto Value : {"45.000", "45.001", "4.5e1", "45.", "045", "+45", "-45", "100.01", "45%", "null"})
        Reject(Change(Base, "45", Value), "clear.percent");
    for (auto Value : {"44.99", "45.01"})
        Reject(Change(Base, "45", Value), "total exactly");
    for (auto Value : {"NaN", "Infinity", "1e309", "-0.1", "1.01", ".5", "01", "1.", "1.e0", "1e", "0x1", "true"})
        Reject(Change(Base, "0.15", Value), "clear.cloud");
    Reject(Change(Base, "1.35", "2.01"), "rain.wind");
    Reject(Change(Base, "0.16", "1.01"), "rain.mist");
    Reject(Change(Base, "\"precipitation\":0.85", "\"precipitation\":1.01"), "rain.precipitation");

    const auto First = Base.find("\"profiles\":[") + string("\"profiles\":[").size();
    const auto Last = Base.find(']', First);
    const string ProfileRow = Base.substr(First, Last - First);
    Reject(string(Base).insert(Last, "," + ProfileRow), "profiles[1].id");
    Reject(string(Base).erase(First, Last - First), "profiles");
    Reject(string(Base).insert(Last, ","), "profiles");
    string Many = Base;
    for (int I = 0; I < 255; ++I)
        Many.insert(Last, "," + Change(ProfileRow, "climate.valley", "climate.p" + std::to_string(I)));
    Reject(string(Many).insert(Many.find(']'), "," + ProfileRow), "maximum 256");
    auto Extra = [&](const string& Id) {
        return string(Base).insert(Base.rfind(']'), R"(,{"id":")" + Id + R"(","region":"weather.valley"})");
    };
    Reject(Extra("weather.valley"), "duplicate");
    Reject(Extra("climate.valley"), "duplicate");
    Load(Change(Base, "clear", R"(cl\u0065ar)"));
    Load(Base + string(1024 * 1024 - Base.size(), ' '));
    Load(Change(Base, "valley-1", string(96, 'a')));
    Load(Change(Change(Change(Base, "clear", "tmp"), "overcast", "clear"), "tmp", "overcast"));
    assert(Live.Profiles[0].Bins[0] == 3000 && Live.Profiles[0].Bins[1] == 4500);
    Load(Extra("test.place"));
    assert(Live.ForPlace("test.place") == Live.ForPlace("valley.farm"));
    Load(Many);
    assert(Live.Profiles.size() == 256);
    Load(Change(Change(Base, "\"schema\":1,", ""), "\"profiles\":", "\"schema\":1,\"profiles\":"));
    Load(Change(Base, "\"period_seconds\":14400,\"transition_seconds\":1200",
                      "\"transition_seconds\":1,\"period_seconds\":2"));
    Load(Change(Change(Base, "14400", "86400"), "1200", "86399"));
    Load(Change(Change(Base, "0.15", "1e-1"), "1.35", "2"));
    assert(Live.Profiles[0].Conditions[0].Cloud == 0.1 && Live.Profiles[0].Conditions[2].Wind == 2);
    Load(Change(Change(Base, "45", "44.99"), "30", "30.01"));
    assert(Live.Profiles[0].Bins[0] == 4499 && Live.Profiles[0].Bins[1] == 3001);
    for (int I = 0; I < 4; ++I)
    {
        string Json = Base;
        int J = 0;
        for (auto Percent : {"45", "30", "15", "10"})
            Json = Change(Json, string("\"percent\":") + Percent + ",", J++ == I ? "\"percent\":100.00," : "\"percent\":0,");
        Load(Json);
        assert(Live.Profiles[0].Bins[I] == 10000);
    }
    string Two = string(Base).insert(Last, "," + Change(ProfileRow, "climate.valley", "climate.rain"));
    Load(Change(Two, "\"weather.neighbor\",\"profile\":\"climate.valley\"", "\"weather.neighbor\",\"profile\":\"climate.rain\""));
    assert(Live.ForRegion("weather.neighbor")->Id == "climate.rain");
    assert(Live.ForRegion("weather.home")->Id == "climate.valley");
    std::cout << "Climate import: " << Accepted << " accepted, " << Rejected << " rejected atomically\n";
}
