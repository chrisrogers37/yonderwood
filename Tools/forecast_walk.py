"""Rehearse a changing period, a frozen outing and the existing in-memory restore."""

from free_hand_walk import BARN
from probe import check
from weather_observations import verify_packaged as verify_forecasts


def forecast_walk():
    from scenarios import Walk, morning

    class ForecastWalk(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            verify_forecasts(states)
            for label, state in states.items():
                check(state["climate"]["place"] == "valley.farm", f"{label} left the valley farm")
            check("settlement" not in states["rejected"], "Invalid trial took over the outing")
            for label, second in (("before", 71999), ("edge", 72000), ("after", 72001),
                                  ("middle", 72600), ("waited", 111600), ("restored", 111600)):
                check(abs(states[label]["clock"] * 3600 - second) < .00001, f"{label} missed its endpoint")
            for labels in (("paused", "held"), ("evening", "rejected"), ("middle", "sky", "live"),
                           ("waited", "walked", "kept", "restored")):
                for label in labels[1:]:
                    check(states[label]["forecast"] == states[labels[0]]["forecast"],
                          f"{label} changed the forecast at the same instant")
            check(states["held"]["clock_seconds"] == states["paused"]["clock_seconds"],
                  "Active time advanced during pause")
            check(states["walked"]["clock_seconds"] > states["waited"]["clock_seconds"]
                  and abs(states["walked"]["lake_ripple"] - states["waited"]["lake_ripple"]) > .01,
                  "Stopping world time stopped the breeze")
            check(states["tomorrow"]["forecast"]["period"] != states["kept"]["forecast"]["period"],
                  "Tomorrow reused the same period")
            saved = states["kept"]["checkpoint"]
            check(saved and saved == states["restored"]["checkpoint"], "Restore replaced the checkpoint")

    w = ForecastWalk().wait(.65).key("H").shot("start", preview=-1, portable=False)
    w.option(2, "Left", 4).mark("paused", menu=2, rate=0).wait(.85).mark("held", menu=2)
    w.option(4, "Right").option(4, "Enter").close().mark("evening", clock=19., rate=0)

    w.do("settlement", "home-first", 2, 1).wait(.15).mark("rejected", clock=19., rate=0)

    # The menu lands on whole hours. The rehearsal steps the same world clock
    # to exact neighboring seconds without relying on frame duration.
    w.do("world_second", 71999).wait(.25).shot("before", clock=71999 / 3600)
    w.option(4, "Right").option(4, "Enter").close().shot("edge", clock=20.)
    w.do("world_second", 72001).wait(.25).mark("after", clock=72001 / 3600)
    w.do("world_second", 72600).wait(.3).shot("middle", clock=72600 / 3600)
    w.option(3, "Right", 8).close().wait(.4).shot("sky", preview=7)
    w.option(3, "Left", 8).close().wait(.4).shot("live", preview=-1)

    morning(w).shot("waited", clock=31., rate=0, portable=False)
    w.key("W", .5).wait(.65).shot("walked", clock=31., distance=(150, 180))

    # At 01:00 on the following night the valley seed selects rain.
    w.option(4, "Right", 5).option(4, "Enter").close().mark("rain_period", clock=49.)

    # Use the real portable trial and hand. Keep a morning, move one day
    # beyond it and reconstruct the saved endpoint with a fresh outing.
    def command(operation):
        return w.do("portable", operation).wait(.25)

    w.reset().wait(.65)
    command("begin").at(*BARN).look(-90, -42).key().wait(1.15)
    command("record").mark("recorded", accepted=True, world_second=60120)
    command("restore").mark("migrated", accepted=True, world_second=60120)
    command("dawn")
    command("keep").mark("kept", accepted=True, world_second=111600, clock=31.)
    command("tomorrow").mark("tomorrow", accepted=True, world_second=198000, clock=55.)
    command("restore").shot("restored", accepted=True, world_second=111600, clock=31.)
    return w.reset().shot("restart", clock=16.7, portable=False, preview=-1)
