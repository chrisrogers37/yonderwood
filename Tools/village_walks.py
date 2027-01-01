"""Glenoran's communal well never changes the garden or stock water supply."""
from interaction_ids import Aim
from probe import check


def village_motion():
    from scenarios import Walk, ROAD_FRESH, JAR_START

    class Windlass(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for field in ('well_age', 'pail_z', 'right_curl', 'crank_aim_error'):
                check(abs(states['paused'][field] - states['held'][field]) < .001,
                      f'Windlass moved while paused ({field})')

    w = Windlass().wait(.7).key('H')
    quiet = dict(pail=-1, pail_full=False, water=0, barn_full=False, pasture_full=False)
    grip = dict(visible_arms=1, right_grip='handle', right_curl=(.98, 1.),
                right_skin=(0., .08), right_bend=(0., 22.),
                crank_aim_error=(0., .002), crank_wrist_bend=(0., 22.))
    w.at(-13698, 13).look(-131, -17).shot('pin', target=Aim.Well, pail_z=-553., hud=False)
    w.key().wait(.16).shot('caught', well_age=(.25, .38), hud=False, **grip, **quiet)
    w.wait(.07).shot('sweep', well_age=(.36, .49), hud=False, **grip)
    # Sample the tail of the original touch as well as the fully idle frame.
    w.wait(.39).mark('let_go', visible_arms=0, well_splash=False)
    w.wait(.12).mark('released', visible_arms=0, well_splash=False)
    w.wait(.34).shot('bead', well_drops=1, well_splash=False, **quiet)
    w.wait(.51).shot('raised', pail_z=(-463., -462.), well_splash=False, **quiet)
    w.wait(1.84).shot('splash', well_splash=True, pail_z=-553., **quiet)
    w.wait(.83).mark('clear', well_drops=0, well_splash=False, object_audio=0.)
    w.at(-13710, -167).look(110, -21).mark('reverse', target=Aim.Well)
    w.key().wait(.17).shot('other_side', **grip).key('Escape')
    w.mark('paused', menu=0).wait(.8).mark('held', menu=0)
    w.key('Escape').wait(1.2).shot('resume', pail_z=(-465., -462.), **quiet)
    return w.reset().mark('fresh', well_drops=0, **quiet, **ROAD_FRESH, **JAR_START)


def village_views():
    from scenarios import Walk, SQUARE, YARD, POTTER, RIVER_LANE

    w = Walk().wait(.65).key('H')
    w.at(-11950, -510).look(-176, 4).shot('arrival', hud=False)
    w.at(-13980, -725).look(-103, -6).shot('kiln_lane', hud=False)
    w.at(*YARD).aim(POTTER).shot('potter', hud=False)
    w.at(-12755, -730).look(90, -12).shot('cart', hud=False)
    w.at(-12755, -1080).look(-90, -18).shot('balance', target=Aim.Scales, hud=False)
    w.key().wait(.37).shot('weight', pan_z=(-460, -451), hud=False)
    w.wait(3.).at(*SQUARE).look(90, 14).shot('square', hud=False, pan_z=-444.)
    w.at(-13232, 554).wait(.5).look(-5, -9).shot('sketch', hud=False)
    w.at(*RIVER_LANE[3]).look(112, -4).shot('lane', hud=False)
    w.at(-13870, 3695).look(90, -52).shot('boat', target=Aim.Boat, hud=False)
    w.key().wait(2.22).shot('thread', boat_y=(3859, 3870), hud=False)
    w.wait(3.6).shot('moored', boat_y=(3781, 3783), water=0, hud=False)
    w.at(*RIVER_LANE[-1]).look(75, -11).wait(.8).shot('bank', hud=False)
    w.option(3, 'Right', 21).close().wait(.8).shot('bank_dusk', preview=20, hud=False)
    return w.at(*SQUARE).look(90, 14).wait(.5).shot('square_dusk', preview=20, hud=False)
