"""Compare three carried loads with an uninterrupted walk at the same tick rate."""
from math import ceil, hypot, isfinite

from interaction_ids import Aim
from contact_walks import WOOL
from free_hand_walk import BARN, WELL, ONE_EACH
from homestead_walks import HOME, carrying
from probe import check

LOADS = ('empty', 'wool', 'full')
BARN_LOOP = (1020, -1290)
SHELF = (1100, -1290)
OUTING = dict(sheep='settled', water=0, barn_full=False, pasture_full=False,
              invites=0, seatings=0, jog=False, hud=False, **ONE_EACH)


def pause(w, name, props):
    # Enter and exit each cost a menu tick with no active time. Do not wait
    # after the last key-up, as the next instruction owns the next active tick.
    w.down('Escape').wait(.001).up('Escape').mark(name, menu=0, **props)
    w.wait(.5).mark(name + '_held', menu=0, **props)
    w.down('Escape').wait(.001).up('Escape')


def path(w, load, fps):
    step = fps // 10
    props = dict(OUTING, menu=-1, pitch=-20.)
    if load == 'control':
        props.update(HOME, carry_wool=False)
    else:
        props.update(carry_forward=(-8., 8.), carry_right=(-2.6, 2.6), carry_stride=(0., 1.))
        if load == 'wool':
            props.update(WOOL, folded=False, wool_drop=(1.55, 2.25),
                         wool_across=(-1., 1.), wool_along=(-1., 1.), wool_skew=(-.6, .6))
        else:
            props.update(carrying(0, load == 'full'), carry_water=float(load == 'full'),
                         right_curl=1., stored_0=load == 'full', rest_water_0=False)
            if load == 'full':
                props.update(water_level=26., water_radius=16.12, water_rise=(0., 3.801))
    w.at(*BARN_LOOP).look(180, -20).wait(1.8)
    for tick in range(54 * step + 1):
        if tick % step == 0:
            tenth = tick // step
            # Shots consume one tick. Only take them where the following tick
            # has no input change. Records allow a look in that same tick.
            snap = fps == 30 and load != 'control' and tenth in (1, 12, 20, 45)
            w.mark(f'{load}_{tenth:02}', snap=snap, **props)
            if snap:
                w.mark(f'{load}_{tenth:02}_rendered', **props)
                continue
            if tenth == 10 and load != 'control':
                w.up('W')
                pause(w, load + '_pause', {k: v for k, v in props.items() if k != 'menu'})
                w.down('W')
            if tenth in (0, 29):
                w.down('W')
            elif tenth in (19, 34):
                w.up('W')
            elif tenth == 54:
                return
        if 7 * step <= tick < 12 * step:
            yaw = 180 - 360 * (tick + 1 - 7 * step) / fps
        elif 29 * step <= tick < 34 * step:
            yaw = -360 * (tick + 1 - 29 * step) / fps
        elif 39 * step <= tick < 44 * step:
            yaw = -180 + 180 * (tick + 1 - 39 * step) / fps
        else:
            w.wait(.001)
            continue
        w.do('look', yaw, -20)


def action(w, name, fps, samples, freeze=False, shots=()):
    """Measure action age from the first tick that accepts the press."""
    w.down('E').wait(.001).up('E')
    previous = 0
    for tick, props in samples:
        if tick > previous:
            w.wait((tick - previous - .5) / fps)
        snap = fps == 30 and tick in shots
        w.mark(f'{name}_{tick}', snap=snap, **props)
        if freeze and tick == 3 * fps // 10:
            pause(w, name + '_pause', props)
        previous = tick + int(snap)


def pail_action(w, name, fps, duration):
    end = ceil(duration * fps)
    action(w, name, fps, [(0, dict(bucket_busy=True)), (end - 1, dict(bucket_busy=True)),
                          (end, dict(bucket_busy=False))])


def lower(w, name, fps, full, muted=False):
    landing = 4 * fps // 10
    end = ceil(.75 * fps)
    down = dict(bucket_busy=True, stored_0=full, visible_pails=1, **ONE_EACH)
    moving = dict(down, bucket_visible=True, bucket_water=full, rest_water_0=False,
                  bucket_ray_error=(0., .001), right_curl=1.)
    planted = dict(down, bucket_visible=False, bucket_water=False, rest_water_0=full,
                   base_gap=0., base_height=0., rest_error_0=0.)
    done = dict(HOME, stored_0=full, rest_water_0=full, rest_yard_0=0, **ONE_EACH)
    w.mark(name + '_ready', target=Aim.Pail, **carrying(0, full))
    action(w, name, fps, [
        (0, moving), (3 * fps // 10, dict(moving, base_gap=(.01, 100.))),
        (landing - 2, moving), (landing - 1, moving), (landing, dict(planted, right_curl=1.)),
        (end - 1, planted), (end, done)], freeze=not muted,
        shots=() if muted else (landing - 2, landing - 1))
    w.wait(.45).mark(name + '_rest', volume=0. if muted else (.01, 1.), **done)


def verify_pause(states, name, fields):
    for key in ('clock_seconds', 'weight_contacts', 'home_starts', 'home_sound_left', *fields):
        check(states[name][key] == states[name + '_held'][key], f'{name} changed {key}')


def verify_walk(states, report, fps):
    metrics = {}
    expected = {'control': 0, 'empty': 0, 'full': 1, 'wool': 2}
    for load in ('control', *LOADS):
        rows = [states[f'{load}_{i:02}'] for i in range(55)]
        for i, row in enumerate(rows):
            label = f'{load}_{i:02}'
            control = states[f'control_{i:02}']
            check(abs(row['clock_seconds'] - rows[0]['clock_seconds'] - i / 10) < .001,
                  label + ' active time')
            moving = min(i, 19) + min(5, max(0, i - 29))
            check(abs(row['distance'] - rows[0]['distance'] - moving * 32.8) < .05,
                  label + ' walking speed')
            check(hypot(row['x'] - control['x'], row['y'] - control['y']) < .05,
                  label + ' changed path')
            yaw = 180 - 36 * (min(5, max(0, i-7)) + min(5, max(0, i-29))) + 18 * min(5, max(0, i-39))
            check(abs((row['heading'] - yaw + 180) % 360 - 180) < .01, label + ' steering')
            check(row['weight_contacts'] == expected[load], label + ' stray impact')
        for row in (rows[0], rows[-1]):
            check(hypot(row['x'] - BARN_LOOP[0], row['y'] - BARN_LOOP[1]) < .05,
                  load + ' missed barn loop endpoint')
        if load == 'control':
            continue
        fields = ('x', 'y', 'heading', 'carry_forward', 'carry_right', 'carry_stride')
        fields += ('wool_across', 'wool_along', 'wool_drop', 'wool_sway', 'wool_skew') if load == 'wool' else (
            'carry_water', 'bucket_u', 'bucket_v')
        if load == 'full':
            fields += ('water_rise',)
        verify_pause(states, load + '_pause', fields)
        for key in ('clock_seconds', *fields):
            check(rows[10][key] == states[load + '_pause'][key], load + ' pause entry changed ' + key)
        start, turn, stop = rows[1]['carry_forward'], rows[10]['carry_right'], rows[20]['carry_forward']
        check(start < -.3 and turn > .75 and stop > .3, load + ' missing response')
        check(rows[30]['carry_forward'] < -.3 and rows[35]['carry_forward'] > .3,
              load + ' second start or stop reversed')
        check(rows[32]['carry_right'] > .75 and rows[42]['carry_right'] < -.75,
              load + ' wrong direction on return turn or pivot')
        check(rows[7]['carry_stride'] > .95, load + ' missing gait')
        for i in (0, 29, 54):
            row = rows[i]
            check(hypot(row['carry_forward'], row['carry_right']) < .13 and row['carry_stride'] < .01,
                  f'{load}_{i:02} failed to settle')
        metrics[load] = dict(start_cm=start, turn_cm=turn, stop_cm=stop,
                             restart_cm=rows[30]['carry_forward'], return_cm=rows[32]['carry_right'],
                             brake_cm=rows[35]['carry_forward'], pivot_cm=rows[42]['carry_right'])
    for key in ('start_cm', 'turn_cm', 'stop_cm'):
        a, b, c = (abs(metrics[name][key]) for name in LOADS)
        check(a + .2 < b and b + .2 < c, 'Indistinguishable loads on ' + key)
    check(abs(states['wool_10']['wool_across']) > .3 and abs(states['wool_20']['wool_along']) > .3,
          'No wool bend on turn or stop')
    check(abs(states['wool_10']['wool_skew']) > .15, 'No visible wool deformation')
    rest = states['wool_54']
    check(abs(rest['wool_drop'] - 1.909) < .02 and abs(rest['wool_skew']) < .05 and
          hypot(rest['wool_across'], rest['wool_along']) < .1, 'Wool did not relax')
    if fps == 30:
        for name in ('end_on', 'rear'):
            a, b = states[name + '_11'], states[name + '_12']
            for field in ('wool_u', 'wool_elevation'):
                check(abs(a[field] - b[field]) < .05, name + ' shelf jump in ' + field)
    verify_pause(states, 'shelf_pause', ('wool_left', 'wool_right', 'wool_elevation', 'wool_span'))
    for name in ('empty_down', 'full_down'):
        verify_pause(states, name + '_pause', ('base_gap', 'right_curl', 'bucket_water'))
    for before, (name, cue) in enumerate((('empty_down', 8), ('full_down', 9),
                                           ('shelf', 13), ('muted', None))):
        starts = states[name + '_ready']['home_starts']
        if cue is not None:
            plant = states[f'{name}_{4 * fps // 10}']
            check(plant['home_contact'] == cue and
                  abs(plant['home_contact_at'] - plant['clock_seconds']) < .001,
                  name + ' contact not synchronized with plant')
        for label, row in states.items():
            if not label.startswith(name + '_'):
                continue
            phase = label[len(name)+1:]
            contact = phase == 'rest' or (phase.isdigit() and int(phase) >= 4 * fps // 10)
            started = contact if name == 'shelf' else phase != 'ready'
            check(row['home_starts'] == starts + int(started and cue is not None),
                  label + ' extra or missing action sound')
            check(row['weight_contacts'] == before + int(contact and cue is not None),
                  label + ' mistimed or repeated sound')
    for label, row in states.items():
        prefix, _, tick = label.rpartition('_')
        if tick == 'rendered':
            check(abs(row['clock_seconds'] - states[prefix]['clock_seconds'] - 1/fps) < .001,
                  label + ' missing pose after screenshot')
        if tick.isdigit() and prefix + '_0' in states:
            check(abs(row['clock_seconds'] - states[prefix + '_0']['clock_seconds'] - int(tick)/fps)
                  < .001, label + ' action timing')
    check(all(states['unmuted'][k] == states['muted_rest'][k]
              for k in ('weight_contacts', 'home_starts')),
          'Replayed impact on unmute')
    report['weight'] = dict(fps=fps, loads=metrics)


def verify_rates(results):
    """Check the entire spread, including discrepancies between the two faster runs."""
    cases = {'weight_walk': 30, 'weight_walk_60': 60, 'weight_walk_120': 120}
    for name, fps in cases.items():
        check(name in results and results[name]['fps'] == fps, name + ' missing or wrong rate')
    for load in LOADS:
        for key in ('start_cm', 'turn_cm', 'stop_cm', 'restart_cm', 'return_cm', 'brake_cm', 'pivot_cm'):
            values = [results[name]['loads'][load][key] for name in cases]
            check(all(map(isfinite, values)) and max(values) - min(values) <= .020001,
                  f'{load} {key} varied across frame rates: {values}')


def weight_walk(fps=30):
    from scenarios import Walk, pen, flock
    if fps not in (30, 60, 120):
        raise ValueError(fps)

    class Weight(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            verify_walk(states, report, fps)

    w = Weight()
    w.fps = fps
    pen(flock(w.wait(.75).key('R'))).wait(1.5).key('R').key('H')
    path(w, 'control', fps)
    for load in ('empty', 'full'):
        w.at(*BARN).look(-90, -42).mark(load + '_barn', target=Aim.Pail, **HOME)
        pail_action(w, load + '_lift', fps, .62)
        if load == 'full':
            w.wait(.3).at(*WELL).look(-90, -23).mark('well', target=Aim.DrawWater, **carrying(0, False))
            pail_action(w, 'draw', fps, .94)
        path(w, load, fps)
        w.look(-120, -41).wait(.8)
        lower(w, load + '_down', fps, load == 'full')
    w.at(*SHELF).look(-90, -27).mark('blanket', target=Aim.Blanket, folded=True)
    lift = int(.38 * fps) + 1
    action(w, 'fold', fps, [(0, dict(folded=True)), (lift-1, dict(folded=True, carry_wool=False)),
                            (lift, dict(folded=False, **WOOL))])
    w.wait(1.)
    path(w, 'wool', fps)
    w.look(-62, -27).wait(.8).mark('shelf_ready', target=Aim.Blanket, **WOOL)
    shelf = dict(folded=True, carry_wool=False, rest_water_0=True, supply='none')
    grips = dict(visible_arms=2, left_grip='cloth', right_grip='cloth',
                 wool_left=(0., .01), wool_right=(0., .01))
    returning = dict(shelf, folded=False, carry_wool=True, **grips)
    plant = 4 * fps // 10
    action(w, 'shelf', fps, [
        (0, returning), (3 * fps // 10, returning),
        (plant - 2, returning), (plant - 1, returning),
        (plant, dict(shelf, shelf_thickness=.925, **grips)),
        (plant + fps//10, dict(shelf, shelf_thickness=(.94, .97))),
        (plant + ceil(.24 * fps), dict(shelf, shelf_thickness=1.)),
        (ceil(.85 * fps), shelf)], freeze=True, shots=(plant - 2, plant - 1))
    w.wait(1.).mark('shelf_rest', **shelf)
    w.at(*BARN).look(-90, -42).mark('recover', target=Aim.Pail, stored_0=True, **HOME)
    pail_action(w, 'recover_lift', fps, .62)
    w.option(18, 'Left', 9).close().wait(.3)
    lower(w, 'muted', fps, True, muted=True)
    w.option(18).close().wait(.4).mark('unmuted', volume=(.09, .11), rest_water_0=True, **HOME)

    # A centered shelf seen along its length must not disappear as the
    # projected hand spacing narrows. Repeat from the other side as well.
    if fps == 30:
        for name, view, before in (('end_on', (960, -1440, 0, -34), 3), ('rear', (1100, -1512, 90, -50), 4)):
            w.at(*SHELF).look(-90, -27).key().wait(1.)
            w.at(*view[:2]).look(*view[2:]).wait(.7).mark(name + '_ready', target=Aim.Blanket, **WOOL)
            pose = dict(wool_u=(-1., 1.), wool_elevation=(-1., 1.))
            approach = dict(returning, weight_contacts=before)
            aligned = dict(wool_shelf_gap=(0., 5.), wool_axis_dot=(.99, 1.001))
            rays = dict(wool_left_ray=(0., .001), wool_right_ray=(0., .001))
            action(w, name, fps, [(0, approach), (10, approach), (11, dict(approach, **pose, **aligned)),
                                  (12, dict(shelf, **pose, **grips, **rays, weight_contacts=before+1))],
                   shots=(10, 11, 12))
            w.wait(.75)
        # The fringe must stay on the placed edge when lifting from the back.
        placed = dict(shelf_axis_x=(-1.001, -.99), weight_contacts=5)
        action(w, 'retake', fps, [(0, dict(folded=True, weight_contacts=5)),
                                  (11, dict(folded=True, **placed, **rays)),
                                  (12, dict(folded=False, **WOOL, **placed, **rays, **aligned)),
                                  (30, dict(folded=False, **WOOL, weight_contacts=5))],
               shots=(11, 12))
    return w
