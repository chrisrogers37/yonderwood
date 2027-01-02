"""Compare ordinary packaged forecasts with the portable C++ endpoint sampler."""
import math
from pathlib import Path
import subprocess
import tempfile


DISCRETE = ("period", "previous", "current", "next")
CONTROLS = ("blend", "cloud", "precipitation", "mist", "wind")


def _compile(sampler):
    source = Path(__file__).resolve().with_name("test_weather_schedule.cpp")
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    source, source.parents[1] / "Game/Yonderwood/Source/Yonderwood/ClimateImport.cpp",
                    "-o", sampler], check=True)


def _number(value):
    return type(value) in (int, float) and abs(value) < math.inf


def _sample(label, sampler, place, clock, source):
    result = subprocess.run([sampler, "--sample" if source is None else "--catalog", place, str(clock)],
                            input=None if source is None else source.decode("utf-8"),
                            text=True, stdout=subprocess.PIPE)
    if result.returncode:
        raise ValueError(f"{label}: sampler rejected {place!r} at hour {clock}")
    seed, revision, region, profile, *fields = result.stdout.split()
    if len(fields) != len(DISCRETE + CONTROLS):
        raise ValueError(f"{label}: incomplete sampler response")
    return seed, revision, region, profile, fields


def _local_rain(label, state, home, neighbor):
    """Project two independent sampler readings onto the test road."""
    from bend_route import SEAM
    x = state.get("x")
    crossing = state.get("crossing")
    if not _number(x) or not isinstance(crossing, dict):
        raise ValueError(f"{label}: missing road position or blend")
    t = max(0., min(1., (SEAM[0] + 260 - x) / 520))
    weight = t * t * (3 - 2 * t)
    expected = [a + (b - a) * weight for a, b in zip(home, neighbor)]
    actual = crossing.get("channels")
    if (not _number(crossing.get("weight")) or abs(crossing["weight"] - weight) > 1e-6
            or not isinstance(actual, list) or len(actual) != 4
            or any(not _number(v) or abs(v - w) > 1e-6 for v, w in zip(actual, expected))):
        raise ValueError(f"{label}: inconsistent local weather")
    return expected[1]


def _verify(label, state, sampler, source=None):
    if not isinstance(state, dict):
        raise ValueError(f"{label}: missing state")
    climate, forecast = state.get("climate"), state.get("forecast")
    if not isinstance(climate, dict) or not isinstance(forecast, dict):
        raise ValueError(f"{label}: missing climate or forecast")
    clock, place = state.get("clock"), climate.get("place")
    if not _number(clock) or not isinstance(place, str) or not place or "\0" in place:
        raise ValueError(f"{label}: invalid clock or place")

    if "settlement" in state:
        trial = state["settlement"]
        if not isinstance(trial, dict) or trial.get("ok") is not True or trial.get("place") != place:
            raise ValueError(f"{label}: uncommitted settlement")
        second = trial.get("second")
        if not _number(second) or not 0 <= second <= 315360000 or int(second) != second:
            raise ValueError(f"{label}: invalid settlement second")
        clock = second / 3600

    # Keep the independent valley pins. The optional neighbor can have
    # a new profile or share a region using only the staged catalog.
    use_default = source is None or "settlement" not in state
    seed, revision, region, profile, fields = _sample(
        label, sampler, place, clock, None if use_default else source)
    if source is not None:
        from climate_proof import check_observation, decode
        check_observation(source, place, climate)
        if use_default:
            revision = decode(source)["revision"]
    if not _number(state.get("seed")) or state["seed"] != int(seed):
        raise ValueError(f"{label}: expected seed {seed}")
    for key, expected in (("revision", revision), ("region", region), ("profile", profile)):
        if climate.get(key) != expected:
            raise ValueError(f"{label}: {place} expected {key} {expected}")

    for key, expected in zip(DISCRETE + CONTROLS, fields):
        value = forecast.get(key)
        # Unreal serializes numeric fields as JSON numbers. Reject bools and
        # fractions for slot/event IDs, even when a fraction is within tolerance.
        if key in DISCRETE:
            matches = _number(value) and value == int(expected)
        else:
            matches = (_number(value) and 0 <= value <= (2 if key == "wind" else 1)
                       and abs(value - float(expected)) <= 1e-8)
        if not matches:
            raise ValueError(f"{label}: forecast {key} was {value!r}, expected {expected}")

    # The raw forecast above belongs to the committed place. The listener
    # can be part way through the 520 cm blend, even on the restore frame.
    if use_default:
        return float(forecast["precipitation"])
    endpoints = {place: fields}
    controls = []
    for side in ("fixture.home", "fixture.neighbor"):
        if side not in endpoints:
            endpoints[side] = _sample(label, sampler, side, clock, source)[-1]
        controls.append(tuple(map(float, endpoints[side][-4:])))
    return _local_rain(label, state, *controls)


def verify_forecasts(states, source=None):
    """Check each endpoint and return expected listener rain by label."""
    if not isinstance(states, dict) or not states:
        raise ValueError("No forecast observations")
    with tempfile.TemporaryDirectory() as folder:
        sampler = Path(folder) / "sampler"
        _compile(sampler)
        return {label: _verify(label, state, sampler, source) for label, state in states.items()}


def verify_packaged(states):
    """Check the staged revision and independently pinned valley sampler."""
    from build import PROJECT
    return verify_forecasts(states, (PROJECT / "Content/Tuning/climates.json").read_bytes())
