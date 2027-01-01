#include "../Game/Yonderwood/Source/Yonderwood/Footing.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <iostream>

namespace {
using namespace Farm::Footing;

constexpr double Edge = 497;
constexpr int Board = 31, Bank = 47;

double Deck(double distance) {
    return -518 + 36 * std::cos(distance * .00315);
}

struct Stretch {
    XY Center, Axis;
    double Lift;

    XY Point(double along) const {
        return {Center.X + along * Axis.X, Center.Y + along * Axis.Y};
    }

    Support operator()(XY p) const {
        const double along = (p.X - Center.X) * Axis.X + (p.Y - Center.Y) * Axis.Y;
        assert(std::abs(along) <= 600);
        // Inverse rotation can put an exactly-on-edge point a few ulps
        // outside. Retain the inclusive tie rule used by the deck.
        if (std::abs(along) <= Edge + 1.e-9)
            return {Lift + Deck(along), 11, Board};
        return {Lift - 525, along < 0 ? 12 : 13, Bank};
    }
};

struct Hit { double Time; int Material; };

// Independent of segment subdivision. Solve the descending arc against the
// exact cosine until the edge, then against the flat bank if still in flight.
Hit Reference(double start, double speed) {
    const double z = Deck(start);
    auto gap = [&](double t) {
        return z + 306*t - 465*t*t - Deck(start + speed*t);
    };
    double lo = 306./930, hi = (Edge - start)/speed;
    assert(lo < hi && gap(lo) > 0);
    if (gap(hi) > 0) {
        const double t = (306 + std::sqrt(306*306 + 1860*(z + 525)))/930;
        assert(t > hi);
        return {t, Bank};
    }
    for (int i = 0; i < 55; ++i) {
        const double mid = (lo + hi)/2;
        if (gap(mid) > 0) lo = mid;
        else hi = mid;
    }
    return {hi, Board};
}

double Frame(int hz, int index) {
    constexpr double hitch[] = {1./60, .2, 1./60, 1./120};
    return hz ? 1./hz : std::min(.08, hitch[index % 4]);
}

void CheckPoint(const Event& event, XY expected, const Stretch& route) {
    assert(std::hypot(event.At.X - expected.X, event.At.Y - expected.Y) < .007);
    const Support sampled = route(event.At);
    assert(event.Floor.Material == sampled.Material && event.Floor.Region == sampled.Region);
    assert(std::abs(event.Floor.Z - sampled.Z) < .003);
}

bool Replay(const Stretch& route, double start, double speed, int side, int hz,
            Hit hit, double& worst) {
    auto point = [&](double t) { return route.Point(side * (start + speed*t)); };
    State s = Spawn(point(0), route(point(0)));
    int launches = 0, impacts = 0;
    bool wrong = false;
    double t = 0;
    // Complete the impact frame, then keep jump held through a long stop.
    for (int frame = 0; frame < 160 && !impacts; ++frame) {
        const double dt = Frame(hz, frame);
        const int n = static_cast<int>(std::ceil(speed * dt / 7));
        for (int k = 1; k <= n; ++k) {
            const XY to = point(t + dt*k/n);
            const Result r = TryMove(s, to, dt/n, speed, true, true, route);
            assert(r.Accepted && r.Count >= 0 && r.Count <= 2);
            for (int i = 0; i < r.Count; ++i) {
                const Event& e = r.Events[i];
                if (e.Type == Kind::Takeoff) {
                    ++launches;
                    assert(launches == 1 && e.Id == 1 && e.Time == 0);
                    assert(e.Floor.Material == Board);
                    CheckPoint(e, point(0), route);
                } else {
                    ++impacts;
                    assert(e.Type == Kind::Landing && e.Id == 2 && e.VZ < 0);
                    assert(launches == 1 && impacts == 1 && e.Floor.Material == hit.Material);
                    const double error = std::abs(e.Time - hit.Time);
                    assert(error < .00001);
                    worst = std::max(worst, error);
                    CheckPoint(e, point(hit.Time), route);
                    wrong = route(point(t + dt)).Material != e.Floor.Material;
                }
            }
        }
        t += dt;
        assert(t < 1);
    }
    assert(launches == 1 && impacts == 1);
    for (int i = 0; i < 16; ++i) {
        const Result r = TryMove(s, point(t), .05, speed, true, true, route);
        assert(r.Accepted && r.Count == 0 && !s.Airborne && s.Sequence == 2);
        assert(std::abs(s.Z - route(point(t)).Z) < .003);
    }
    return wrong;
}

void Suite(const Stretch& route, const char* name) {
    constexpr int rates[] = {20, 30, 60, 120, 144, 0};
    constexpr std::array<int, 6> expected{4, 6, 4, 4, 4, 6};
    std::array<int, 6> misses{};
    struct Profile { double Speed, Start; };
    constexpr Profile cases[] = {{328, 257}, {452, 158}, {630, 18}};
    int total = 0, wrong = 0;
    double worst = 0;
    for (auto p : cases) {
        for (int delta : {0, 2}) {
            const double start = p.Start + delta;
            const Hit hit = Reference(start, p.Speed);
            assert(hit.Material == (delta ? Bank : Board));
            for (int side : {-1, 1}) {
                for (std::size_t i = 0; i < misses.size(); ++i) {
                    if (Replay(route, start, p.Speed, side, rates[i], hit, worst)) {
                        ++misses[i];
                        ++wrong;
                    }
                    ++total;
                }
            }
        }
    }
    assert(total == 72 && misses == expected);
    std::cout << name << " bridge passed " << total << " single takeoff/landing pairs. "
              << "0 wrong surfaces at contact. Frame-end sampling would miss " << wrong
              << " (" << misses[1] << " at 30 Hz). Worst timing error " << worst << " s.\n";
}
// At the exact endpoint the sampler owns the boundary. A descending
// foot touches a level or raised deck there. If the bank drops away
// precisely at that point, flight continues until the lower landing.
void Endpoint() {
    for (double z : {0., -518., 840.}) {
        for (double x : {0., -4847., 813.}) {
            for (double rise : {0., 11., -11.}) {
                auto ground = [=](XY p) {
                    return p.X < x ? Support{z, 0, Bank} : Support{z + rise, 1, Board};
                };
                const XY from{x - 5.125, 0.}, to{x, 0.};
                State s = Spawn(from, ground(from));
                s.Airborne = true;
                s.VZ = -128.;
                s.Z = s.ViewZ = z + std::max(0., rise) + 2. + 465./4096.;
                const auto r = TryMove(s, to, 1./64, 328., false, true, ground);
                assert(r.Accepted && s.Airborne == (rise < 0.));
                assert(r.Count == (rise < 0. ? 0 : 1));
                if (r.Count) {
                    const Event& e = r.Events[0];
                    assert(e.Type == Kind::Landing && e.Floor.Material == Board);
                    assert(e.At.X == x && e.Time == 1./64 && s.Z == z + rise);
                }
                const auto stop = TryMove(s, to, .08, 328., false, true, ground);
                assert(stop.Accepted && !s.Airborne && s.Sequence == 1);
                assert(stop.Count == (rise < 0. ? 1 : 0));
            }
        }
    }
    std::cout << "27 exact deck endpoint cases passed.\n";
}
} // namespace

int main() {
    Endpoint();
    Suite({{-5344, -1016}, {1, 0}, 0}, "Original");
    Suite({{813, 2471}, {-.6, .8}, 840}, "Transformed");
}
