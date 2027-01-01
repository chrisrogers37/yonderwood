"""One continuous crossing trip, isolated controls and a return with the barn pail."""
from interaction_ids import Aim
from footing_walk import LANE
from free_hand_walk import BARN, ONE_EACH
from homestead_walks import carrying
from probe import check

FORD = 'valley.stream.ford'
GAP = 'valley.stream.gap'
EAST, WEST = -5290, -6190
FORD_Y, GAP_Y = -2960, -3440
BRIDGE_PATH = [(-6100, -2250), (-6090, -1650), (-5910, -1016)]
DRY = dict(depth=0, grounded=True, river_flight=False)
GRAVEL = dict(depth=(23.9, 24.1), grounded=True, river_route=FORD, river_flight=False)
DECK = dict(x=(-5358, -5330), foot_region=1, foot_material=1, **DRY)


def _jump(w, direction, n):
    west = direction == 'west'
    yaw, start = (180, -5540) if west else (0, -5940)
    finish = (-5990, -5920) if west else (-5560, -5490)
    route = dict(river_route=GAP, river_span=290, river_reject='', hud=False)
    w.go(EAST if west else WEST, GAP_Y).look(yaw, -28)
    w.shot('gap_' + direction, **DRY, **route)
    w.go(start, GAP_Y).look(yaw, -38)
    w.mark('launch_' + direction, x=(start-10, start+10), takeoffs=n-1, landings=n-1, **DRY, **route)
    w.down('LeftShift').down('W').down('SpaceBar').wait(.31)
    w.up('SpaceBar').up('W').up('LeftShift')
    w.shot('flight_' + direction, grounded=False, river_flight=True, depth=(54, 56),
           takeoffs=n, landings=n-1, **route)
    if west:
        w.key('Escape').mark('suspended', menu=0, grounded=False, river_flight=True)
        w.wait(.5).mark('still_suspended', menu=0, grounded=False, river_flight=True).key('Escape')
    w.wait(.65).mark('land_' + direction, x=finish, hit_x=finish, hit_y=(GAP_Y-11, GAP_Y+11),
                     takeoffs=n, landings=n, river_landing_depth=0, river_airtime=(.62, .70),
                     foot_region=0, **DRY, **route)


def _controls(w):
    # Raw movement can push against a limit without the go driver's stall timeout.
    for name, y, sprint, reason in [('short', GAP_Y, False, 'clearance'),
                                    ('outside', -3200, True, 'outside')]:
        w.reset().at(-5540, y).look(180, -29)
        if sprint:
            w.down('LeftShift')
        w.down('W').down('SpaceBar').wait(.09)
        w.mark(name, x=(-5610, -5560), depth=(0, 4), grounded=True, takeoffs=0, landings=0,
               river_flight=False, river_reject=reason)
        w.up('SpaceBar').up('W').up('LeftShift')
    w.reset().at(-5540, GAP_Y).look(180, -38).down('W').wait(1.5)
    w.mark('deep_stop', x=(-5684, -5679), depth=(36, 39), grounded=True, river_reject='depth')
    w.wait(.4).up('W').mark('deep_hold', grounded=True, river_reject='depth')
    w.down('S').wait(1.4).up('S').mark('back_out', **DRY)
    # First jump in place, then along the opposite shelf. Turn inward
    # after takeoff, when stepping just 2 cm would already be too deep.
    for side, x, key in [('east', -5681.5, 'D'), ('west', -5798.5, 'A')]:
        w.reset().at(x, GAP_Y).look(90, -28)
        if side == 'west':
            w.down('W')
        w.down('SpaceBar').wait(.02).up('W').up('SpaceBar').down(key).wait(.32)
        w.mark('turn_' + side, x=(x-.1, x+.1), grounded=False, river_flight=True,
               river_reject='', y=(-3407, -3400) if side == 'west' else (GAP_Y-.1, GAP_Y+.1))
        w.up(key).wait(.6).mark('settle_' + side, grounded=True, takeoffs=1, landings=1,
                                hit_x=(x-.1, x+.1), river_reject='',
                                hit_y=(-3376, -3370) if side == 'west' else (GAP_Y-.1, GAP_Y+.1))
    w.reset().at(-13850, 3520).look(90, -14).down('LeftShift').down('W').wait(.02)
    w.down('SpaceBar').wait(1.4).up('SpaceBar').up('W').up('LeftShift')
    w.shot('wide_reach', y=(3743, 3750), hit_y=(3743, 3750), takeoffs=1, landings=1, **DRY)


def _verify(states, report):
    for a, b in [('suspended', 'still_suspended'), ('deep_stop', 'deep_hold')]:
        for key in ('x', 'y', 'z'):
            check(abs(states[a][key] - states[b][key]) < .01, a + ' moved on ' + key)
    for key in ('river_segments', 'clock_seconds'):
        check(states['suspended'][key] == states['still_suspended'][key], 'pause changed ' + key)
    trips = {}
    for direction in ('west', 'east'):
        start, air, end = (states[prefix + direction] for prefix in ('launch_', 'flight_', 'land_'))
        count = end['river_segments'] - start['river_segments']
        check(start['river_segments'] < air['river_segments'] < end['river_segments'], 'missing flight')
        check(count >= 58, 'too few sweeps')
        check(abs(end['z'] - end['footing_z']) < .1, 'unsupported landing')
        distance = abs(end['hit_x'] - start['x'])
        check(abs(distance - 630 * end['river_airtime']) < 1, 'flight speed changed')
        trips[direction] = dict(span=start['river_span'], travel=distance, depth=air['depth'],
                                seconds=end['river_airtime'], segments_through_settle=count,
                                landing_depth=end['river_landing_depth'])
    report['river_crossings'] = trips


def readable_river():
    from scenarios import Walk, path, STEP

    class River(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            _verify(states, report)

    w = River().wait(.7).key('H').at(EAST, FORD_Y)
    for direction, yaw, bank in [('west', 180, WEST), ('east', 0, EAST)]:
        # Include both options in one glance before facing straight across.
        w.look(-151 if yaw == 180 else -29, -23).shot('choice_' + direction, hud=False, **DRY)
        w.look(yaw, -22).shot('ford_to_' + direction, hud=False, river_route=FORD, **DRY)
        w.go(-5740, FORD_Y).look(yaw, -46).shot('gravel_' + direction, hud=False, **GRAVEL)
        w.go(bank, FORD_Y).mark('exit_' + direction, x=(bank-10, bank+10), takeoffs=0, landings=0, **DRY)
    _jump(w, 'west', 1)
    _jump(w, 'east', 2)
    w.go(EAST, FORD_Y).go(WEST, FORD_Y).mark('west_bank', landings=2, **DRY)
    path(w, BRIDGE_PATH).look(0, -14).shot('bridge_home', hud=False, **DRY)
    w.go(-5344, -1016).mark('deck_home', **DECK).go(-4810, -1016)
    w.mark('home_bank', x=(-4820, -4800), takeoffs=2, landings=2, **DRY)
    _controls(w)

    # Ordinary pickup and transport throughout, including the approach from home.
    load = dict(**carrying(0, False), **ONE_EACH)
    path(w.reset().key('R'), LANE).go(*BARN).look(-90, -42).mark('offer_pail', target=Aim.Pail)
    w.key().wait(.85).mark('lift_pail', **load)
    path(w, LANE[::-1]).go(*STEP).route('-home').go(-4250, -937).go(-4810, -1016)
    w.go(-5344, -1016).mark('pail_deck', **load, **DECK)
    path(w, BRIDGE_PATH[::-1]).go(WEST, FORD_Y).mark('pail_bank', **load, **DRY)
    w.go(-5740, FORD_Y).look(0, -36).shot('pail_ford', **load, **GRAVEL)
    w.go(EAST, FORD_Y).mark('pail_across', x=(EAST-12, EAST+12), **load, **DRY)
    w.go(EAST, GAP_Y).go(-5540, GAP_Y).look(180, -35)
    w.mark('pail_takeoff', river_route=GAP, x=(-5550, -5530), **load, **DRY)
    w.down('LeftShift').down('W').down('SpaceBar').wait(.31)
    w.up('SpaceBar').up('W').up('LeftShift')
    w.shot('pail_flight', river_flight=True, grounded=False, depth=(54, 56), **load)
    return w.wait(.7).mark('pail_landed', x=(-5990, -5920), landings=1, takeoffs=1,
                           river_airtime=(.62, .70), river_landing_depth=0, **load, **DRY)
