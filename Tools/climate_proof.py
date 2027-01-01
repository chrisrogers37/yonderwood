"""Prove one data-only rebind against two packaged climate walks. See Climate.md."""

import argparse
from copy import deepcopy
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

import build
from install import fingerprint
from probe import check

TUNING = Path("Game/Yonderwood/Content/Tuning")
EVENTS = ("clear", "overcast", "rain", "mist")
PARAMETERS = ("cloud", "precipitation", "mist", "wind")


def decode(data):
    def unique(pairs):
        fields = dict(pairs)
        check(len(fields) == len(pairs), "Duplicate JSON field in climate evidence")
        return fields
    return json.loads(data, object_pairs_hook=unique)


def row(rows, key):
    matches = [r for r in rows if r["id"] == key]
    check(len(matches) == 1, f"Missing or duplicate {key}")
    return matches[0]


def rain_variant(source: bytes) -> bytes:
    catalog = decode(source)
    region = row(catalog["regions"], "weather.neighbor")
    check(catalog["revision"] == "valley-1" and len(catalog["profiles"]) == 1, "Expected valley-1")
    for place, expected in (("valley.farm", "weather.valley"), ("valley.glenoran", "weather.valley"),
                            ("fixture.home", "weather.home"), ("fixture.neighbor", "weather.neighbor")):
        check(row(catalog["places"], place)["region"] == expected
              and row(catalog["regions"], expected)["profile"] == "climate.valley",
              f"Unexpected baseline binding for {place}")
    rain = deepcopy(row(catalog["profiles"], "climate.valley"))
    check(rain["period_seconds"] == 14400
          and [rain["events"][name]["percent"] for name in EVENTS] == [45, 30, 15, 10],
          "Expected valley defaults for the two-package proof")
    rain["id"] = region["profile"] = "climate.rain"
    for name in EVENTS:
        rain["events"][name]["percent"] = 100 if name == "rain" else 0
    catalog["profiles"].append(rain)
    catalog["revision"] = "neighbor-1"
    return (json.dumps(catalog, indent=2) + "\n").encode()


def matches(value, actual):
    # JSON booleans compare equal to 0 and 1 in Python.
    if isinstance(value, list):
        return (isinstance(actual, list) and len(value) == len(actual)
                and all(matches(x, y) for x, y in zip(value, actual)))
    return not isinstance(actual, bool) and value == actual


def check_observation(source: bytes, place: str, reading: dict) -> None:
    catalog = decode(source)
    region = row(catalog["places"], place)["region"]
    profile = row(catalog["profiles"], row(catalog["regions"], region)["profile"])
    events = [profile["events"][name] for name in EVENTS]
    expected = dict(revision=catalog["revision"], file_sha1=hashlib.sha1(source).hexdigest(),
                    place=place, region=region, profile=profile["id"],
                    period_seconds=profile["period_seconds"],
                    transition_seconds=profile["transition_seconds"],
                    bins=[round(event["percent"] * 100) for event in events],
                    conditions=[[event[key] for key in PARAMETERS] for event in events])
    check(isinstance(reading, dict) and reading.keys() == expected.keys(),
          f"{place} missing climate fields or unexpected fallback")
    for field, value in expected.items():
        check(matches(value, reading[field]), f"{place} climate mismatch in {field}")


def manifest():
    """Use exactly build.inputs()'s file set, including newly created files."""
    names = subprocess.check_output(
        ["git", "ls-files", "-co", "--exclude-standard", "-z", "--", "Game", "Tools/create_assets.py"],
        cwd=build.ROOT)
    return {name: hashlib.sha256((build.ROOT / name).read_bytes()).hexdigest()
            for name in sorted(set(os.fsdecode(names).split("\0"))) if (build.ROOT / name).is_file()}


def digest(files):
    result = hashlib.sha256()
    for name in sorted(files, key=os.fsencode):
        result.update(os.fsencode(name) + b"\0" + bytes.fromhex(files[name]))
    return result.hexdigest()


def record():
    files = manifest()
    check(digest(files) == build.inputs(), "Climate manifest differs from build.inputs")
    folder = build.ROOT / "Evidence" / build.version()
    folder.mkdir(parents=True, exist_ok=True)
    check(not (folder / "build.json").exists(), "Record inputs before building")
    with (folder / "climate-inputs.json").open("x") as output:
        json.dump(files, output, indent=2)


def extracted(folder):
    """Extract only the tuning files from the single verified Mac package."""
    pak = folder / "Yonderwood.app/Contents/UE/Yonderwood/Content/Paks/Yonderwood-Mac.pak"
    check(list(folder.rglob("*.pak")) == [pak] and not pak.is_symlink(), "Expected one Mac pak")
    check(not any(p.name.lower() in ("climates.json", "farm.json") for p in folder.rglob("*")),
          "Loose tuning in Mac package")
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run([build.ENGINE / "Binaries/Mac/UnrealPak", pak, "-Extract", tmp,
                        "-ExtractToMountPoint", "-Filter=*Tuning/*.json"], check=True, timeout=120)
        files = {}
        for name in ("farm.json", "climates.json"):
            path = Path(tmp) / "Yonderwood/Content/Tuning" / name
            check(list(Path(tmp).rglob(name)) == [path], f"Missing or duplicate staged {name}")
            files[name] = path.read_bytes()
        return files


def verify_walk(run):
    from climate_walk import climate_walk

    run = run.resolve()
    evidence = run.parent
    name = evidence.name
    check(evidence.parent == build.ROOT / "Evidence" and run.name.startswith("climate_walk-"),
          "Expected an archived climate walk")
    folder = build.ROOT / "Builds" / name / "Mac"
    files = decode((evidence / "climate-inputs.json").read_bytes())
    info = decode((evidence / "build.json").read_bytes())
    stamp = decode((evidence / "package.json").read_bytes())
    check(info["build_id"] == name and digest(files) == info["inputs"] == stamp["inputs"],
          f"{name} package input mismatch")
    check(fingerprint(folder) == stamp["sha256"], f"{name} package changed")
    tuning = extracted(folder)
    for filename, data in tuning.items():
        check(files.pop(str(TUNING / filename)) == hashlib.sha256(data).hexdigest(),
              f"{name} staged {filename} differs from input")
    farm = tuning["farm.json"]
    token = json.dumps(name).encode()
    check(decode(farm)["build"] == name and farm.count(token) == 1, f"{name} wrong farm build")
    farm = farm.replace(token, b'""')
    source = tuning["climates.json"]
    walk = climate_walk(source)
    report = decode((run / "result.json").read_bytes())
    script = run / "walk.txt"
    check(report["result"] == "pass" and report["build_id"] == name and report["case"] == run.name
          and report["app"] == str(folder / "Yonderwood.app") and report["script"] == str(script)
          and script.read_text() == walk.text().strip() + "\nwait 0.2\nexit\n",
          f"{name} wrong walk or failed report")
    check([frame["file"] for frame in report["frames"]] == [k + ".png" for k in walk.expected],
          f"{name} missing, duplicate or reordered frames")
    for frame in report["frames"]:
        image = run / frame["file"]
        check(not image.is_symlink() and hashlib.sha256(image.read_bytes()).hexdigest() == frame["digest"],
              f"{name} changed frame {image.name}")
    states = {}
    for label in walk.expected:
        path = run / (label + ".json")
        check(not path.is_symlink(), f"{name} linked state {label}")
        state = decode(path.read_bytes())
        check(state["build"] == name and "Evening" in state["map"], f"{name} wrong state {label}")
        states[label] = state
    replay = dict(checks=[])
    walk.validate(states, replay)
    check(report["checks"] == replay["checks"], f"{name} recorded checks differ from replay")
    return files, farm, source


def verify(default, rain):
    files, farm, source = verify_walk(default)
    other_files, other_farm, variant = verify_walk(rain)
    check(default.resolve().parent != rain.resolve().parent, "Expected two builds")
    check(files == other_files and farm == other_farm, "Non-climate inputs changed")
    check(variant == rain_variant(source), "Expected only the rain rebind and revision")
    return len(files)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="action", required=True)
    commands.add_parser("record")
    commands.add_parser("rain")
    comparison = commands.add_parser("verify")
    comparison.add_argument("default", type=Path)
    comparison.add_argument("rain", type=Path)
    args = parser.parse_args()
    if args.action == "record":
        record()
    elif args.action == "rain":
        sys.stdout.buffer.write(rain_variant((build.ROOT / TUNING / "climates.json").read_bytes()))
    else:
        count = verify(args.default, args.rain)
        print(f"Verified two packages, {count} unchanged files and the neighbor-only change")
