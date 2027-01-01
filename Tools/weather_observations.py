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
                    source, "-o", sampler], check=True)


def _number(value):
    return type(value) in (int, float) and abs(value) < math.inf


def _verify(label, state, sampler):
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

    result = subprocess.run([sampler, "--sample", place, str(clock)],
                            text=True, stdout=subprocess.PIPE)
    if result.returncode:
        raise ValueError(f"{label}: sampler rejected {place!r} at hour {clock}")
    seed, revision, region, profile, *fields = result.stdout.split()
    if not _number(state.get("seed")) or state["seed"] != int(seed):
        raise ValueError(f"{label}: expected seed {seed}")
    for key, expected in (("revision", revision), ("region", region), ("profile", profile)):
        if climate.get(key) != expected:
            raise ValueError(f"{label}: {place} expected {key} {expected}")

    if len(fields) != len(DISCRETE + CONTROLS):
        raise ValueError(f"{label}: incomplete sampler response")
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


def verify_forecasts(states):
    """Check every labelled observation, compiling the sampler once per walk."""
    if not isinstance(states, dict) or not states:
        raise ValueError("No forecast observations")
    with tempfile.TemporaryDirectory() as folder:
        sampler = Path(folder) / "sampler"
        _compile(sampler)
        for label, state in states.items():
            _verify(label, state, sampler)
