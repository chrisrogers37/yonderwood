"""Continuous walk to the stock farm, plus isolated movement checks."""
from interaction_ids import Aim

# Follow the same bends in reverse on the way back to the village road.
LANE = [(-9690, -990), (-9530, -1670), (-9140, -2320), (-9060, -3010),
        (-9400, -3720), (-9500, -4350), (-9500, -4850)]
DEFAULT = dict(pace=328, run_pace=452, sprint_pace=630)
ON_FOOT = dict(jog=False, sprinting=False, hud=False, survey_z=0, **DEFAULT)


def _view(w, name, point, yaw, pitch=-6, **extra):
    x, y = point
    w.look(yaw, pitch).shot(name, x=(x-20, x+20), y=(y-20, y+20), **ON_FOOT, **extra)


def _outbound(w, full):
    from scenarios import VILLAGE_ROAD, STEP, JAR_START, path

    w.key('H')
    if full:
        _view(w, 'leaving_home', STEP, 166, market_level=0., **JAR_START)
    w.route('-home').go(-4250, -937).go(-4810, -1016)
    if full:
        _view(w, 'bridge_out', (-4810, -1016), 180)
    path(w, VILLAGE_ROAD[:4])
    if full:
        _view(w, 'wooded_road', VILLAGE_ROAD[3], 166, -3)
    w.go(*VILLAGE_ROAD[4])
    if full:
        _view(w, 'turnoff', VILLAGE_ROAD[4], -125)
    path(w, LANE[:2])
    if full:
        _view(w, 'screened_bend', LANE[1], -63)
    path(w, LANE[2:4])
    if full:
        _view(w, 'first_glimpse', LANE[3], -115)
    w.go(*LANE[4])
    if full:
        _view(w, 'open_gate', LANE[4], -94, -2, z=-300.)
    path(w, LANE[5:])
    _view(w, 'farmhouse', LANE[-1], -68, -2, z=-300.)
    return w


def installed_road(w):
    return _outbound(w, full=False).key('H')


def road_walk():
    from scenarios import Walk, VILLAGE_ROAD, SQUARE, AT_WELL, YARD, STEP, JAR_START, path

    w = _outbound(Walk().wait(.65), full=True)
    _view(w, 'pasture', LANE[-1], 176, -7, z=-300.)
    w.do('survey', -9400, -2600, 8500).wait(.4).shot('lane_overhead', survey_z=8500, view_height=8500.)
    w.do('survey', -9500, -4850, 3000).wait(.4).shot('yard_overhead', survey_z=3000, view_height=3000.)
    w.do('survey', 0, 0, 0).wait(.4)
    _view(w, 'way_out', LANE[-1], 85, view_height=-129.)
    path(w, LANE[-2:3:-1])
    _view(w, 'gate_return', LANE[4], 64)
    path(w, LANE[3::-1])
    _view(w, 'road_ahead', LANE[0], 74)
    w.go(*VILLAGE_ROAD[4])
    _view(w, 'toward_village', VILLAGE_ROAD[4], 163, -3)
    path(w, VILLAGE_ROAD[5:-1]).go(*SQUARE)
    w.look(90, 14).shot('village_well', **AT_WELL, **ON_FOOT)
    w.go(*VILLAGE_ROAD[-1]).go(-14140, -1250).go(-14350, -1820).go(*YARD)
    _view(w, 'potter', YARD, -90, -21, target=Aim.Potter)
    w.go(-14350, -1820).go(-14140, -1250)
    path(w, VILLAGE_ROAD[::-1]).go(-4800, -1016).go(-3594, -766).route('home').go(*STEP)
    _view(w, 'back_home', STEP, 0, -8, inside=False, invites=0, **JAR_START)
    return w


def travel_pace():
    from scenarios import Walk
    from chamomile_walks import BENCH, YARD

    w = Walk().wait(.65)
    # One second on the same level stretch. At fixed 30 Hz, .99 ends on
    # tick 30 even if the timer would round 1.0 up to an extra frame.
    def measure(name, speed, jog=False, sprinting=False):
        w.at(-12610, -750).look(180, 0).down('W').wait(.99)
        end = -12610 - speed
        w.mark(name, x=(end-1, end+1), y=(-751, -749), z=-560., depth=0,
               jog=jog, sprinting=sprinting, **DEFAULT).up('W').wait(.2)

    measure('walk', 328)
    w.key('R')
    measure('run', 452, jog=True)
    w.key('R').down('LeftShift')
    measure('sprint', 630, sprinting=True)
    w.up('LeftShift').down('C').wait(.6)
    measure('crouch', 88)
    w.up('C').wait(.6)
    w.option(1, count=0).shot('walk_setting', menu=1, **DEFAULT)
    w.option(1, 'Left').mark('slower', pace=308)
    w.option(1, 'Right', 2).mark('faster', pace=348)
    w.option(1, 'Right', 4).mark('top_pace', pace=400)
    w.option(1, 'Enter').close().mark('restored', menu=-1, **DEFAULT)

    # Enter through the shed opening, then turn toward the workbench.
    x, y = BENCH
    w.at(*YARD[-1]).go(720, -1880).go(x, y).look(0, -35)
    stop = dict(x=(x-10, x+10), y=(y-10, y+10), z=22., target=Aim.HerbBench, jog=False, **DEFAULT)
    w.shot('bench_stop', **stop)
    return w.wait(.7).mark('bench_still', **stop)
