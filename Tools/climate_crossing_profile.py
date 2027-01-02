"""Compare the predecessor and 1, 10, 100 extra climate definitions.

python3 -B Tools/climate_crossing_profile.py before/measurement.json \
    {1,10,100}-first/measurement.json {1,10,100}-last/measurement.json

Use raw measurement states from separate solo runs on the same machine,
with bend_route.profile_script(order, streaming=True, matched=True) and fixed=False.
Only change the climate setup before movement. Keep package pins, hardware
and audio/visual review beside the states. On Mac, rss_bytes stores the process physical
footprint at each stop. Report every interval and check the live frame ceiling.
"""
import argparse
import json
from pathlib import Path

from bend_report import _analyze, _count, _detail, _expect, _require
from bend_route import check_route, profile_script


CASES = tuple((n, position) for position in ("first", "last") for n in (1, 10, 100))


def _label(row, field):
    value = row.get(field)
    _require(isinstance(value, str) and value.strip(), f"missing {field}")
    return value


def _climate(trial, extra, position):
    trace = trial.get("climate")
    _require(isinstance(trace, dict), "missing climate trace")
    _expect(trace, extra=extra, samples=2, presentations=1, peak_samples=2,
            peak_presentations=1, duplicates=0, order=position, peak_voices=1)
    legs = trace.get("legs")
    phases = trial["phases"]
    _require(isinstance(legs, list) and len(legs) == len(phases), "incomplete climate trace")
    summary = {key: trace[key] for key in ("samples", "presentations", "peak_samples",
                                          "peak_presentations", "peak_voices", "duplicates")}
    for i, (leg, phase) in enumerate(zip(legs, phases)):
        region = "weather.home" if i % 2 else "weather.neighbor"
        _require(isinstance(leg, dict), f"missing {phase['name']} weather")
        wet = 0 if i % 2 else 1
        _expect(leg, name=phase["name"], region=region, voices=wet, playing=wet)
        counts = dict(effects=_count(leg, "effects"), voices=leg["voices"])
        _require(counts["effects"] <= phase["components"],
                 f"{phase['name']}: impossible live counts")
        _expect(leg, **summary.setdefault(region, counts))
    return dict(revision=_label(trace, "revision"), **summary)


def _run(trial, build):
    # Both packages stream meshes. The original Bend comparison uses an eager control.
    result = _analyze(trial)
    result.update(build=build, detail=_detail(trial), objects=trial["objects"],
                  instances=trial["instances"], crossings=trial["crossings"])
    for start, side in enumerate(("neighbor", "home")):
        rss = [p["rss_bytes"] for p in trial["phases"][start::2]]
        # Center the equally spaced warm trips so the intercept cancels (Python 3.9).
        offsets = [trip - (2 + len(rss)) / 2 for trip in range(2, len(rss) + 1)]
        slope = sum(x * y for x, y in zip(offsets, rss[1:])) / sum(x*x for x in offsets)
        result[side]["slope_bytes_per_trip"] = slope
        result[side]["rss_by_trip"] = rss
    return result


def _delta(run, reference):
    return {group: {key: value - reference[group][key] for key, value in run[group].items()
                    if key != "rss_by_trip"}
            for group in ("all", "cold", "warm", "home", "neighbor")}


def compare(before, *states):
    """Validate real route observations and retain every interval strictly over 50 ms."""
    _require(isinstance(before, dict) and isinstance(before.get("settlement"), dict),
             "missing predecessor settlement")
    order = before["settlement"].get("order")
    control = check_route(before, order)
    _require("climate" not in control, "scaled predecessor")
    runs = {"before": _run(control, _label(before, "build"))}
    _require(len(states) == len(CASES), "expected both catalog orders at each scale")
    for (extra, position), state in zip(CASES, states):
        key = f"{extra}-{position}"
        trial = check_route(state, order)
        _require(trial["areas"] == control["areas"], "different settlement histories")
        run = _run(trial, _label(state, "build"))
        # A fast outbound leg can be hidden by the slower return. Count real
        # frames on each leg, allowing a frame at each measurement boundary.
        for phase in trial["phases"]:
            _require(phase["frames"] <= phase["elapsed_ms"] * .120 + 2,
                     f"{key} {phase['name']}: exceeded 120 Hz live frame limit")
        _require(run["build"] != runs["before"]["build"], "same before and after build")
        _require(run["detail"]["vertices"] == runs["before"]["detail"]["vertices"],
                 "different visible geometry")
        run["climate"] = _climate(trial, extra, position)
        frames = run["all"]["frames"]
        run["reads"] = _count(trial["climate"], "reads", frames)
        run["reads_per_frame"] = run["reads"] / frames
        if key != "1-first":
            _expect(run, build=runs["1-first"]["build"], climate=runs["1-first"]["climate"])
            for side in ("neighbor", "home"):
                base = runs["1-first"][side]
                _expect(run[side], fixture_components=base["fixture_components"],
                        warm_components=base["warm_components"])
        runs[key] = run
    return dict(order=order, runs=runs,
                vs_before={k: _delta(v, runs["before"]) for k, v in runs.items() if k != "before"},
                vs_one={f"{n}-{p}": _delta(runs[f"{n}-{p}"], runs[f"1-{p}"])
                        for n, p in CASES if n != 1},
                vs_first={f"{n}-last": _delta(runs[f"{n}-last"], runs[f"{n}-first"])
                          for n, p in CASES if p == "last"},
                notes=["Changes subtract the reference. Warm covers trips 2 through 20.",
                       "Run keys show extra definitions and active pair position. Reads are run totals.",
                       "Nearest ranks. Zero-based hitch indexes within each leg.",
                       "Mac physical footprint slopes use least squares on warm endpoints by side.",
                       "Footprint drift alone cannot identify a leak. Repeat matched solo runs."])


def measured(paths):
    """Require seven separate, matching solo recordings with package identities."""
    _require(len(paths) == 1 + len(CASES), "need predecessor and all six scale runs")
    _require(len({p.resolve().parent for p in paths}) == len(paths), "reused run")
    origins, states = [], []
    for index, path in enumerate(paths):
        _require(path.name == "measurement.json" and not path.is_symlink(), "expected measurement")
        state = json.loads(path.read_bytes())
        origin = json.loads((path.parent / "origin.json").read_bytes())
        mode = "streaming" if not index else "streaming-%d-%s" % CASES[index - 1]
        _expect(origin, build=_label(state, "build"), mode=mode, driver="bend_route.py",
                order=state["settlement"]["order"])
        case = CASES[index - 1] if index else None
        expected = profile_script(origin["order"], True, case, matched=True)
        _require((path.parent / "walk.txt").read_text() == expected.strip() + "\nwait 0.2\nexit\n",
                 "different timing script")
        for key in ("hardware", "revision", "package"):
            _label(origin, key)
        digest = origin["package"]
        _require(len(digest) == 64 and set(digest) <= set("0123456789abcdef"), "invalid package hash")
        if index:
            _expect(origin, hardware=origins[0]["hardware"], order=origins[0]["order"])
            _require(digest != origins[0]["package"], "reused predecessor package")
        if index > 1:
            _expect(origin, revision=origins[1]["revision"], package=origins[1]["package"])
        origins.append(origin)
        states.append(state)
    return dict(compare(*states), origins=origins)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    names = ["before"] + [f"{n}-{p}" for n, p in CASES]
    for name in names:
        parser.add_argument(name, type=Path)
    paths = vars(parser.parse_args())
    report = measured([paths[name] for name in names])
    print(json.dumps(report, allow_nan=False, indent=2))
