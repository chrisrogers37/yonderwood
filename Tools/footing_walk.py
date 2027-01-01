"""Matched controller trips at the rehearsal's fixed 30 Hz. Isolated bank probes follow supper."""
from math import ceil, cos, floor, tau
from interaction_ids import Aim
from free_hand_walk import BARN, ONE_EACH
from homestead_walks import HOME, carrying
from probe import check

SPEEDS = {'walk': 328, 'run': 452, 'sprint': 630}
LANE = [(-547, -3012), (-557, -1920), (146, -1880), (152, -1210), (904, -1210)]
# Cottage.cpp stone boxes, west edge = centre X minus half the full length.
# Keep the existing 22 cm support level on the top tread and sill.
UPPER_EDGE = -487 - 119/2
LOWER_EDGE = -555 - 52/2
REST = ('x', 'y', 'z', 'footing_z', 'foot_region', 'foot_phase', 'strides',
        'takeoffs', 'landings', 'foot_sounds', 'hit_time')
PAUSED = (*REST, 'clock_seconds', 'eye_z', 'jump', 'stance')


def installed_footing(w):
    """Start after reset. Check a refused jump, release, actual jump and quiet stop."""
    w.down('C').key('SpaceBar').mark('tread_low', grounded=True, takeoffs=0, landings=0)
    w.up('C').wait(.5).down('SpaceBar').wait(.29)
    w.mark('tread_air', grounded=False, takeoffs=1, landings=0, jump=(43, 52))
    w.wait(.85).up('SpaceBar').wait(.2)
    return w.mark('tread_rest', grounded=True, takeoffs=1, landings=1, jump=0,
                  z=22, footing_z=22, hit_material=2, foot_sounds=1)


def _same(a, b, fields, name):
    for key in fields:
        check(a[key] == b[key], f'{name} changed {key}')


def _trace(rows, speed, bridge, pail):
    """Check independent height and timing oracles against raw W, without go steering."""
    first = rows[0]
    start = -4810 if bridge else -500
    check(abs(first['x'] - start) <= 12, 'wrong approach')
    check(abs(first['y'] + (1016 if bridge else 2984)) <= 12, 'off centre')
    patches = {}
    peak = 0.
    for tick, row in enumerate(rows):
        x = row['x']
        label = f'{speed} cm/s frame {tick} at {x:.2f}'
        dt = row['clock_seconds'] - first['clock_seconds']
        check(abs(dt - tick / 30) < .001, label + ' missed tick')
        check(abs(first['x'] - x - speed * dt) < 1, label + ' pace')
        check(abs(row['y'] - first['y']) < 1, label + ' drift')
        check(row['pail'] == pail, label + ' carry')
        check(row['grounded'] and row['takeoffs'] == row['landings'] == 1, label + ' impact')
        if bridge:
            deck = -5841 <= x <= -4847
            height = -518 + 36*cos((x+5344)*.00315) if deck else -525
            patch, material = deck, int(deck)
        else:
            height = 22 if x >= UPPER_EDGE else 11 if x >= LOWER_EDGE else 0
            patch, material = height, 2 if height else 0
        check(row['foot_material'] == material, label + ' surface')
        check(patches.setdefault(patch, row['foot_region']) == row['foot_region'], label + ' region')
        check(abs(row['footing_z'] - height) < .1 and abs(row['z'] - height) < .1, label + ' height')
        if tick:
            peak = max(peak, abs(row['eye_z'] - rows[tick-1]['eye_z']))
            check(peak <= 5, label + ' view moved more than 5 cm in one tick')
    check(len(rows) > 30 or not bridge, 'missing one-second sample')
    check(len(set(patches.values())) == (2 if bridge else 3), 'missing distinct supports')
    check(rows[-1]['x'] < (-5900 if bridge else -625), 'short crossing')
    if bridge:
        check(abs(first['x'] - rows[30]['x'] - speed) < 1, 'one second displacement')
        # The crown is 43 cm above the banks. Leave room for bob and settling.
        crown = max(row['eye_z'] for row in rows if abs(row['x'] + 5344) < 65)
        for bank in (first, rows[-1]):
            check(33 < crown - bank['eye_z'] < 50, 'view missed bridge profile')
        # Each .75 crossing in the unwrapped gait is one step. The prior
        # landing was well before the bridge so no beat is suppressed here.
        phase = rows[-1]['foot_phase']
        change = phase - first['foot_phase']
        duration = rows[-1]['clock_seconds'] - first['clock_seconds']
        check(abs(change - duration * (114 + .23*speed) * .065/tau) < .001, 'bridge cadence')
        expected = floor(phase + .25) - floor(first['foot_phase'] + .25)
        steps = rows[-1]['strides'] - first['strides']
        check(steps == expected, 'stride count disagrees with bridge phase')
        check(steps > 0 and rows[-1]['foot_sounds'] - first['foot_sounds'] == steps,
              'silent or doubled footfalls')
    return round(peak, 3)


def _trip(states, prefix, speed, pail):
    def at(name):
        return states[prefix + name]

    _same(at('air'), at('pause'), PAUSED, prefix + 'pause')
    _same(at('stop'), at('still'), REST, prefix + 'slope')
    for name in ('stop', 'reverse', 'again'):
        sample = at(name)
        check(abs(sample['z'] - sample['footing_z']) < .1, prefix + name + ' floating')
    check(at('reverse')['z'] > at('stop')['z'] + 5, prefix + 'no uphill return')
    check(abs(at('again')['z'] - at('stop')['z']) < 7, prefix + 'missed reversal')
    launch, hit = at('launch'), at('hit')
    check(abs(hit['hit_time'] - launch['clock_seconds'] - 612/930) < .035, prefix + 'impact time')
    for axis in ('x', 'y'):
        check(abs(hit['hit_' + axis] - launch[axis]) < .1, prefix + 'impact ' + axis)
    check(hit['foot_sounds'] == launch['foot_sounds'] + 1, prefix + 'landing sound')
    check(hit['foot_phase'] == launch['foot_phase'], prefix + 'air stride')
    return {name: _trace([at(name + str(i)) for i in range(count)], speed, name == 'deck', pail)
            for name, count in _counts(speed).items()}


def _counts(speed):
    # Include both banks and allow 12 cm of approach error in either direction.
    return {'step': 1 + ceil(150*30/speed), 'deck': 1 + ceil(1105*30/speed)}


def _dry_jump(w):
    # From the stationary 22 cm tread, solve 22 + 306t - 465t² = 0.
    # Touchdown is between ticks 21 and 22. The first grounded sample
    # should already be past the hit point and the walk must continue.
    w.reset().look(180, -33).mark('dry_start', x=-500, y=-2984, z=22, grounded=True,
                                 jog=False, takeoffs=0, landings=0)
    # Request the porch view on tick 9. The rendered frame is tick 10,
    # directly under the trim. A record alone cannot catch an obscured view.
    air = dict(grounded=False, takeoffs=1, landings=0)
    w.down('W').down('SpaceBar').wait(.29).shot('dry_rise', x=(-599, -598), **air)
    w.mark('dry_rise_rendered', x=(-610, -609), eye_z=(243.2, 243.5), **air)
    w.wait(.35).mark('dry_air', x=(-730, -729), **air)
    hit = dict(grounded=True, takeoffs=1, landings=1, jump=0, hit_material=0,
               hit_x=(-737.4, -737.2), hit_y=(-2984.1, -2983.9))
    w.wait(.02).mark('dry_hit', x=(-741, -740), **hit)
    w.wait(.06).up('W').wait(.3).shot('dry_held', x=(-763, -762), foot_phase=(.149, .151),
                                     foot_sounds=1, **hit)
    # Both input events occur before the next simulation tick. Polling
    # held state alone would miss the new press and leave the feet planted.
    w.up('SpaceBar').down('SpaceBar').wait(.02)
    w.mark('dry_repress', grounded=False, takeoffs=2, landings=1, jump=(8, 11))
    return w.wait(.95).up('SpaceBar').mark('dry_rest', grounded=True, takeoffs=2,
                                           landings=2, jump=0, hit_material=0)


def _banks(w):
    """Independent fixtures. These are diagnostic sites, not a reported player location."""
    air = dict(grounded=False, takeoffs=1, landings=0)
    landed = dict(grounded=True, takeoffs=1, landings=1, jump=0)
    # At Y=-3200 the stream centre is -5740. The east edge is -5595.
    # Depth increases by .44 per cm west, so x < -5683.636... is forbidden.
    # Raw W avoids go's timeout and lets the player push against the limit.
    edge = dict(x=(-5683.64, -5680), y=(-3200.1, -3199.9), depth=(37, 39), sprinting=False)
    for jumping in (False, True):
        w.reset().at(-5574, -3200).look(180, -22).down('LeftShift').down('W').wait(.02)
        if jumping:
            w.mark('creek_launch', x=(-5595.1, -5594.9), sprinting=True, depth=(0, .05),
                   grounded=True, takeoffs=0, landings=0)
            # This line misses the safe shelves. Refuse the launch before
            # deep entry and finish the approach on supported shallows.
            refused = dict(grounded=True, takeoffs=0, landings=0, jump=0, river_reject='outside')
            w.down('SpaceBar').wait(.02).mark('creek_refused', sprinting=True, depth=(9, 10), **refused)
            w.wait(.66).mark('creek_stop', **refused, **edge).wait(.02).mark('creek_hold', **refused, **edge)
            w.wait(.8).mark('creek_rest', **refused, **edge).up('SpaceBar')
        else:
            w.wait(1.35).mark('creek_sprint', grounded=True, takeoffs=0, landings=0, **edge)
        w.up('W').up('LeftShift')

    # Same bank, travelling along the shallow shelf. The 6.6 cm depth allows
    # jumping and walking but sprint must remain unavailable even with Shift.
    shallow = dict(depth=(6.5, 6.7), x=(-5610.1, -5609.9), sprinting=False)
    w.reset().at(-5610, -3200).look(90, -22).down('LeftShift').down('W').down('SpaceBar')
    w.wait(.32).mark('shelf_air', y=(-3166, -3165), **air, **shallow)
    w.wait(.66).mark('shelf_landed', y=(-3097, -3095), hit_y=(-3135, -3132), **landed, **shallow)
    w.up('SpaceBar').up('W').up('LeftShift')

    # Glenoran::Bank(-13850) = 3750. The authored lane stops at the dry
    # waterline independently of the 39 cm depth test on the other reach.
    bank = dict(x=(-13850.1, -13849.9), y=(3743, 3750), depth=0, sprinting=False)
    w.reset().at(-13850, 3520).look(90, -12).down('LeftShift').down('W').wait(.02)
    w.mark('lane_launch', sprinting=True, grounded=True).down('SpaceBar').wait(.49)
    w.mark('lane_air', **bank, **air).wait(.95).mark('lane_landed', hit_y=bank['y'], **bank, **landed)
    return w.up('SpaceBar').up('W').up('LeftShift')


def _check_banks(states):
    stop = states['creek_stop']
    for name in ('creek_hold', 'creek_rest'):
        check(abs(stop['x'] - states[name]['x']) < .01, name + ' drifted through the limit')
    check(stop['z'] == states['creek_hold']['z'] == states['creek_rest']['z'], 'unsupported drift')
    for name in ('creek_rest', 'lane_landed', 'shelf_landed'):
        row = states[name]
        check(abs(row['z'] - row['footing_z']) < .1, name + ' unsupported landing')


def footing_walk():
    from scenarios import Walk, TRAILS, STEP, path, SEATED

    class Trip(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            elapsed = states['dry_hit']['hit_time'] - states['dry_start']['clock_seconds']
            check(abs(elapsed - .723461) < .001, 'dry jump impact time')
            _check_banks(states)
            report['peak_eye_cm_per_tick'] = {
                prefix: _trip(states, prefix, speed, pail) for prefix, speed, pail in trips}

    w = Trip().wait(.7)
    trips = []
    trail = TRAILS['home'][::-1]
    slope = trail.index((-2734, -1266))
    for loaded in (False, True):
        for mode, speed in SPEEDS.items():
            if trips:
                w.reset()
            prefix = ('pail_' if loaded else 'free_') + mode + '_'
            trips.append((prefix, speed, 0 if loaded else -1))
            load = carrying(0, False) if loaded else HOME
            w.mark(prefix+'fresh', stamina_on=True, stamina=1, takeoffs=0, landings=0)
            if loaded:
                path(w.key('R'), LANE).go(*BARN).look(-90, -42).mark(prefix+'offer', target=Aim.Pail)
                w.key().wait(.85).mark(prefix+'lift', **load)
                path(w, LANE[::-1]).go(*STEP).key('R')
            if mode == 'run':
                w.key('R')
            if mode == 'sprint':
                w.option(9).close()
            w.look(180, -20).wait(.35).mark(prefix+'launch', z=22, grounded=True, **load)
            w.down('SpaceBar').wait(.29).mark(prefix+'air', grounded=False, jump=(43, 52),
                                              takeoffs=1, landings=0, **load)
            w.key('Escape').wait(.45).mark(prefix+'pause', menu=0, grounded=False, jump=(43, 52),
                                               takeoffs=1, landings=0, **load)
            w.key('Escape').wait(.9).up('SpaceBar').wait(.25)
            planted = dict(grounded=True, jump=0, takeoffs=1, landings=1, **load, **ONE_EACH)
            w.mark(prefix+'hit', z=22, hit_material=2, **planted)
            if mode == 'sprint':
                w.down('LeftShift')
            for name, count in _counts(speed).items():
                if name == 'deck':
                    path(w, trail[1:slope+1]).wait(.4).mark(prefix+'stop', **planted)
                    w.wait(.99).mark(prefix+'still', **planted)
                    w.go(*trail[slope-1], 12).mark(prefix+'reverse', **planted)
                    w.go(*trail[slope], 12).mark(prefix+'again', **planted)
                    path(w, trail[slope+1:]).go(-4250, -937, 12).go(-4810, -1016, 12).look(180, -13)
                    if mode == 'walk':
                        w.shot(prefix+'span', **planted)
                w.wait(.4).mark(prefix+name+'0', **planted).down('W')
                for i in range(1, count):
                    # A record consumes no simulation time. Request just one tick per sample.
                    w.wait(.02).mark(prefix+name+str(i), jog=mode == 'run',
                                     sprinting=mode == 'sprint', stamina_on=mode != 'sprint', **planted)
                w.up('W')
            if mode == 'sprint':
                w.up('LeftShift').option(9).close()
            w.mark(prefix+'bank', invites=0, stamina_on=True, **planted)

    # Come all the way back with the same empty bucket, then use the usual invitation.
    w.key('R').go(-4800, -1016).go(-3594, -766).route('home').go(*STEP)
    path(w, LANE).go(*BARN).look(-90, -42).shot('tread_return', target=Aim.Pail, **planted)
    w.key().wait(1).mark('tread_home', **HOME)
    path(w, LANE[::-1]).go(*STEP).key('R').invitation().go(-291, -2984).look(-10, -11)
    w.wait(10).shot('tread_supper', inside=True, landings=1, **SEATED)
    return _banks(_dry_jump(w))


def footing_jump(fps):
    """Short fixed-rate control for the walk off the tread in _dry_jump."""
    from scenarios import Walk

    if type(fps) is not int or fps not in (60, 120):
        raise ValueError('Expected a 60 or 120 Hz jump control')
    flight = .7234610283  # positive root of 22 + 306t - 465t²
    touchdown = ceil(flight * fps)
    ticks = dict(dry_tick=1, dry_apex=fps//3, dry_air=touchdown-1, dry_hit=touchdown,
                 dry_walk=4*fps//5, dry_held=9*fps//5)

    class Jump(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            check(report.get('fixed_fps', fps) == fps, 'incorrect rehearsal frame rate')
            start = states['dry_start']['clock_seconds']
            for name, tick in ticks.items():
                row = states[name]
                t = tick/fps
                # The first interval exposes accidental 30 Hz playback even
                # when all later samples happen to fall on aligned ticks.
                check(abs(row['clock_seconds'] - start - t) < .0001, name + ' tick timing')
                check(abs(row['x'] + 500 + 328*min(t, .8)) < .05, name + ' movement')
                if tick < touchdown:
                    check(abs(row['z'] - (22 + 306*t - 465*t*t)) < .05, name + ' flight')
                else:
                    check(abs(row['hit_time'] - start - flight) < .0001, name + ' contact time')
                    check(abs(row['footing_z'] - row['z']) < .05, name + ' floating')
                    phase = (min(.8, t) - flight) * (114 + .23*328) * .065/tau
                    check(abs(row['foot_phase'] - phase) < .0001, name + ' supported gait')
            _same(states['dry_walk'], states['dry_held'], REST, 'held jump')
            hit = states['dry_hit']
            report['footing_jump'] = dict(fps=fps, hit_x=hit['hit_x'], seconds=hit['hit_time']-start,
                                          phase=states['dry_walk']['foot_phase'])

    w = Jump()
    w.fps = fps
    w.wait(.7).look(180, -18).mark('dry_start', grounded=True, x=-500, y=-2984, z=22,
                                  takeoffs=0, landings=0, foot_sounds=0, foot_phase=0)
    w.down('W').down('SpaceBar')
    previous = 0
    for name, tick in ticks.items():
        # A record consumes no time. A half-tick margin avoids an extra frame
        # when the engine subtracts the fixed delta from the wait timer.
        w.wait((tick - previous - .5)/fps)
        previous = tick
        if tick < touchdown:
            w.mark(name, grounded=False, takeoffs=1, landings=0, foot_sounds=0, foot_phase=0)
        else:
            w.mark(name, grounded=True, jump=0, takeoffs=1, landings=1, foot_sounds=1,
                   strides=0, hit_material=0, hit_x=(-737.32, -737.27), hit_y=(-2984.1, -2983.9))
        if name == 'dry_walk':
            w.up('W')
    return w.up('SpaceBar')
