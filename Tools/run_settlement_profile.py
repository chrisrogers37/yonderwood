"""Serial measurements of an existing, verified package. Never builds or installs."""
import json
from pathlib import Path
import subprocess
import time

import build
from install import fingerprint
from probe import check, run
from settlement_history import compare_histories
from settlement_profile import cases, summarize
from settlement_walk import check_route, profile_script


def command(*args):
    return subprocess.check_output(args, text=True, timeout=10).strip()


def hardware():
    return " · ".join((command("sysctl", "-n", "machdep.cpu.brand_string"),
                      command("sysctl", "-n", "hw.memsize")+" bytes",
                      "macOS "+command("sw_vers", "-productVersion")))


def schedule():
    matrix = cases()
    # Rotate the first case and reverse the middle block to expose order effects.
    for pair, order in enumerate((matrix, matrix[::-1], matrix[4:] + matrix[:4]), 1):
        for case in order:
            yield pair, case


def observe(state, config):
    order, count, detail = config
    t = check_route(state, *config)
    expected = {"fixture.home"}
    if count:
        expected.add("fixture.neighbor")
    check(set(t["areas"]) == expected, "missing or synthetic area in portable state")
    for place, area in t["areas"].items():
        check(area == dict(rings=0, dawns=0, last="", next=place+".yard.bell/dawn/111600"),
              "unexpected timed bell history")
    check(t["second"] == 60120 and t["rest"] == "fixture.home.yard.well"
          and t["pail"] == "fixture.home.pail.0" and t["full"] is True, "unexpected item history")
    check(state["seed"] == 61226 and abs(t["initial_hour"]-16.7) < 1e-6, "unexpected seed or clock")
    history = {key: t[key] for key in ("areas", "place", "second", "pail", "rest", "full", "crossings")}
    return dict(build=state["build"], camera="west-road-v1", width=1280, height=720,
                seed=state["seed"], clock=t["initial_hour"], order=order, count=count, detail=detail,
                definitions=t["definitions"], objects=t["objects"], visible=len(t["areas"]),
                mode="realtime", screenshots=t["screenshots"], phases=t["phases"],
                history=json.dumps(history, sort_keys=True, separators=(",", ":")))


def record(app, out, pair, config, stamp, machine):
    result = {}

    def verify(states, report):
        result.update(observe(states["measurement"], config))
        report["checks"].append("continuous fresh and warm route, correct endpoints and histories")

    start = time.monotonic()
    report = run(app, out, profile_script(*config), verify, seconds=180, fixed=False)
    finish = time.monotonic()
    check(report["result"] == "pass" and not report["frames"] and not any(out.glob("*.png")),
          f"invalid profile run {out}")
    return dict(result, pair=pair, start=start, finish=finish, run_id=out.name,
                hardware=machine, package=stamp["sha256"])


def load_walk(report, case):
    checks = [c for c in report["checks"] if c["id"] == case and c["result"] == "pass"]
    check(len(checks) == 1, f"expected one passing {case}")
    states = {name: json.loads(Path(path).read_text()) for name, path in checks[0]["observed"].items()}
    check(all(s["build"] == build.version() for s in states.values()), "mixed build evidence")
    return states


def profile(folder, root, report, stamp):
    check(report["result"] == "pass" and report["artifact"]["sha256"] == stamp["sha256"],
          "verify the package first")
    check(build.inputs() == stamp["inputs"] and fingerprint(folder) == stamp["sha256"],
          "changed package or inputs")
    history = compare_histories(load_walk(report, "settlement_walk"),
                                load_walk(report, "settlement_reverse"))
    root.mkdir(parents=True, exist_ok=False)
    (root/"histories.json").write_text(json.dumps(history, indent=2))
    machine = hardware()
    runs = []
    for pair, config in schedule():
        case = "-".join(map(str, config))
        out = root/f"{len(runs)+1:02d}-{case}"
        runs.append(record(folder/"Yonderwood.app", out, pair, config, stamp, machine))
        (out/"run.json").write_text(json.dumps(runs[-1], allow_nan=False))
    check(fingerprint(folder) == stamp["sha256"] and build.inputs() == stamp["inputs"],
          "candidate changed while profiling")
    (root/"runs.json").write_text(json.dumps(runs, allow_nan=False))
    (root/"summary.json").write_text(json.dumps(summarize(runs), indent=2, allow_nan=False))
    return root


if __name__ == "__main__":
    evidence = build.ROOT/"Evidence"/build.version()
    package = build.ROOT/"Builds"/build.version()/"Mac"
    print(profile(package, evidence/f"settlement-profile-{time.time_ns()}",
                  json.loads((evidence/"report.json").read_text()),
                  json.loads((evidence/"package.json").read_text())))
