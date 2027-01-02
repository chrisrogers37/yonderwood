#include "ClimateImport.h"
#include "WeatherDraw.h"

#include <array>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace Farm;
using namespace Farm::Climate;

static std::string Read(const char* Path)
{
    std::ifstream File(Path);
    assert(File);
    return {std::istreambuf_iterator<char>(File), {}};
}

static Catalog Load(const char* Path, const char* Revision)
{
    Catalog Data;
    std::string Error;
    if (!Import(Read(Path), Data, Error)) std::cerr << Error << '\n';
    assert(Data.Revision == Revision);
    assert(Data.ForPlace("valley.farm") == Data.ForPlace("valley.glenoran"));
    assert(Data.ForPlace("valley.farm")->Id == "weather.valley");
    assert(Data.ForPlace("fixture.home")->Id == "weather.home");
    assert(Data.ForRegion("weather.home") == Data.ForRegion("weather.valley"));
    assert(Data.ForRegion("weather.valley")->Id == "climate.valley");
    return Data;
}

static void CheckBins(const Profile& ProfileData, std::array<unsigned, 4> Ends)
{
    assert(ProfileData.PeriodSeconds == 14400 && ProfileData.TransitionSeconds == 1200);
    for (unsigned Index = 0; Index < Ends.size(); ++Index)
    {
        const auto Begin = Index ? Ends[Index - 1] : 0;
        assert(ProfileData.Bins[Index] == Ends[Index] - Begin);
        for (unsigned Bin = Begin; Bin < Ends[Index]; ++Bin)
            assert(Weather::Select(ProfileData.Bins, Bin) == static_cast<Event>(Index));
    }
    assert(!Weather::Select(ProfileData.Bins, 10000));
}

int main(int argc, char** argv)
{
    assert(argc == 6);
    auto Contrast = Load(argv[1], "crossing-1");
    const auto Shared = Load(argv[2], "crossing-shared-1");
    const auto Third = Load(argv[3], "crossing-heath-1");
    assert(Contrast.ForPlace("fixture.neighbor")->Id == "weather.neighbor");
    assert(Contrast.ForRegion("weather.neighbor")->Id == "climate.rain");
    assert(Shared.ForPlace("fixture.home") == Shared.ForPlace("fixture.neighbor"));
    assert(Third.ForPlace("fixture.neighbor")->Id == "weather.neighbor");
    assert(Third.ForRegion("weather.neighbor")->Id == "climate.heath");
    CheckBins(*Contrast.ForRegion("weather.valley"), {4500, 7500, 9000, 10000});
    CheckBins(*Contrast.ForRegion("weather.neighbor"), {0, 0, 10000, 10000});
    CheckBins(*Third.ForRegion("weather.neighbor"), {1250, 3500, 6000, 10000});

    // Observations are descriptive. Only the exhaustive bin checks pin percentages.
    std::array<unsigned, 4> Counts{};
    const auto& Valley = *Contrast.ForRegion("weather.valley");
    for (unsigned Slot = 0; Slot < 10000; ++Slot)
    {
        const auto Draw = Weather::Draw(61226, "weather.valley", Slot);
        const auto Selected = Weather::Select(Valley.Bins, Draw);
        assert(Selected);
        ++Counts[static_cast<unsigned>(*Selected)];
    }
    std::cout << "Observed weather.valley over 10000 periods at seed 61226";
    for (auto Count : Counts) std::cout << ' ' << Count;
    std::cout << '\n';

    for (int Index : {4, 5})
    {
        std::string Error;
        assert(!Import(Read(argv[Index]), Contrast, Error));
        assert(!Error.empty() && Contrast.Revision == "crossing-1");
        assert(Contrast.ForRegion("weather.neighbor")->Id == "climate.rain");
        std::cout << "Rejected " << Error << '\n';
    }
}
