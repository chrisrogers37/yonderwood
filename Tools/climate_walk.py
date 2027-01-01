"""Walk to Glenoran, then cross the optional second settlement and walk back."""

from build import PROJECT
from probe import check

PLACES = {"doorstep": "valley.farm", "glenoran": "valley.glenoran",
          "home": "fixture.home", "neighbor": "fixture.neighbor", "returned": "fixture.home"}


def climate_walk(source=None):
    from climate_proof import check_observation
    from scenarios import Walk, STEP, SQUARE, VILLAGE_ROAD, path
    from settlement_walk import START, BELL_X, point

    class ClimateWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            catalog = source if source is not None else (PROJECT / "Content/Tuning/climates.json").read_bytes()
            for label, place in PLACES.items():
                state = states[label]
                check_observation(catalog, place, state.get("climate"))
                if label in ("doorstep", "glenoran"):
                    check("settlement" not in state, f"{label} entered the trial early")
                    continue
                trial = state.get("settlement", {})
                check(trial.get("ok") is True and trial.get("place") == place,
                      f"{label} did not reach the expected settlement")
                count = trial.get("crossings")
                check(type(count) is int and count == {"home": 0, "neighbor": 1, "returned": 2}[label],
                      f"{label} lost a crossing")
            check(states["home"]["climate"] == states["returned"]["climate"],
                  "changed climate after returning home")
            report["checks"].append("packaged climate at doorstep, Glenoran and both sides of the trial")

    w = ClimateWalk().wait(.65).key("H")

    def photo(label, target, yaw, pitch):
        x, y = target
        w.look(yaw, pitch).shot(label, x=(x-20, x+20), y=(y-20, y+20),
                                inside=False, invites=0, hud=False, survey_z=0)

    photo("doorstep", STEP, 166, -6)
    w.route("-home").go(-4250, -937).go(-4810, -1016)
    path(w, VILLAGE_ROAD[:-1]).go(*SQUARE)
    photo("glenoran", SQUARE, 90, 14)
    # Join the existing trial only at its starting point. The two valley
    # observations above belong to the normal outing.
    w.go(*VILLAGE_ROAD[-1]).go(*point(START)).do("settlement", "home-first", 1, 1)
    photo("home", point(START), 177, -5)
    w.go(*point(-BELL_X))
    photo("neighbor", point(-BELL_X), -125, -5)
    w.go(*point(START))
    photo("returned", point(START), 177, -5)
    return w
