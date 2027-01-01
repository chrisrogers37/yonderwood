"""python3 -B Tools/bend_report.py before.json after.json > report.json

Use raw capture-free measurement states. Keep driver, hardware, package and
solo-run evidence alongside this report. Pause, restore, audio and visual
checks use the separate fixed-step walk. Timings here are descriptive.
"""
import argparse
import json
import math
from pathlib import Path
from statistics import median

from bend_route import check_route


def _require(condition, message):
    if not condition:
        raise AssertionError(message)


def _count(row, key, minimum=1):
    value = row.get(key)
    _require(type(value) is int and minimum <= value < 2**64, f"{row.get('name', 'trial')}.{key}")
    return value


def _expect(row, **fields):
    for key, value in fields.items():
        actual = row.get(key)
        _require(type(actual) is type(value) and actual == value,
                 f"{row.get('name', 'trial')}.{key}: expected {value!r}, got {actual!r}")


def _detail(trial):
    bend = trial.get("bend")
    _require(isinstance(bend, dict), "missing candidate detail trace")
    legs = bend.get("legs")
    phases = trial["phases"]
    _require(isinstance(legs, list) and len(legs) == len(phases), "missing detail legs")
    _expect(bend, stale=0, duplicates=0, gaps=0)
    # Four initial sections, then at least four cleared and four built per leg.
    operations = _count(bend, "operations", 4 + 8 * len(legs))
    overruns = _count(bend, "overruns", 0)
    maximum = bend.get("max_ms")
    _require(type(maximum) in (float, int) and 0 < maximum < math.inf, "invalid work clock")
    vertices = {}
    for i, (leg, phase) in enumerate(zip(legs, phases)):
        _require(isinstance(leg, dict), f"missing detail for {phase['name']}")
        side = "home" if i % 2 else "neighbor"
        _expect(leg, name=phase["name"], place="fixture." + side, pool=8,
                home=4 if i % 2 else 0, neighbor=0 if i % 2 else 4,
                vertices=vertices.setdefault(side, _count(leg, "vertices")),
                voices=2, playing=0, plays=0, home_rings=0, neighbor_rings=0,
                raised=False, pails=1, full=True, pail=trial["pail"], rest=trial["rest"],
                stale=0, duplicates=0, gaps=0)
    return dict(vertices=vertices, operations=operations, overruns=overruns, max_ms=maximum,
                endpoints=len(legs), live_parts=4, pool=8, voices=2, plays=0, playing=0,
                stale=0, duplicates=0, gaps=0)


def _timings(phases):
    ms = sorted(t for p in phases for t in p["ms"])
    latency = sorted(t for p in phases for t in p["latency_ms"])

    def rank(values, percentile):
        return values[(len(values) * percentile - 1) // 100]

    return dict(frames=len(ms), elapsed_ms=math.fsum(ms), median_ms=median(ms),
                p95_ms=rank(ms, 95), p99_ms=rank(ms, 99), max_ms=ms[-1],
                over_50=sum(t > 50 for t in ms), inputs=len(latency),
                latency_median_ms=median(latency), latency_p95_ms=rank(latency, 95),
                latency_p99_ms=rank(latency, 99), latency_max_ms=latency[-1])


def _endpoint(phases):
    cold, *warm = phases
    rss = [p["rss_bytes"] for p in warm]
    components = warm[0]["components"]
    for phase in warm:
        _expect(phase, components=components)
    return dict(cold_rss_bytes=cold["rss_bytes"], cold_components=cold["components"],
                warm_components=components, fixture_components=cold["fixture_components"],
                warm_first_bytes=rss[0], warm_last_bytes=rss[-1], warm_median_bytes=median(rss),
                warm_min_bytes=min(rss), warm_max_bytes=max(rss), warm_range_bytes=max(rss)-min(rss),
                warm_growth_bytes=rss[-1]-rss[0])


def _analyze(trial):
    phases = trial["phases"]
    fixture = _count(trial, "components", 4)
    _expect(trial, saved=False)
    hitches = []
    for phase in phases:
        name = phase["name"]
        frames = _count(phase, "frames")
        ms = phase.get("ms")
        _require(isinstance(ms, list) and len(ms) == frames
                 and all(type(t) in (int, float) and 0 < t < math.inf for t in ms),
                 f"{name}: invalid intervals")
        elapsed = phase.get("elapsed_ms")
        _require(type(elapsed) in (int, float) and math.isfinite(elapsed)
                 and math.isclose(elapsed, math.fsum(ms), abs_tol=.001), f"{name}: elapsed mismatch")
        _require(sum(phase["latency_ms"]) <= elapsed, f"{name}: impossible latency")
        _count(phase, "rss_bytes")
        _expect(phase, fixture_components=fixture)
        _count(phase, "components", fixture)
        hitches.extend(dict(leg=name, index=i, ms=t) for i, t in enumerate(ms) if t > 50)
    return dict(all=_timings(phases), cold=_timings(phases[:2]), warm=_timings(phases[2:]),
                neighbor=_endpoint(phases[::2]), home=_endpoint(phases[1::2]), hitches=hitches)


def compare(before_state, after_state):
    """Require matched routes and report signed changes without a timing pass threshold."""
    _require(isinstance(before_state, dict) and isinstance(before_state.get("settlement"), dict),
             "missing control settlement")
    order = before_state["settlement"].get("order")
    control = check_route(before_state, order)
    candidate = check_route(after_state, order)
    _require("bend" not in control, "streaming control")
    _require(control["areas"] == candidate["areas"], "different settlement histories")
    before, after = _analyze(control), _analyze(candidate)
    after["detail"] = _detail(candidate)
    delta = {group: {k: after[group][k] - v for k, v in before[group].items()}
             for group in ("all", "cold", "warm", "home", "neighbor")}
    return dict(order=order, before=before, after=after, delta=delta,
                notes=["Delta is after minus before. Positive time changes are slower.",
                       "Cold is trip 1 including reversals. Warm is trips 2–20.",
                       "Nearest ranks. Hitch indexes start at zero within each leg.",
                       "Latency ends at simulation movement. RSS samples cover the process at endpoints.",
                       "Single paired runs cannot establish cause or exclude later growth."])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("after", type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(json.loads(args.before.read_text()), json.loads(args.after.read_text())),
                     allow_nan=False, indent=2))
