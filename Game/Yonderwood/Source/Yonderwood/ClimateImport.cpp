#include "ClimateImport.h"
#include "PlaceDefinition.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <initializer_list>
#include <locale>
#include <numeric>
#include <sstream>
#include <utility>

namespace Farm::Climate
{
namespace
{
using std::string;
using std::string_view;

// Schema-directed JSON reader. No unbounded recursion or intermediate object
// map: we need duplicate keys and the original spelling of every percentage.
struct ClimateReader
{
    string_view Input;
    string& Error;

    bool Fail(const string& Path, const string& Why)
    {
        Error = Path + ": " + Why;
        return false;
    }

    void Space()
    {
        Input.remove_prefix(std::min(Input.size(), Input.find_first_not_of(" \t\r\n")));
    }

    bool Take(char C)
    {
        Space();
        if (Input.empty() || Input.front() != C) return false;
        Input.remove_prefix(1);
        return true;
    }

    // All keys and identifiers in this schema are ASCII. Decode equivalent
    // Unicode escapes before comparing keys or checking identifier uniqueness.
    bool Name(const string& Path, string& Value)
    {
        if (!Take('"')) return Fail(Path, "expected a string");
        while (!Input.empty())
        {
            unsigned char C = Input.front();
            Input.remove_prefix(1);
            if (C == '"') return true;
            if (C == '\\')
            {
                if (Input.size() < 5 || Input.front() != 'u') return Fail(Path, "invalid name escape");
                unsigned Code = 0;
                const char* End = Input.data() + 5;
                const auto Parsed = std::from_chars(Input.data() + 1, End, Code, 16);
                if (Parsed.ptr != End || Code > 126) return Fail(Path, "expected ASCII name");
                Input.remove_prefix(5);
                C = static_cast<unsigned char>(Code);
            }
            if (C < 32 || C > 126 || Value.size() >= 96) return Fail(Path, "expected at most 96 printable ASCII characters");
            Value += static_cast<char>(C);
        }
        return Fail(Path, "unterminated string");
    }

    bool Id(const string& Path, string& Value, string_view Prefix = {})
    {
        if (!Name(Path, Value)) return false;
        if (!Places::ValidId(Value) || Value.compare(0, Prefix.size(), Prefix) != 0)
            return Fail(Path, "expected a stable " + string(Prefix) + " identifier");
        return true;
    }

    template<class ReadField>
    bool Object(const string& Path, std::initializer_list<string_view> Keys, ReadField Read)
    {
        if (!Take('{')) return Fail(Path, "expected object");
        unsigned Seen = 0;
        if (!Take('}'))
        {
            do
            {
                string Key;
                if (!Name(Path, Key)) return false;
                const string Field = Path + "." + Key;
                const auto It = std::find(Keys.begin(), Keys.end(), Key);
                if (It == Keys.end()) return Fail(Field, "unsupported field");
                const auto Index = It - Keys.begin();
                if (Seen & (1u << Index)) return Fail(Field, "duplicate field");
                Seen |= 1u << Index;
                if (!Take(':')) return Fail(Field, "expected ':'");
                if (!Read(Field, Index)) return false;
            } while (Take(','));
            if (!Take('}')) return Fail(Path, "expected ',' or '}'");
        }
        unsigned Index = 0;
        for (auto Key : Keys)
            if (!(Seen & (1u << Index++))) return Fail(Path + "." + string(Key), "missing field");
        return true;
    }

    // Isolate a complete token, including any invalid suffix or unit.
    string_view Token()
    {
        Space();
        auto Value = Input.substr(0, Input.find_first_of(" \t\r\n,]}"));
        Input.remove_prefix(Value.size());
        return Value;
    }

    static bool Unsigned(string_view Value, std::uint32_t& Out)
    {
        if (Value.empty() || (Value.size() > 1 && Value.front() == '0')) return false;
        const auto End = Value.data() + Value.size();
        const auto Parsed = std::from_chars(Value.data(), End, Out);
        return Parsed.ec == std::errc{} && Parsed.ptr == End;
    }

    bool Seconds(const string& Path, std::uint32_t& Out, unsigned Minimum)
    {
        if (!Unsigned(Token(), Out) || Out < Minimum || Out > 86400)
            return Fail(Path, "expected whole world seconds from " + std::to_string(Minimum) + " to 86400");
        return true;
    }

    bool Percent(const string& Path, std::uint16_t& Out)
    {
        const auto Value = Token();
        const auto Dot = Value.find('.');
        std::uint32_t Whole = 0, Fraction = 0;
        if (!Unsigned(Value.substr(0, Dot), Whole) || Whole > 100)
            return Fail(Path, "expected 0 to 100 percent");
        if (Dot != string_view::npos)
        {
            const auto Tail = Value.substr(Dot + 1);
            if (Tail.empty() || Tail.size() > 2 || Tail.find_first_not_of("0123456789") != string_view::npos)
                return Fail(Path, "expected one or two fractional digits");
            Fraction = (Tail[0] - '0') * 10 + (Tail.size() == 2 ? Tail[1] - '0' : 0);
        }
        if (Whole == 100 && Fraction) return Fail(Path, "exceeds 100 percent");
        Out = static_cast<std::uint16_t>(Whole * 100 + Fraction);
        return true;
    }

    bool Parameter(const string& Path, double& Out, unsigned Limit)
    {
        const auto Value = Token();
        const auto Digit = [](char C) { return C >= '0' && C <= '9'; };
        const auto Dot = Value.find('.');
        if (Value.empty() || !Digit(Value.front()) ||
            Value.find_first_not_of("0123456789.eE+-") != string_view::npos ||
            (Value.front() == '0' && Value.size() > 1 && Digit(Value[1])) ||
            (Dot != string_view::npos && (Dot + 1 == Value.size() || !Digit(Value[Dot + 1]))))
            return Fail(Path, "expected nonnegative JSON number");
        std::istringstream Stream{string(Value)};
        Stream.imbue(std::locale::classic());
        if (!(Stream >> Out) || !Stream.eof() || !std::isfinite(Out) || Out < 0 || Out > Limit)
            return Fail(Path, "expected finite value from 0 to " + std::to_string(Limit));
        return true;
    }

    bool Events(const string& Path, Profile& Row)
    {
        if (!Object(Path, {"clear", "overcast", "rain", "mist"}, [&](const string& EventPath, size_t I) {
            auto& Env = Row.Conditions[I];
            double* Parameters[] = {&Env.Cloud, &Env.Precipitation, &Env.Mist, &Env.Wind};
            return Object(EventPath, {"percent", "cloud", "precipitation", "mist", "wind"},
                [&](const string& Field, size_t J) {
                    if (!J) return Percent(Field, Row.Bins[I]);
                    return Parameter(Field, *Parameters[J - 1], J == 4 ? 2 : 1);
                });
        })) return false;
        if (std::accumulate(Row.Bins.begin(), Row.Bins.end(), 0) != 10000)
            return Fail(Path, "percent values must total exactly 100");
        return true;
    }

    bool Record(const string& Path, Profile& Row)
    {
        if (!Object(Path, {"id", "period_seconds", "transition_seconds", "events"},
            [&](const string& Field, size_t I) {
                if (!I) return Id(Field, Row.Id, "climate.");
                if (I == 1) return Seconds(Field, Row.PeriodSeconds, 2);
                if (I == 2) return Seconds(Field, Row.TransitionSeconds, 1);
                return Events(Field, Row);
            })) return false;
        if (Row.TransitionSeconds >= Row.PeriodSeconds)
            return Fail(Path + ".transition_seconds", "must be shorter than period_seconds");
        return true;
    }

    bool Record(const string& Path, Region& Row)
    {
        return Object(Path, {"id", "profile"}, [&](const string& Field, size_t I) {
            return I ? Id(Field, Row.ProfileId, "climate.") : Id(Field, Row.Id, "weather.");
        });
    }

    bool Record(const string& Path, Catalog::Binding& Row)
    {
        return Object(Path, {"id", "region"}, [&](const string& Field, size_t I) {
            return I ? Id(Field, Row.RegionId, "weather.") : Id(Field, Row.PlaceId);
        });
    }

    template<class T>
    bool Table(const string& Path, std::vector<T>& Rows, string T::* Key)
    {
        if (!Take('[') || Take(']')) return Fail(Path, "expected nonempty array");
        do
        {
            const string At = Path + "[" + std::to_string(Rows.size()) + "]";
            if (Rows.size() == 256) return Fail(At, "maximum 256 records");
            T Row{};
            if (!Record(At, Row)) return false;
            for (const auto& Other : Rows)
                if (Other.*Key == Row.*Key) return Fail(At + ".id", "duplicate " + Row.*Key);
            Rows.push_back(std::move(Row));
        } while (Take(','));
        return Take(']') || Fail(Path, "expected ',' or ']'");
    }

    bool ReadCatalog(Catalog& Data)
    {
        if (Input.size() > 1024 * 1024) return Fail("$", "file exceeds 1 MiB");
        if (!Object("$", {"schema", "revision", "profiles", "regions", "places"},
            [&](const string& Field, size_t I) {
                if (!I) return Token() == "1" || Fail(Field, "expected schema 1");
                if (I == 1) return Id(Field, Data.Revision);
                if (I == 2) return Table(Field, Data.Profiles, &Profile::Id);
                if (I == 3) return Table(Field, Data.Regions, &Region::Id);
                return Table(Field, Data.Places, &Catalog::Binding::PlaceId);
            })) return false;
        Space();
        if (!Input.empty()) return Fail("$", "unexpected trailing data");

        for (const auto& Row : Data.Regions)
            if (!Data.ForRegion(Row.Id)) return Fail("$.regions[" + Row.Id + "].profile", "unknown " + Row.ProfileId);
        for (const auto& Row : Data.Places)
        {
            const string Path = "$.places[" + Row.PlaceId + "]";
            if (!Data.ForPlace(Row.PlaceId)) return Fail(Path + ".region", "unknown " + Row.RegionId);
            if (Data.ForRegion(Row.PlaceId) || std::any_of(Data.Profiles.begin(), Data.Profiles.end(),
                [&](const Profile& Entry) { return Entry.Id == Row.PlaceId; }))
                return Fail(Path + ".id", "duplicate region or profile ID");
        }
        for (const char* Place : {"valley.farm", "valley.glenoran", "fixture.home", "fixture.neighbor"})
            if (!Data.ForPlace(Place)) return Fail("$.places", string("missing assignment for ") + Place);
        if (Data.ForPlace("valley.farm") != Data.ForPlace("valley.glenoran"))
            return Fail("$.places[valley.glenoran].region", "must match valley.farm");
        return true;
    }
};
}

bool Import(std::string_view Json, Catalog& Out, std::string& Error)
{
    Catalog Candidate;
    if (!ClimateReader{Json, Error}.ReadCatalog(Candidate)) return false;
    Out = std::move(Candidate);
    Error.clear();
    return true;
}
}
