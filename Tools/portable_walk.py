"""One explicitly opted-in trial. The real hands, well, bell and menu do the work."""
from math import dist
from pathlib import Path

from interaction_ids import Aim
from free_hand_walk import BARN, WELL, FRESH_PAILS, LEAVE, ONE_EACH, TAKE
from homestead_walks import HOME, carrying
from probe import check

FARM, OTHER = "fixture.home", "fixture.neighbor"
PAIL, RIM = FARM + ".pail.0", OTHER + ".yard.well"
OLD = Path(__file__).parent / "fixtures" / "portable-world-v1.txt"


def ledger(place, rings, dawns, last, due):
    def key(second):
        return f"{place}.yard.bell/dawn/{second}" if second else ""
    return {place + ".rings": rings, place + ".dawns": dawns,
            place + ".last": key(last), place + ".next": key(due)}


def portable_walk():
    from scenarios import Walk, morning

    class Journey(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in self.expected:
                state = states[label]
                for name in ONE_EACH:
                    check(state[name] == 1, f"{label} lost or doubled {name}")
            for route in ("migration", "crossing", "recovery", "return"):
                labels = (route + "_idle", route + "_out", route + "_back")
                for name in labels:
                    sample = states[name]
                    for field in ("z", "base_z", "footing_z"):
                        check(abs(sample[field] - sample["ground_z"]) < .01, f"{name} stale {field}")
                    for axis in ("x", "y"):
                        check(abs(sample[axis] - sample["feet_" + axis]) < .01, f"{name} stale foot {axis}")
                start, step, end = [(states[n]["x"], states[n]["y"]) for n in labels]
                check(50 <= dist(start, step) <= 61, f"{route} step did not travel half a meter")
                check(dist(start, end) <= 10, f"{route} did not walk back to the arrival")
            historical = OLD.read_bytes()
            for label in ("v1", "migrated", "skip_guard", "jump_guard", "seam", "busy", "parked"):
                check(states[label]["checkpoint"].encode("ascii") == historical,
                      f"{label} lost the original farm")
            saved = states["kept"]["checkpoint"]
            check(saved.startswith("world 2\n") and RIM in saved, "Wrong second checkpoint")
            for label in ("extra", "lifted", "corrupt", "restored", "same_dawn", "home"):
                check(states[label]["checkpoint"] == saved, f"{label} modified the good copy")
            for label in ("ordinary", "restart", "ordinary_morning"):
                check("checkpoint" not in states[label], f"{label} retained a test snapshot")

    w = Journey().wait(.7).mark("ordinary", portable=False, **FRESH_PAILS)

    def command(name):
        return w.do("portable", name).wait(.14)

    def check_arrival(route, point, load, second):
        # The 30 Hz controller takes 10.93 cm steps and stops within 10 cm.
        # Walk back from the local socket by at least half a meter, then return.
        x, y = point["x"], point["y"]
        dx, dy = (0, -60) if point["visitor"] == OTHER else (-60, 0)
        flags = dict(accepted=True, visitor=point["visitor"], world_second=second,
                     next_dawn=111600 if second < 111600 else 198000, dawn_events=0,
                     active_rate=0., clock=second / 3600, grounded=True, jump=0.,
                     takeoffs=0, landings=0, **load)
        w.wait(.55).mark(route + "_idle", x=x, y=y, **flags)
        w.go(x + dx, y + dy).wait(.55).mark(route + "_out", **flags)
        w.go(x, y).wait(.55).mark(route + "_back", **flags)

    # Ring twice at the barn. Carry and fill the original pail. The synthetic
    # clock and three berries are fixed in v1 for byte-for-byte comparison.
    command("begin").at(408, -995).look(2, -5).key().wait(3.).key().wait(.26)
    w.shot("home_bell", bell_age=(.3, .55), bell_roll=(-30., -4.))
    w.wait(3.).at(*BARN).look(-90, -42).key().wait(.9)
    w.at(*WELL).look(-90, -23).key().wait(1.25)
    common = dict(portable=True, item_id=PAIL, item_full=True, quantity=3, stored_0=True,
                  stored_1=False, rest_water_1=False)
    carried = dict(support="", rest_water_0=False, **carrying(0, True))
    rested = dict(support=RIM, rest_yard_0=2, rest_water_0=True, rest_error_0=0., **HOME)
    first = dict(world_second=60120, clock=16.7, **ledger(FARM, 2, 1, 25200, 111600))
    fresh = ledger(OTHER, 0, 0, None, 111600)
    home = dict(visitor=FARM, x=408., y=-995.)
    there = dict(visitor=OTHER, x=-13880., y=-299.)
    clean = dict(doing=Aim.NONE, hint="", hand_age=0., contact=False, bell_age=10., bell_roll=0.)

    command("record").shot("v1", accepted=True, visitor=FARM, **common, **first, **carried)
    command("restore").shot("migrated", accepted=True, **home, **first, **fresh, **common, **carried, **clean)
    check_arrival("migration", home, carried, 60120)
    # Both pause controls use the ordinary household clock. Only explicit
    # trial steps may change time before Restart evening.
    steady = dict(menu=-1, dawn_events=0, next_dawn=111600, active_rate=0.,
                  **home, **first, **fresh, **common, **carried)
    morning(w).mark("skip_guard", **steady)
    w.option(4, "Enter").close().wait(.3).mark("jump_guard", **steady)
    command("cross")
    check_arrival("crossing", there, carried, 60120)
    w.look(90, -32).shot("seam", accepted=True, **there, **first, **fresh, **common, **carried, **LEAVE)
    w.key()
    command("restore").mark("busy", accepted=False, bucket_busy=True, **there, **common)
    w.wait(.9)
    command("sync").shot("parked", accepted=True, **there, **common, **rested, **first, **fresh, **TAKE)
    w.look(112, -10).mark("bell", target=Aim.Bell, offer_ready=True).key().wait(.26)
    w.shot("other_bell", bell_age=(.3, .55), bell_roll=(-30., -4.), **there, **common, **rested,
           **first, **ledger(OTHER, 1, 0, None, 111600))
    w.wait(3.)
    command("before").mark("eve", accepted=True, world_second=111599,
                           **ledger(FARM, 2, 1, 25200, 111600), **ledger(OTHER, 1, 0, None, 111600))
    dawn = dict(world_second=111600, clock=31., next_dawn=198000, dawn_events=0, **ledger(FARM, 2, 2, 111600, 198000))
    after = ledger(OTHER, 1, 1, 111600, 198000)
    command("dawn")
    command("keep").look(90, -27).shot("kept", accepted=True, **there, **common, **rested, **dawn, **after)
    # Change two facts after recording. Corruption must leave the newer live
    # state intact. A valid restore must bring back the earlier resting pail.
    extra = ledger(OTHER, 2, 1, 111600, 198000)
    w.look(112, -10).key().wait(3.).mark("extra", **dawn, **extra, **rested)
    w.look(90, -27).key().wait(.9)
    command("sync").shot("lifted", accepted=True, **there, **common, **carried, **dawn, **extra)
    command("corrupt").mark("corrupt", accepted=False, **there, **common, **carried, **dawn, **extra)
    command("restore")
    check_arrival("recovery", there, rested, 111600)
    w.look(90, -27).shot("restored", accepted=True, **there, **common, **rested,
                        **dawn, **after, **clean, **TAKE)
    command("dawn").mark("same_dawn", accepted=True, **there, **dawn, **after, **rested)
    w.key().wait(.9)
    command("sync").mark("ready", accepted=True, **carried, **there)
    command("cross").look(2, -13).shot("home", accepted=True, **home, **common, **carried,
                                      **dawn, **after, **clean)
    check_arrival("return", home, carried, 111600)
    command("tomorrow").mark("next", accepted=True, world_second=198000, clock=55., **home,
                             next_dawn=284400, dawn_events=0,
                             **ledger(FARM, 2, 3, 198000, 284400), **ledger(OTHER, 1, 2, 198000, 284400))
    w.reset().mark("restart", portable=False, dawn_events=0, next_dawn=111600, **FRESH_PAILS)
    return morning(w).mark("ordinary_morning", menu=-1, portable=False, clock=(31., 31.1),
                           dawn_events=1, next_dawn=198000, active_rate=12.)
