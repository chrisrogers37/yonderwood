#include "../Game/Yonderwood/Source/Yonderwood/WeatherTransition.h"
#include <cassert>
#include <cmath>

using Farm::Climate::Environment;
using Farm::Climate::Event;
using Farm::Weather::Sample;
using Farm::Weather::Transition;

static void Exact(const Sample& sample, const Environment& expected)
{
    assert(sample.Cloud == expected.Cloud && sample.Precipitation == expected.Precipitation);
    assert(sample.Mist == expected.Mist && sample.Wind == expected.Wind);
}

int main()
{
    Farm::Climate::Profile profile{};
    profile.PeriodSeconds = 14400;
    profile.TransitionSeconds = 1200;
    profile.Conditions = {{{0.15,0,0,0.85}, {0.8,0,0.08,1}, {1,0.85,0.16,1.35}, {0.55,0,0.8,0.55}}};
    constexpr Event events[] = {Event::Clear, Event::Overcast, Event::Rain, Event::Mist};
    for (Event previous : events)
    for (Event current : events)
    {
        const auto& from = profile.Conditions[static_cast<std::size_t>(previous)];
        const auto& to = profile.Conditions[static_cast<std::size_t>(current)];
        const auto first = Transition(profile, 0, 0, previous, current, Event::Mist);
        assert(first.Previous == current && first.Blend == 1);
        Exact(first, to);
        Exact(Transition(profile, 1, 14399, Event::Clear, previous, current), from);
        Exact(Transition(profile, 2, 0, previous, current, Event::Mist), from);
        Exact(Transition(profile, 2, 1200, previous, current, Event::Mist), to);

        double last = 0;
        for (int second = 0; second <= 1201; ++second)
        {
            const auto s = Transition(profile, 2, second, previous, current, Event::Mist);
            assert(s.Period == 2 && s.Previous == previous && s.Current == current && s.Next == Event::Mist);
            assert(s.Blend >= last && s.Blend <= 1);
            last = s.Blend;
            if (previous == current || second >= 1200)
            {
                assert(s.Blend == 1);
                Exact(s, to);
            }
            else if (second == 0) assert(s.Blend == 0);
            else if (second == 300) assert(s.Blend == 0.15625);
            else if (second == 600) assert(s.Blend == 0.5);
            else if (second == 900) assert(s.Blend == 0.84375);

            const auto check = [&](double value, double a, double b, double limit) {
                assert(value >= 0 && value <= limit);
                assert(std::abs(value - ((1 - s.Blend) * a + s.Blend * b)) < 1e-14);
            };
            check(s.Cloud, from.Cloud, to.Cloud, 1);
            check(s.Precipitation, from.Precipitation, to.Precipitation, 1);
            check(s.Mist, from.Mist, to.Mist, 1);
            check(s.Wind, from.Wind, to.Wind, 2);
        }
    }

    profile.TransitionSeconds = 1;
    profile.Conditions[0] = {0,0,0,0};
    profile.Conditions[2] = {1,1,1,2};
    const auto half = Transition(profile, 5, 0.5, Event::Clear, Event::Rain, Event::Clear);
    Exact(half, {0.5,0.5,0.5,1});
    profile.TransitionSeconds = 0;
    Exact(Transition(profile, 5, 0, Event::Clear, Event::Rain, Event::Clear), profile.Conditions[2]);
}
