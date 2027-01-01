#include "../Game/Yonderwood/Source/Yonderwood/BendOwnership.h"
#include <cassert>
#include <iostream>

using Farm::Bend::Ownership;

int main()
{
    const std::string home = "fixture.home", neighbor = "fixture.neighbor";
    for (bool reversed : {false, true})
    {
        Ownership detail;
        assert(!detail.Acquire(0, 0) && !detail.Retire(1, 0));
        assert(!detail.Bind(home, home) && !detail.Bind("", neighbor));
        assert(!detail.Bind(home, "") && !detail.Bind("home", neighbor));
        assert(!detail.Bind(home, "fixture..neighbor"));
        assert(detail.Bind(reversed ? neighbor : home, reversed ? home : neighbor));
        assert(detail.Id(reversed) == home && detail.Id(!reversed) == neighbor);
        for (int bad : {-1, 2, 4})
        {
            assert(detail.Id(bad).empty() && detail.Count(bad) == 0);
            assert(!detail.Acquire(bad, 0) && !detail.Retire(bad, 0));
            assert(!detail.Live(detail.Ticket(bad, 0)));
        }
        for (int bad : {-1, 4})
        {
            assert(!detail.Acquire(1, bad) && !detail.Retire(1, bad));
            assert(!detail.Live(detail.Ticket(1, bad)));
        }

        // Keep one slot occupied while the other owner comes and goes.
        const int away = !reversed;
        assert(detail.Acquire(reversed, 0));
        const auto keeper = detail.Ticket(reversed, 0);
        assert(!detail.Bind(neighbor, home) && !detail.Bind(home, neighbor));
        assert(detail.Live(keeper) && detail.Id(reversed) == home);
        auto previous = detail.Ticket(away, 0);
        for (int trip = 0; trip < 20; ++trip)
        {
            for (int part = 0; part < 4; ++part)
            {
                assert(detail.Acquire(away, part));
                assert(!detail.Acquire(away, part));
                assert(detail.Count(away) == part + 1);
            }
            assert(!detail.Live(previous));
            previous = detail.Ticket(away, 0);
            assert(detail.Live(previous));
            auto wrong = previous;
            wrong.Owner = reversed;
            assert(!detail.Live(wrong));
            wrong = previous;
            wrong.Part = 1;
            assert(!detail.Live(wrong));
            for (int part = 3; part >= 0; --part)
            {
                const auto old = detail.Ticket(away, part);
                assert(detail.Live(old) && detail.Retire(away, part));
                assert(!detail.Live(old) && !detail.Retire(away, part));
                assert(!detail.Has(away, part) && detail.Count(away) == part);
            }
            assert(detail.Live(keeper) && detail.Count(reversed) == 1);
        }
        detail = {};
        assert(detail.Bind(home, neighbor) && detail.Acquire(reversed, 0));
        assert(!detail.Live(keeper));
    }
    std::cout << "Bend ownership passed both orders and 20 returns each.\n";
}
