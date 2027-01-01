#include "../Game/Yonderwood/Source/Yonderwood/Footing.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
using namespace Farm::Footing;

struct Metrics {
    int walks = 0, stops = 0, jumps = 0;
    double eyeSpeed = 0, frame60 = 0, hitch = 0, lag = 0, residual = 0;
    double timeError = 0, pointError = 0;
};

Support Porch(XY p) {
    const int tread = p.X >= -546.5 ? 2 : p.X >= -581 ? 1 : 0;
    return {11.0 * tread, tread, tread ? 2 : 1};
}

Support Deck(XY p) {
    return {-518 + 36 * std::cos((p.X + 5344) * .00315), 4, 2};
}

struct Clock {
    int hz;
    int frame = 0;
    double next() {
        if (hz) return 1.0 / hz;
        return frame++ % 5 == 0 ? .08 : 1.0 / 60;
    }
};

template<class Sample>
void Walk(Metrics& m, double pace, int hz, Sample sample, XY start,
          double turn, bool reverse, bool closed) {
    State s = Spawn(start, sample(start));
    Clock clock{hz};
    auto advance = [&](double x, double dt) {
        const double eye = s.ViewZ;
        const XY to{x, start.Y};
        const Support floor = sample(to);
        const Result r = TryMove(s, to, dt, pace, false, true, sample);
        assert(r.Accepted && !s.Airborne && s.At.X == x && s.At.Y == start.Y);
        assert(std::abs(s.Z - floor.Z) < 1e-8 && s.VZ == 0);
        assert(s.Floor.Region == floor.Region && s.Floor.Material == floor.Material);
        for (int i = 0; i < r.Count; ++i) assert(r.Events[i].Type == Kind::Step);
        const double speed = std::abs(s.ViewZ - eye) / dt;
        assert(speed <= 118 + 1e-6);
        m.eyeSpeed = std::max(m.eyeSpeed, speed);
        m.lag = std::max(m.lag, std::abs(s.ViewZ - floor.Z));
    };
    auto rest = [&] {
        const double x = s.At.X, phase = s.Phase, t = s.Time;
        const auto id = s.Sequence;
        while (s.Time - t < .25 - 1e-10)
            advance(x, std::min(clock.next(), .25 - (s.Time - t)));
        assert(s.Phase == phase && s.Sequence == id && std::abs(s.Wave()) < 1e-8);
        const double error = std::abs(s.ViewZ - s.Z);
        assert(error < .1);
        m.residual = std::max(m.residual, error);
    };
    auto leg = [&](double target) {
        const double initial = s.At.X, t = s.Time;
        while (std::abs(target - s.At.X) > 1e-8) {
            const double x = s.At.X, eye = s.ViewZ;
            const double dt = std::min(clock.next(), std::abs(target - x) / pace);
            const double dx = std::copysign(dt * pace, target - x);
            const int n = static_cast<int>(std::ceil(std::abs(dx) / 7));
            for (int i = 1; i <= n; ++i) {
                const double q = x + dx * i / n;
                // Caller clips the route before submitting a blocked segment.
                if (closed && q > -465) {
                    assert(s.At.X >= -472 && s.At.X <= -465);
                    assert(std::abs(s.Time - t - (s.At.X - initial) / pace) < 1e-8);
                    rest();
                    ++m.stops;
                    return false;
                }
                advance(q, dt / n);
            }
            const double shift = std::abs(s.ViewZ - eye);
            if (hz == 60) m.frame60 = std::max(m.frame60, shift);
            if (!hz) m.hitch = std::max(m.hitch, shift);
        }
        assert(std::abs(s.Time - t - std::abs(target - initial) / pace) < 1e-8);
        return true;
    };
    const bool arrived = leg(turn);
    assert(arrived == !closed);
    if (!arrived) return;
    if (!reverse) rest();
    const bool returned = leg(start.X);
    assert(returned);
    rest();
    ++m.walks;
}

void Jump(Metrics& m, double pace, int hz, double grade) {
    // Tilt along a translated, rotated axis. Material just beyond contact
    // differs from the one at contact, without any discontinuity in height.
    const XY origin{1234, -766};
    const double hit = 2 * (306 - grade * pace) / 930;
    const double range = pace * hit;
    const auto along = [&](double d) { return XY{origin.X + .6*d, origin.Y + .8*d}; };
    const auto sample = [&](XY p) {
        const double d = .6*(p.X - origin.X) + .8*(p.Y - origin.Y);
        return Support{75 + grade*d, 9, d > range + .01 ? 5 : 3};
    };
    State s = Spawn(origin, sample(origin));
    Clock clock{hz};
    int launches = 0, impacts = 0;
    double t = 0;
    while (t < 1) {
        const double dt = clock.next();
        const int n = static_cast<int>(std::ceil(pace * dt / 7));
        for (int i = 0; i < n; ++i) {
            t += dt / n;
            const Result r = TryMove(s, along(pace*t), dt/n, pace, true, true, sample);
            assert(r.Accepted && std::abs(s.Time - t) < 1e-8);
            for (int k = 0; k < r.Count; ++k) {
                const Event& e = r.Events[k];
                if (e.Type == Kind::Takeoff) {
                    assert(e.Time == 0 && e.Id == 1);
                    ++launches;
                } else if (e.Type == Kind::Landing) {
                    ++impacts;
                    const XY expected = along(range);
                    const double error = std::hypot(e.At.X - expected.X, e.At.Y - expected.Y);
                    assert(e.Id == 2 && e.Floor.Region == 9 && e.Floor.Material == 3);
                    assert(std::abs(e.Floor.Z - sample(expected).Z) < 1e-5);
                    assert(std::abs(e.Time - hit) < 1e-7 && error < 1e-4);
                    m.timeError = std::max(m.timeError, std::abs(e.Time - hit));
                    m.pointError = std::max(m.pointError, error);
                } else {
                    assert(e.Time >= hit + .25 - 1e-7);
                }
            }
            const double z = t < hit ? 75 + 306*t - 465*t*t : sample(s.At).Z;
            assert(std::abs(s.Z - z) < 1e-5);
            if (std::abs(t - hit) > 1e-7) assert(s.Airborne == (t < hit));
        }
    }
    assert(launches == 1 && impacts == 1);
    ++m.jumps;
}
// A launch immediately after a step must carry the remaining visual offset
// through the arc without suddenly applying it to the camera.
void StepLaunch() {
    for (double rise : {-22., 22.}) {
        auto sample = [rise](XY p) {
            return p.X < 0. ? Support{0., 1, 1} : Support{rise, 2, 2};
        };
        State s = Spawn({-3., 0.}, sample({-3., 0.}));
        const auto step = TryMove(s, {0., 0.}, 3./328., 328., false, false, sample);
        assert(step.Accepted && s.Z == rise && std::abs(s.ViewZ) < .01);
        for (int i = 0; i < 60; ++i) {
            const double offset = s.ViewZ - s.Z;
            const auto r = TryMove(s, s.At, 1./60., 328., true, true, sample);
            assert(r.Accepted && std::abs(s.ViewZ - s.Z - offset) <= 118./60. + 1.e-8);
        }
        assert(s.Sequence == 2 && !s.Airborne && std::abs(s.ViewZ - s.Z) < .01);
    }
}

// Sustain a grade faster than the visual filter can track, then abruptly
// stop, launch in place or reverse. Inspect every substep, including impact.
double Steep(int hz, double grade) {
    const auto sample = [grade](XY p) { return Support{75. + grade * p.X, 7, 1}; };
    constexpr double pace = 630.;
    double peak = 0.;
    for (int direction : {1, -1}) {
        State s = Spawn({}, sample({}));
        Clock clock{hz};
        int launches = 0, impacts = 0;
        auto leg = [&](double duration, int sign, bool jump) {
            double left = duration;
            while (left > 1.e-10) {
                const double dt = std::min(clock.next(), left);
                const int n = sign ? static_cast<int>(std::ceil(pace * dt / 7)) : 1;
                for (int i = 0; i < n; ++i) {
                    const double offset = s.ViewZ - s.Z;
                    const XY to{s.At.X + sign * pace * dt / n, 0.};
                    const Result r = TryMove(s, to, dt/n, pace, jump, jump, sample);
                    assert(r.Accepted && s.At.X == to.X);
                    for (int j = 0; j < r.Count; ++j) {
                        if (r.Events[j].Type == Kind::Takeoff) ++launches;
                        if (r.Events[j].Type == Kind::Landing) ++impacts;
                    }
                    const double next = s.ViewZ - s.Z;
                    peak = std::max(peak, std::abs(next));
                    assert(peak < 7.1);
                    if (!sign) assert(std::abs(next - offset) <= 118. * dt/n + 1.e-8);
                    if (!s.Airborne) assert(s.Z == sample(to).Z);
                }
                left -= dt;
            }
        };
        leg(1., direction, false);
        assert(std::abs(s.At.X - direction * pace) < 1.e-7);
        if (direction > 0) {
            leg(.25, 0, false);
            assert(std::abs(s.ViewZ - s.Z) < .1);
        }
        leg(1., 0, true);
        assert(launches == 1 && impacts == 1 && !s.Airborne);
        leg(1., -direction, false);
        leg(1., direction, false);
        leg(.25, 0, false);
        assert(std::abs(s.ViewZ - s.Z) < .1);
    }
    return peak;
}
} // namespace

int main() {
    StepLaunch();
    double peak = 0.;
    for (int hz : {15, 30, 60, 120, 144, 0})
        for (double grade : {-.56, .56})
            peak = std::max(peak, Steep(hz, grade));
    std::printf("24 steep slope runs passed. Peak visual offset %.3f cm.\n", peak);
    Metrics m;
    for (double pace : {328., 452., 630.}) {
        for (int hz : {30, 60, 120, 0}) {
            Walk(m, pace, hz, Porch, {-660, -2984}, -340, false, false);
            Walk(m, pace, hz, Porch, {-660, -2984}, -340, false, true);
            for (bool reverse : {false, true})
                Walk(m, pace, hz, Deck, {-5800, -1016}, -5450, reverse, false);
            for (double grade : {-.1, .1}) Jump(m, pace, hz, grade);
        }
    }
    assert(m.walks == 36 && m.stops == 12 && m.jumps == 24);
    std::printf("Slopes passed %d round trips, %d blocked stops, %d jumps. Max base %.3f cm/s, "
                "60 Hz %.3f cm/frame, hitch %.3f cm/frame, lag %.3f cm, settled %.4f cm. "
                "Max impact error %.3g s, %.3g cm.\n",
                m.walks, m.stops, m.jumps, m.eyeSpeed, m.frame60, m.hitch, m.lag,
                m.residual, m.timeError, m.pointError);
}
