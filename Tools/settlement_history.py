"""Validate a scripted two-place walk independently of the game and load order."""
from collections.abc import Mapping
import math
import sys


_HOME = "fixture.home"
_NEIGHBOR = "fixture.neighbor"
_SECONDS = (60120, 111600, 198000, 284400)

# Seam-relative X/Y in cm, cumulative crossings, rings per side, dawns.
# The second dawn and extra home ring must disappear on restore.
_ROUTE = (
    ("start",          500,   0, 0, 0, 0, 0),
    ("home_ring",      320, -30, 0, 1, 0, 0),
    ("entry",          -60,   0, 1, 1, 0, 0),
    ("neighbor_ring", -320, -30, 1, 1, 1, 0),
    ("turn_home",       60,   0, 2, 1, 1, 0),
    ("turn_back",      -60,   0, 3, 1, 1, 0),
    ("returned",       320, -30, 4, 1, 1, 0),
    ("saved",          320, -30, 4, 1, 1, 1),
    ("changed",        320, -30, 4, 2, 1, 2),
    ("restored",       320, -30, 4, 1, 1, 1),
    ("again",         -320, -30, 5, 1, 1, 1),
    ("back",           500,   0, 6, 1, 1, 1),
    ("restart",       None, None, 0, 0, 0, 0),
)


def _require(condition, message):
    if not condition:
        raise AssertionError(message)


def _number(value, path):
    _require(type(value) in (int, float) and abs(value) <= sys.float_info.max,
             f"{path}: invalid number")
    return value


def _check(actual, expected, path):
    """Compare JSON fields without accepting true as 1 or false as 0."""
    if isinstance(expected, dict):
        _require(isinstance(actual, Mapping) and actual.keys() == expected.keys(),
                 f"{path}: expected fields {list(expected)}")
        for key, value in expected.items():
            _check(actual[key], value, f"{path}.{key}")
    else:
        if type(expected) is int:
            _number(actual, path)
        else:
            _require(type(actual) is type(expected), f"{path}: wrong type")
        _require(actual == expected, f"{path}: expected {expected!r}, got {actual!r}")


def _movement(state, label, dx, dy, previous):
    x, y, z, distance, blocked = (
        _number(state.get(key), f"{label}.{key}")
        for key in ("x", "y", "z", "distance", "blocked")
    )
    _require(blocked == 0 and distance >= 0, f"{label}: blocked or invalid odometer")
    if label == "restart":
        _require(abs(x + 500) <= 16 and abs(y + 2984) <= 16 and distance == 0,
                 "restart: expected doorstep with reset odometer")
        return None

    _require(abs(x + 14900 - dx) <= 16 and abs(y + 650 - dy) <= 16 and abs(z + 560) <= 1,
             f"{label}: off route at {(x, y, z)}")
    position = (x, y, z)
    if previous:
        target, last_position, last_distance = previous
        length = math.dist(target, (dx, dy))
        walked = distance - last_distance
        if length:
            _require(abs(walked - length) <= 40, f"{label}: expected {length:.1f} cm, walked {walked}")
        else:
            _require(0 <= walked <= 1 and math.dist(last_position, position) <= 1,
                     f"{label}: moved during checkpoint test")
    return (dx, dy), position, distance


def _area(place, rings, dawns):
    last = f"{place}.yard.bell/dawn/{_SECONDS[dawns]}" if dawns else ""
    return dict(rings=rings, dawns=dawns, last=last, next=f"{place}.yard.bell/dawn/{_SECONDS[dawns + 1]}")


def validate_history(states, order):
    """Return canonical evidence by label, ignoring unrelated rehearsal markers."""
    _require(order in ("home-first", "neighbor-first"), "unknown settlement order")
    _require(isinstance(states, Mapping), "expected states by label")
    history = {}
    previous = components = None
    for label, dx, dy, crossings, home, neighbor, dawns in _ROUTE:
        state = states.get(label)
        _require(isinstance(state, Mapping), f"{label}: missing observation")
        previous = _movement(state, label, dx, dy, previous)
        trial = state.get("settlement")
        _require(isinstance(trial, Mapping), f"{label}: missing settlement")
        if components is None:
            count = _number(trial.get("components"), "start.components")
            _require(count > 0 and count == int(count), "invalid component count")
            components = int(count)

        place = _NEIGHBOR if crossings % 2 else _HOME
        contact = place + ".yard.bell" if label.endswith("_ring") else ""
        gap = _number(trial.get("gap_cm"), f"{label}.gap_cm")
        _require((0 <= gap <= 8) if contact else gap == -1, f"{label}: invalid contact gap {gap}")
        expected = dict(
            ok=True, place=place, crossings=crossings, second=_SECONDS[dawns],
            pail=_HOME + ".pail.0", rest=_HOME + ".yard.well", full=True,
            copies=1, instances=5, components=components, contact=contact, saved=dawns > 0,
            areas={_HOME: _area(_HOME, home, dawns),
                   _NEIGHBOR: _area(_NEIGHBOR, neighbor, dawns)},
        )
        _check(trial, dict(expected, order=order, gap_cm=gap), label)
        history[label] = expected
    return history


def compare_histories(first, second):
    """Validate both raw rehearsals and return their common history."""
    home = validate_history(first, "home-first")
    neighbor = validate_history(second, "neighbor-first")
    _require(home == neighbor, "trial component count differs between registration orders")
    return home
