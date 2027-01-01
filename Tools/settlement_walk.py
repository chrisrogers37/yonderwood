"""The optional west road. Only rehearsal scripts request trial content."""

from math import fsum, isclose, isfinite, remainder

# World placement belongs to this route, not to either authored place.
SEAM = (-14900, -650, -560)
START = 500
BELL_X = 320
EDGE = 60
LEGS = (("out", (EDGE,)), ("entry", (-EDGE,)),
        ("reverse", (EDGE, -BELL_X)), ("return", (START,)))


def point(x, y=0):
    return SEAM[0]+x, SEAM[1]+y


def _road(order, pictures):
    from scenarios import Walk, VILLAGE_ROAD, path
    from settlement_history import validate_history

    class RoadWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            validate_history(states, order)
            report["checks"].append("two bells, stable item and dawn histories through restore")

    w = RoadWalk().do("settlement", order, 1, 1).key("H")
    w.route("-home").go(-4250, -937).go(-4810, -1016)
    path(w, VILLAGE_ROAD)
    w.go(*point(START)).look(177, -5).mark("start", pictures, hud=False)

    def ring(x, label):
        w.go(*point(x, -30)).aim((*point(x, -90), SEAM[2]+118))
        w.key().wait(.32).mark(label, pictures).wait(2.9)

    ring(BELL_X, "home_ring")
    w.go(*point(-EDGE)).look(-126, -4).mark("entry", pictures)
    ring(-BELL_X, "neighbor_ring")
    w.go(*point(EDGE)).look(5, -4).mark("turn_home", pictures)
    w.go(*point(-EDGE)).look(-132, -3).mark("turn_back")
    w.go(*point(BELL_X, -30)).aim((*point(BELL_X, -90), SEAM[2]+118))
    w.mark("returned", pictures).do("trial", "dawn").do("trial", "save").mark("saved")
    w.key().wait(3).do("trial", "dawn").mark("changed")
    w.do("trial", "restore").wait(.2).mark("restored", pictures)
    w.go(*point(-BELL_X, -30)).look(-83, -6).mark("again", pictures)
    w.go(*point(START)).look(177, -5).mark("back", pictures)
    w.reset().mark("restart", inside=False, invites=0)
    return w


def settlement_walk():
    return _road("home-first", True)


def settlement_reverse():
    return _road("neighbor-first", False)


def profile_script(order, count, detail):
    """One approach start, then ordinary controller input. No captures or mid-run disk I/O."""
    from scenarios import Walk

    w = Walk().at(*point(START)).key("H").look(180, -10)
    w.do("settlement", order, count, detail).wait(.5)
    for prefix in ("", "warm-"):
        for name, targets in LEGS:
            w.do("phase", prefix+name)
            for x in targets:
                w.go(*point(x))
    return w.do("phase", "end").mark("measurement").text()


def check_route(state, order, count, detail):
    """Validate actual locations and simulated moves before admitting their timings."""
    from probe import check
    trial = state["settlement"]
    check(state["blocked"] == 0 and trial["ok"] is True, "movement or registration failed")
    check((trial["order"], trial["count"], trial["detail"]) == (order, count, detail),
          "wrong trial configuration")
    check(trial["realtime"] is True and trial["screenshots"] == 0, "invalid timing mode")
    check(trial["place"] == "fixture.home" and trial["copies"] == 1, "wrong return state")
    check(trial["crossings"] == (8 if count else 0), "unexpected crossings")
    check(state["resolution"] == "1280x720" and state["pace"] == 328, "unmatched camera or pace")
    check(isclose(state["clock"], trial["initial_hour"], abs_tol=.00001), "timing clock advanced")
    check_phases(trial["phases"], count, check)
    return trial


def check_phases(phases, count, check):
    """Enforce the same observed route on capture and on raw-file replay."""
    check(isinstance(phases, list) and len(phases) == 2*len(LEGS), "missing route phases")
    previous = START
    for i, phase in enumerate(phases):
        name, targets = LEGS[i % 4]
        check(isinstance(phase, dict) and phase.get("name") == ("warm-" if i >= 4 else "")+name,
              "phase order")
        check(phase.get("reached") is True, "incomplete phase")
        check(isinstance(phase.get("latency_ms"), list) and isinstance(phase.get("stops"), list),
              "missing movements")
        check(len(phase["latency_ms"]) == len(targets), "unobserved input")
        check(len(phase["stops"]) == len(targets), "missing waypoint")
        frames, ms, elapsed = phase.get("frames"), phase.get("ms"), phase.get("elapsed_ms")
        check(type(frames) is int and frames > 0 and isinstance(ms, list) and len(ms) == frames
              and all(type(x) in (int, float) and isfinite(x) and x > 0 for x in ms),
              "incomplete frame intervals")
        check(type(elapsed) in (int, float) and isfinite(elapsed) and elapsed > 0
              and abs(fsum(ms)-elapsed) <= .001, "frame intervals disagree with wall clock")
        check(all(type(x) in (int, float) and 0 <= x <= elapsed for x in phase["latency_ms"]),
              "input outside the measured phase")
        for stop, target in zip(phase["stops"], targets):
            check(isinstance(stop, dict) and all(
                type(stop.get(key)) in (int, float) and isfinite(stop[key])
                for key in ("x", "y", "z", "distance", "heading", "pitch")), "bad waypoint")
            x, y = point(target)
            check(abs(stop["x"]-x) <= 16 and abs(stop["y"]-y) <= 16 and
                  abs(stop["z"]-SEAM[2]) < 1, "road endpoint not reached")
            check(abs(stop["distance"]-abs(target-previous)) <= 32, "discontinuous route")
            heading = 180 if target < previous else 0
            check(abs(remainder(stop["heading"]-heading, 360)) <= .5 and
                  abs(stop["pitch"]+10) <= .5 and stop.get("hud") is False,
                  "waypoint camera or HUD mismatch")
            previous = target
        # The controller caps a simulation step at 80 ms. Timed walks
        # use the same 328 cm/s pace and contain no fast travel.
        distance = fsum(s["distance"] for s in phase["stops"])
        check(distance <= 328*.08*frames + .01, "too few ticks for the measured movement")
        check(type(phase.get("crossings")) is int and
              phase["crossings"] == ((0, 1, 3, 4, 4, 5, 7, 8)[i] if count else 0),
              "wrong phase crossing count")
