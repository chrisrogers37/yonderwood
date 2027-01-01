"""Fixed exterior views and short walks. The village and mill trips cover the full routes."""
from interaction_ids import Aim
from probe import check

# XY in the valley, then heading and tilt. Use identical cameras for solo timing.
POTTERY = (-14140, -1250, -98, 5)
MILL = (-5270, -60, 67, 6)


def view(w, camera):
    x, y, heading, pitch = camera
    return w.at(x, y).look(heading, pitch).wait(.65)


def village_kit():
    from scenarios import Walk, morning, POTTER, YARD, MILLER, SACK

    class Frontage(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            for label in self.expected:
                state = states[label]
                check(not state['inside'] and not state['invites'] and not state['has_jar']
                      and not state['jar_returned'] and not state['mill_spoken'],
                      f'Unexpected encounter at {label}')
            a, b = states['paddles'], states['turning']
            check(abs(b['mill_pitch'] - a['mill_pitch']) > 2, 'Wheel did not turn')
            check(b['clock_seconds'] > a['clock_seconds'], 'Stopped clock at the wheel')

    w = morning(Frontage().wait(.6)).key('H')
    view(w, POTTERY).shot('pottery_roof', hud=False)
    w.go(-14140, -1900).go(*YARD).aim(POTTER).wait(.4).shot('wheel_yard', target=Aim.Potter)
    w.go(-14522, -2180).look(-90, 12).shot('workshop_doors')
    w.go(-14522, -2480).look(-90, 24).shot('glazed_eaves')
    # Press forward against each closed facade, then back out by ordinary input.
    w.down('W').wait(.85).up('W').wait(.25).mark('workshop_stop', y=(-2645, -2628))
    w.go(-14522, -2150).go(-13904, -2150).look(-90, 15).shot('drying_bay')
    w.go(-14795, -2150).look(-90, 18).shot('kiln_crown')

    view(w, MILL).shot('mill_roof', hud=False)
    w.at(*SACK).aim(MILLER).wait(.4).shot('sack_yard', target=Aim.Fergus)
    w.go(-4430, 740).look(90, 19).shot('hoist')
    w.go(-4430, 1080).look(90, 4).shot('loading_doors')
    w.down('W').wait(.85).up('W').wait(.25).mark('loading_stop', y=(1240, 1257))
    w.go(-4430, 870).go(-4020, 870).look(125, 27).shot('slate_verge')
    view(w, (-3970, 900, 71, -2)).shot('paddles').wait(.8).shot('turning')
    view(w, (-3960, 740, 107, -7)).shot('waterline')
    view(w, (-5610, 845, 60, 6)).shot('green_shutters')
    return w.go(-5270, 845).look(90, 2).down('W').wait(1.7).up('W').wait(.25).mark(
        'annex_stop', y=(1302, 1319))


def village_cost():
    """Separate wall-clock samples. These are whole views, including the surrounding scene."""
    from scenarios import Walk, morning
    w = morning(Walk().wait(.8)).key('H')
    for name, camera in (('pottery', POTTERY), ('mill', MILL)):
        view(w, camera).wait(2).mark(name + '_warm', hud=False)
        w.wait(15).mark(name, hud=False, frames=(60, 10000), resolution='1280x720')
    return w
