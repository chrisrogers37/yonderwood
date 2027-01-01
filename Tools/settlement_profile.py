"""Analyze serial, packaged road walks. Keep the raw run list beside this summary.

Use python3 -B Tools/settlement_profile.py < runs.json > summary.json.
Each run is one process. Its wall intervals exclude no route frames. Latency is
input to simulation, not input to display. Counts exclude the fixed host and
only the nearest neighbor is rendered. No timing threshold determines success.
"""
import json
import math
import re
import sys
from statistics import median

from settlement_walk import check_phases


PHASES = ("out", "entry", "reverse", "return")
CONTROLS = ("build", "package", "hardware", "seed", "width", "height", "camera", "clock")
ORDERS = ("home-first", "neighbor-first")
COUNTS = (1, 10, 100)
HOST_OBJECTS = 3  # Bell, pail, well. The visible neighbor adds a well. All settlements add a bell.


def cases():
    return ([("host", 0, 1)] + [(order, n, 1) for n in COUNTS for order in ORDERS]
            + [("home-first", 1, 4)])


def _label(case):
    return "/".join(map(str, case))


def _require(ok, message):
    if not ok:
        raise ValueError(message)


def _number(x):
    return type(x) in (float, int) and math.isfinite(x)


def _integer(row, field, minimum=1):
    value = row.get(field)
    _require(type(value) is int and minimum <= value < 2**64, field)
    return value


def _same(table, key, value, field):
    _require(table.setdefault(key, value) == value, f"inconsistent {field} for {key}")


def _metrics(phases):
    ms = sorted(x for phase in phases for x in phase["ms"])
    latency = sorted(x for phase in phases for x in phase["latency_ms"])
    end = phases[-1]

    def rank(values, percentile):
        return values[(len(values) * percentile - 1) // 100]

    return dict(frames=len(ms), elapsed_ms=math.fsum(ms),
                p95_ms=rank(ms, 95), p99_ms=rank(ms, 99),
                over_50=sum(x > 50 for x in ms),
                latency_ms=median(latency), latency_p95_ms=rank(latency, 95),
                rss_bytes=end["rss_bytes"], components=end["components"],
                ambient_components=end["components"] - end["fixture_components"])


def _walk(run, fixtures, instances, ambient):
    names = PHASES + tuple("warm-" + name for name in PHASES)
    phases = run.get("phases")
    check_phases(phases, run["count"], _require)
    duration = (run["finish"] - run["start"]) * 1000
    _require(math.isfinite(duration), "invalid process duration")
    result = {}
    for name, phase in zip(names, phases):
        _integer(phase, "rss_bytes")
        fixture = _integer(phase, "fixture_components")
        _require(fixture <= _integer(phase, "components"), f"{name} components")
        _same(fixtures, (run["visible"], run["detail"]), fixture, "fixture components")
        _same(ambient, (run["visible"], name.removeprefix("warm-")),
              phase["components"]-fixture, "ambient components at matched stop")
        _same(instances, run["visible"], _integer(phase, "instances"), "live instances")
        result[name] = _metrics([phase])
    result["fresh"] = _metrics(phases[:4])
    result["warm"] = _metrics(phases[4:])
    elapsed = result["fresh"]["elapsed_ms"] + result["warm"]["elapsed_ms"]
    _require(elapsed <= duration + 0.001,
             "route exceeds process time")
    return result


def _collect(runs):
    matrix = cases()
    _require(isinstance(runs, list) and len(runs) >= 3 * len(matrix)
             and len(runs) % len(matrix) == 0, "need three or more complete blocks")
    controls, history, fixtures, instances, ambient = {}, {}, {}, {}, {}
    groups = {case: [] for case in matrix}
    seen = set()
    finish = 0
    for index, run in enumerate(runs):
        _require(isinstance(run, dict), f"invalid run {index}")
        for field in ("run_id", "order", "build", "package", "hardware", "camera", "history"):
            s = run.get(field)
            _require(isinstance(s, str) and s.strip(), f"run {index} missing {field}")
        rid = run["run_id"]
        _require(rid not in seen, f"duplicate run {rid}")
        seen.add(rid)
        _require(re.fullmatch("[a-fA-F0-9]{64}", run["package"]), "invalid package digest")
        _require(run.get("mode") == "realtime" and _integer(run, "screenshots", 0) == 0,
                 "real-time runs without captures required")
        _require(_number(run.get("clock")) and 0 <= run["clock"] < 24, "clock hours")
        _require(type(run.get("seed")) is int and 0 <= run["seed"] < 2**32, "seed")
        _integer(run, "width")
        _integer(run, "height")
        for field in CONTROLS:
            _same(controls, field, run[field], "controls")
        _require(_number(run.get("start")) and _number(run.get("finish"))
                 and finish <= run["start"] < run["finish"], f"nonserial run {rid}")
        finish = run["finish"]
        block = index // len(matrix)
        count = _integer(run, "count", 0)
        case = run["order"], count, _integer(run, "detail")
        _require(case in groups and _integer(run, "pair") == block+1
                 and len(groups[case]) == block, f"unexpected case or pair {rid}")
        visible = _integer(run, "visible")
        _require(visible == (2 if count else 1) and _integer(run, "definitions") == count+1,
                 f"invalid population {rid}")
        _require(_integer(run, "objects") == count + HOST_OBJECTS + int(count > 0), f"object count {rid}")
        _same(history, visible, run["history"], "history")
        try:
            groups[case].append(_walk(run, fixtures, instances, ambient))
        except ValueError as error:
            raise ValueError(f"{rid} {error}") from error

    _require(instances == {1: HOST_OBJECTS, 2: HOST_OBJECTS + 2},
             "missing or duplicated live objects")
    _require(history[1] != history[2], "missing second place history")
    _require(fixtures[2, 4] > fixtures[2, 1], "active detail did not grow")
    return controls, history, fixtures, instances, groups


def _compare(a, b):
    delta = [y-x for x, y in zip(a, b)]
    noise = max(max(a)-min(a), max(b)-min(b))
    mid = median(delta)
    return [mid, min(delta), max(delta), noise, abs(mid) > noise]


def _aggregate(rows, baseline=None, warming=False):
    result = {}
    for name, metrics in rows[0].items():
        if warming and name not in PHASES and name != "fresh":
            continue
        target = name
        if warming:
            target = "warm" if name == "fresh" else "warm-" + name
        result[name] = {}
        for metric in metrics:
            values = [row[target][metric] for row in rows]
            if baseline is None:
                stats = [median(values), min(values), max(values)]
            else:
                stats = _compare([row[name][metric] for row in baseline], values)
            result[name][metric] = stats
    return result


def _contrasts():
    for order in ORDERS:
        yield ("host", 0, 1), (order, 1, 1)
        for low, high in ((1, 10), (10, 100), (1, 100)):
            yield (order, low, 1), (order, high, 1)
    for n in COUNTS:
        yield ("home-first", n, 1), ("neighbor-first", n, 1)
    yield ("home-first", 1, 1), ("home-first", 1, 4)


def summarize(runs):
    """Return a JSON-safe summary, or raise ValueError on incomplete evidence."""
    try:
        controls, history, fixtures, instances, groups = _collect(runs)
    except OverflowError as error:
        raise ValueError("measurement out of range") from error
    results = {}
    for case, rows in groups.items():
        _, count, detail = case
        visible = 2 if count else 1
        results[_label(case)] = dict(
            definitions=count+1, objects=count + HOST_OBJECTS + int(count > 0), visible=visible,
            instances=instances[visible], fixture_components=fixtures[visible, detail],
            history=history[visible], **_aggregate(rows))
    comparisons = {f"{_label(b)} - {_label(a)}": _aggregate(groups[b], groups[a])
                   for a, b in _contrasts()}
    return dict(controls=controls, pairs=len(runs)//len(groups), cases=results,
                comparisons=comparisons,
                warm_minus_fresh={_label(k): _aggregate(v, v, warming=True)
                                  for k, v in groups.items()},
                key="order/settlements including visible neighbor (others synthetic)/detail",
                stats="median, min, max across launches. Route counts and RSS sampled on return.",
                delta="paired median, min, max, larger repeat range, |median| exceeds range")


if __name__ == "__main__":
    json.dump(summarize(json.load(sys.stdin)), sys.stdout, allow_nan=False)
    print()
