#include "../Game/Yonderwood/Source/Yonderwood/WeatherDraw.h"
#include <cassert>
#include <cstdlib>
#include <iostream>

using Farm::Climate::Event;
using Farm::Weather::Draw;
using Farm::Weather::Select;

int main()
{
    // Independent integer vectors, including keys that would alias if truncated.
    static_assert(Draw(0, "weather.valley", 0) == 2155);
    static_assert(Draw(1ULL << 32, "weather.valley", 0) == 6469);
    static_assert(Draw(UINT64_MAX, "weather.valley", INT64_MAX) == 4378);
    static_assert(Draw(61226, "weather.valley", 1LL << 32) == 701);
    constexpr std::array<std::uint16_t, 6> valley{6728, 6885, 4525, 2009, 5058, 2927};
    std::srand(17);
    const auto expected = std::rand();
    std::srand(17);
    for (int period = 5; period >= 0; --period)
    {
        assert(Draw(61226, "weather.valley", period) == valley[period]);
        assert(Draw(61226, "weather.neighbor", 4) == 8012);
        assert(Draw(61226, "weather.home", 4) == 5053);
    }
    assert(std::rand() == expected);
    for (int period = 0; period < 6; ++period)
    {
        (void)std::rand();
        assert(Draw(61226, "weather.valley", period) == valley[period]);
    }

    constexpr std::array<std::uint16_t, 4> bins{4500, 3000, 1500, 1000};
    constexpr std::array<Event, 4> order{Event::Clear, Event::Overcast, Event::Rain, Event::Mist};
    std::array<std::uint16_t, 4> counts{};
    for (std::uint32_t draw = 0; draw < 10000; ++draw)
    {
        const auto event = Select(bins, draw);
        assert(event == (draw < 4500 ? Event::Clear : draw < 7500 ? Event::Overcast :
                         draw < 9000 ? Event::Rain : Event::Mist));
        ++counts[static_cast<unsigned>(*event)];
        for (unsigned i = 0; i < order.size(); ++i)
        {
            std::array<std::uint16_t, 4> forced{};
            forced[i] = 10000;
            assert(Select(forced, draw) == order[i]);
        }
    }
    assert(counts == bins);
    assert(!Select(bins, 10000));
    assert(!Select(bins, UINT32_MAX));
    assert(!Select({9999, 0, 0, 0}, 0));
    assert(!Select({10000, 0, 0, 1}, 0));
    assert(!Select({65535, 10001, 0, 0}, 0)); // A 16-bit total would wrap to 10000.
    std::cout << "Weather draw vectors and stream independence passed. Bins";
    for (auto count : counts) std::cout << ' ' << count;
    std::cout << ". All four forced profiles passed.\n";
}
