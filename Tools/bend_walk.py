"""Fixed-step verification of the optional west road. Keep captures out of timed runs."""
from math import remainder

from bend_route import BELL_X, EDGE, SEAM, START, TRIPS, point
from probe import check

HOME, AWAY = "fixture.home", "fixture.neighbor"
NEAR = {HOME: (4, 0), AWAY: (0, 4)}
# Revisit the same viewpoint on the way out. Only the overlap band should
# retain the previously acquired detail. Keep each camera's yaw and pitch fixed.
VIEWS = (("outside", 150, 0), ("inside", 70, 4), ("turn", 150, 4), ("clear", 260, 0))
CAMERAS = (("home", -1, 21), ("neighbor", 1, -148))


def verify(states):
    for name, state in states.items():
        t = state["settlement"]
        b = t["bend"]
        check(t["ok"] and t["copies"] == b["pails"] == 1 and t["instances"] == 5,
              f"{name} lost a standing object")
        check(t["full"] and t["pail"] == b["pail"] == "fixture.home.pail.0"
              and t["rest"] == b["rest"] and b["support_error_cm"] <= .1,
              f"{name} pail changed or moved off support")
        check(0 <= b["home"] + b["neighbor"] <= b["pool"] <= 8
              and b["stale"] == b["duplicates"] == b["gaps"] == 0, f"{name} invalid detail")
        check(b["voices"] == 2 and 0 <= b["playing"] <= 1, f"{name} invalid bell sources")
        live = state["place_voices"]
        check(0 <= live <= 2 and state["place_starts"] - state["place_stops"] == live
              and 0 <= state["place_queued_bytes"] <= 11520 * live,
              f"{name} unbalanced environmental sound")

    def sample(name):
        return states[name]["settlement"]["bend"]

    for label, side in (("preparing", "home"), ("retiring", "home")):
        paused = sample(label)
        check(paused["paused"] and 0 < paused[side] < 4 and paused == sample(label + "_held"),
              f"{label} did not freeze an incomplete transition")
    check(sample("preparing")["neighbor"] == 0 and sample("retiring")["neighbor"] == 4,
          "wrong side of paused transition")
    check(sample("lifted")["rest"] == sample("crossing")["rest"] == "", "not carrying pail")
    check(sample("left")["rest"] == AWAY + ".yard.well", "not resting at second stand")
    check(sample("home_bell")["plays"] == 1 and sample("neighbor_bell")["plays"] == 2,
          "missing or repeated strike")
    saved, changed, restored = (states[key]["settlement"] for key in ("saved", "changed", "restored"))
    check(saved["saved"] and saved["second"] == 111600 and changed["second"] == 198000
          and changed["rest"] == "" and restored["second"] == saved["second"]
          and restored["areas"] == saved["areas"] and restored["rest"] == AWAY + ".yard.well",
          "unverified save, change or restore")
    for key in (HOME, AWAY):
        history = saved["areas"][key]
        check(history["rings"] == history["dawns"] == 1
              and history["last"] == key + ".yard.bell/dawn/111600", "missing clock or bell event")
    previous = states["depart"]
    crossings = previous["settlement"]["crossings"]
    for i in range(TRIPS):
        for side, sign in ((HOME, 1), (AWAY, -1)):
            name = f"{side.split('.')[-1]}_{i+1:02}"
            at = states[name]
            t, b = at["settlement"], sample(name)
            crossings += 1
            check(abs(at["x"] - point(sign*START)[0]) <= 16 and abs(at["y"] - SEAM[1]) <= 16
                  and abs(at["z"] - SEAM[2]) <= 1 and 968 <= at["distance"]-previous["distance"] <= 1032
                  and t["place"] == side and t["crossings"] == crossings, f"{name} skipped walk")
            if i == 0:
                # The first pair includes a camera settle and a screenshot between runs.
                # Use elapsed simulation time. A walking-speed crossing must fail.
                duration = at["elapsed"] - previous["elapsed"]
                distance = at["distance"] - previous["distance"]
                check(distance / 640 <= duration <= distance / 630 + .55, f"{name} missed sprint")
            check((b["home"], b["neighbor"]) == NEAR[side] and b["pool"] == 8
                  and b["vertices"] > 0 and b["plays"] == 2 and not b["playing"] and b["raised"],
                  f"{name} missing detail or replayed audio")
            check(t["rest"] == AWAY + ".yard.well" and t["areas"] == saved["areas"]
                  and t["second"] == 111600, f"{name} changed the world")
            previous = at
    check(sample("still_here")["rest"] == AWAY + ".yard.well"
          and sample("still_here")["plays"] == 2, "pail or sound lost on inspection")
    for side, direction, yaw in CAMERAS:
        other = "neighbor" if side == "home" else "home"
        for view, offset, count in VIEWS:
            key = f"{side}_{view}"
            state, b = states[key], sample(key)
            check(b[side] == count and b[other] == 4 and b["rest"] == AWAY + ".yard.well"
                  and b["plays"] == 2, f"{key} unexpected transition")
            check(abs(state["x"] - point(direction*offset)[0]) <= 12
                  and abs(state["y"] - SEAM[1]) <= 12 and not state["hud"]
                  and abs(remainder(state["heading"]-yaw, 360)) < .5
                  and abs(state["pitch"]+12) < .5, f"{key} unmatched viewpoint")
    reset = states["restart"]["settlement"]
    check(reset["crossings"] == 0 and not reset["saved"] and reset["rest"] == HOME + ".yard.well"
          and reset["bend"]["plays"] == reset["bend"]["pool"] == 0, "restart leaked the visit")


def bend_walk():
    from scenarios import Walk, VILLAGE_ROAD, path

    class ReturnWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            verify(states)
            report["checks"].append("20 returns with one transported pail, restored bells and paused detail")

    w = ReturnWalk().key("H").route("-home").go(-4250, -937).go(-4810, -1016)
    path(w, VILLAGE_ROAD)
    w.go(*point(START)).look(177, -5).do("settlement", "neighbor-first", 1, 4, "bend").wait(.01)

    def interrupt(name):
        w.key("Escape").mark(name, menu=0).wait(.45).mark(name + "_held", menu=0)
        w.key("Escape").wait(.4)

    def bell(x, name):
        w.go(*point(x, -30)).aim((*point(x, -90), SEAM[2]+118))
        w.key().wait(.45).shot(name).wait(3)

    def pail(x, held=False):
        y = 145 if x > 0 else 150
        w.go(*point(x, 40)).aim((*point(x, y), SEAM[2]+(70 if held else 95)))
        w.key().wait(.4)

    interrupt("preparing")
    w.shot("road")
    bell(BELL_X, "home_bell")
    pail(420)
    w.shot("lifted").go(*point(EDGE)).go(*point(-EDGE)).look(-126, -12).shot("crossing")
    w.go(*point(EDGE)).go(*point(-235))
    interrupt("retiring")
    pail(-210, True)
    w.shot("left")
    bell(-BELL_X, "neighbor_bell")
    w.do("trial", "dawn").do("trial", "save").mark("saved")
    pail(-210)
    w.do("trial", "dawn").mark("changed").do("trial", "restore").wait(.25).shot("restored")
    w.go(*point(-START)).look(-67, -9).shot("depart")
    for i in range(TRIPS):
        if i == 0:
            w.down("LeftShift")
        w.go(*point(START), 14).look(165, -10).mark(f"home_{i+1:02}", i in (0, TRIPS-1))
        w.go(*point(-START), 14).look(-67, -9).mark(f"neighbor_{i+1:02}", i in (0, TRIPS-1))
        if i == 0:
            w.up("LeftShift")
    w.go(*point(-210, 40)).aim((*point(-210, 150), SEAM[2]+95)).shot("still_here")
    for side, direction, yaw in CAMERAS:
        if direction > 0:
            w.go(*point(START))
        for view, offset, _ in VIEWS:
            w.go(*point(direction*offset)).look(yaw, -12).shot(f"{side}_{view}")
    return w.reset().mark("restart", inside=False, invites=0)
