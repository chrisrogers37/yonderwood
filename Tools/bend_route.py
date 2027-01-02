"""Matched, capture-free west-road travel for the eager and streaming packages."""
from math import isfinite, remainder

TRIPS = 20
ORDERS = ("home-first", "neighbor-first")
# Pin both packages to the settlement rehearsal's world transform (centimetres).
SEAM = (-14900, -650, -560)
START, BELL_X, EDGE = 500, 320, 60
LEGS = tuple(
    (f"{name}-{trip:02d}", (sign*EDGE, -sign*EDGE, sign*START) if trip == 1 else (sign*START,))
    for trip in range(1, TRIPS+1)
    for name, sign in (("out", -1), ("back", 1))
)
CROSSINGS = TRIPS*2 + 4  # Two extra crossings on each of the first two legs.


def point(x, y=0):
    return SEAM[0]+x, SEAM[1]+y


def profile_script(order, streaming=False, climate=None, *, matched=False):
    """Run via probe.run(..., fixed=False, seconds=240) in a fresh process."""
    from scenarios import Walk

    if order not in ORDERS:
        raise ValueError("unknown registration order")
    w = Walk().at(*point(START)).key("H").look(180, -10)
    mode = ("bend",) if streaming else ()
    if climate is not None:
        extra, position = climate
        if not streaming or extra not in (1, 10, 100) or position not in ("first", "last"):
            raise ValueError("invalid climate scale")
        mode += (extra, position)
    w.do("settlement", order, 1, 4, *mode).wait(.5)
    # No strikes on either timing path. A drained procedural voice can
    # otherwise keep running on the resident build. Exercise both in bend_walk.
    for name, targets in LEGS:
        w.do("phase", name)
        for target in targets:
            # At 328 cm/s one capped 80 ms frame can span 26.24 cm.
            # Accept the existing 16 cm endpoint tolerance on both climate
            # profiles so a slow frame cannot turn the observer around.
            w.go(*point(target), 16 if matched or climate else 10)
    return w.do("phase", "end").mark("measurement").text()


def _require(ok, reason):
    if not ok:
        raise AssertionError(reason)


def _expect(row, label, **expected):
    _require(isinstance(row, dict), f"missing {label}")
    for key, value in expected.items():
        actual = row.get(key)
        _require(type(actual) is type(value) and actual == value, f"{label}.{key}: expected {value!r}")


def _number(value):
    return type(value) in (int, float) and isfinite(value)


def _check_stop(stop, previous, target, label):
    _expect(stop, label, hud=False)
    _require(all(_number(stop.get(k)) for k in ("x", "y", "z", "heading", "pitch", "distance")),
             f"{label}: invalid waypoint")
    x, y = point(target)
    _require(abs(stop["x"]-x) <= 16 and abs(stop["y"]-y) <= 16 and abs(stop["z"]-SEAM[2]) < 1,
             f"{label}: off road")
    # Each 'go' records distance since W went down. Allow tolerance at both ends.
    _require(abs(stop["distance"]-abs(target-previous)) <= 32, f"{label}: discontinuous walk")
    heading = 180 if target < previous else 0
    _require(abs(remainder(stop["heading"]-heading, 360)) <= .5 and abs(stop["pitch"]+10) <= .5,
             f"{label}: camera mismatch")


def check_route(state, order):
    """Admit the same physical route and final portable history for either package."""
    _require(order in ORDERS, "unknown registration order")
    _expect(state, "walk", resolution="1280x720", pace=328, seed=61226, blocked=0)
    trial = state.get("settlement")
    _expect(trial, "settlement", order=order, ok=True, count=1, detail=4, definitions=2,
            objects=5, instances=5, realtime=True, screenshots=0, crossings=CROSSINGS,
            place="fixture.home", second=60120, pail="fixture.home.pail.0",
            rest="fixture.home.yard.well", full=True, copies=1)
    initial, clock = trial.get("initial_hour"), state.get("clock")
    _require(_number(initial) and _number(clock) and abs(initial-16.7) < 1e-6
             and abs(clock-initial) < 1e-5, "clock mismatch")
    areas = trial.get("areas")
    _require(isinstance(areas, dict) and len(areas) == 2, "unexpected portable areas")
    for place in ("fixture.home", "fixture.neighbor"):
        _expect(areas.get(place), place, rings=0, dawns=0, last="", next=place+".yard.bell/dawn/111600")

    phases = trial.get("phases")
    _require(isinstance(phases, list) and len(phases) == len(LEGS), "incomplete route")
    previous = START
    crossings = 0
    for phase, (name, targets) in zip(phases, LEGS):
        crossings += len(targets)
        _expect(phase, name, name=name, reached=True, crossings=crossings, instances=5)
        latency, stops = phase.get("latency_ms"), phase.get("stops")
        _require(isinstance(latency, list) and len(latency) == len(targets)
                 and all(_number(t) and t >= 0 for t in latency), f"{name}: invalid input trace")
        _require(isinstance(stops, list) and len(stops) == len(targets), f"{name}: missing waypoint")
        for stop, target in zip(stops, targets):
            _check_stop(stop, previous, target, f"{name} to {target}")
            previous = target
    return trial


def record(order, streaming, climate=None, *, matched=False):
    """Profile one already verified local Mac archive. Run alone, one case per process."""
    import json
    import time
    from pathlib import Path

    import build
    from install import fingerprint
    from probe import run
    from run_settlement_profile import hardware

    version = build.version()
    evidence = build.ROOT / "Evidence" / version
    folder = build.ROOT / "Builds" / version / "Mac"
    stamp = json.loads((evidence / "package.json").read_text())
    report = json.loads((evidence / "report.json").read_text())
    _require(report["result"] == "pass" and report["build_id"] == version and not report["skipped"]
             and report["artifact"]["sha256"] == stamp["sha256"], "verify package first")

    def unchanged():
        _require(build.inputs() == stamp["inputs"] and fingerprint(folder) == stamp["sha256"],
                 "archive or inputs changed")

    def validate(states, result):
        trial = check_route(states["measurement"], order)
        _require(("bend" in trial) == streaming, "wrong residency mode")
        result["checks"].append("twenty uninterrupted returns with both bells idle")

    unchanged()
    machine = hardware()
    script = (profile_script(order, streaming, climate, matched=True) if matched or climate
              else profile_script(order, streaming))
    mode = "streaming" if streaming else "resident"
    if climate:
        mode += f"-{climate[0]}-{climate[1]}"
    out = evidence / f"bend-{order}-{mode}-{time.time_ns()}"
    result = run(folder / "Yonderwood.app", out, script, validate, seconds=300, fixed=False)
    unchanged()
    _require(result["result"] == "pass" and not result["frames"] and not any(out.glob("*.png")),
             f"invalid measurement {out}")
    fields = dict(build=version, revision=report["revision"], hardware=machine, order=order,
                  mode=mode, package=stamp["sha256"], driver=Path(__file__).name)
    (out / "origin.json").write_text(json.dumps(fields, indent=2))
    return out / "measurement.json"


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("order", choices=ORDERS)
    parser.add_argument("--streaming", action="store_true")
    args = parser.parse_args()
    print(record(args.order, args.streaming))
