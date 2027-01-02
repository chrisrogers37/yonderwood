"""Print a test tuning variant from a validated valley or crossing catalog."""

import argparse
from copy import deepcopy
import json
from pathlib import Path


def row(rows, identity):
    match, = [item for item in rows if item["id"] == identity]
    return match


def variant(source, mode):
    result = deepcopy(source)
    profiles = result["profiles"]
    valley = row(profiles, "climate.valley")
    neighbor = row(result["regions"], "weather.neighbor")

    def add_profile(identity, **weights):
        profile = deepcopy(valley)
        profile["id"] = identity
        for event, percent in weights.items():
            profile["events"][event]["percent"] = percent
        profiles.append(profile)

    if source["revision"] == "valley-1":
        add_profile("climate.rain", clear=0, overcast=0, rain=100, mist=0)
        neighbor["profile"] = "climate.rain"
        result["revision"] = "crossing-1"
    elif source["revision"] != "crossing-1":
        raise ValueError("expected valley-1 or crossing-1")

    if mode == "shared":
        result["revision"] = "crossing-shared-1"
        for place in ("fixture.home", "fixture.neighbor"):
            row(result["places"], place)["region"] = "weather.home"
    elif mode == "third":
        result["revision"] = "crossing-heath-1"
        add_profile("climate.heath", clear=12.5, overcast=22.5, rain=25, mist=40)
        neighbor["profile"] = "climate.heath"
    elif mode != "contrast":
        raise ValueError(mode)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("mode", choices=("contrast", "shared", "third"))
    args = parser.parse_args()
    print(json.dumps(variant(json.loads(args.source.read_text()), args.mode), indent=2))
