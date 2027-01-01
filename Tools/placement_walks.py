"""Track the same pail from a loaded hand to a usable spot in either yard."""
from interaction_ids import Aim
from contact_walks import validate_rotation
from homestead_walks import HOME, WATERED, carrying, setting_down
from probe import check


def descent(states, prefix, first, end):
    frames = [states[f'{prefix}_{i:02}'] for i in range(first, end)]
    for prev, now in zip(frames, frames[1:]):
        validate_rotation(prev, now)
        check(.032 < now['clock_seconds'] - prev['clock_seconds'] < .035,
              'Missed a frame during ' + prefix)
        check(now['right_curl'] <= prev['right_curl'], 'Grip tightened during release')
        check(now['base_gap'] <= prev['base_gap'] + .1, 'Pail moved away from its spot')
        check(now['base_height'] >= -.1, 'Pail sank through the ground')
        for axis in ('bucket_u', 'bucket_v'):
            check(abs(now[axis] - prev[axis]) < .075, 'Jump in ' + axis)
    check(frames[0]['base_height'] > 25, 'Handle lowered without the pail')
    check(any(0.1 < f['base_gap'] < 8 for f in frames), 'Missing the last few centimetres')
    check(any(0. < f['right_curl'] < 1. for f in frames), 'Fingers snapped open')


def sample(w, prefix, first, end, landing):
    for i in range(first, end):
        age = i - landing
        grip = setting_down(0, age >= 0, age >= (6 if prefix == 'pour' else 7))
        grip.update(visible_pails=1, right_bend=(0., 22.))
        if age >= 0:
            grip.update(base_gap=0., base_height=0., rest_error_0=0., pail_scale=1.)
        if age <= 2:
            grip.update(right_curl=1., right_skin=(0., .08))
        if age >= 7:
            grip.update(right_curl=0.)
        w.shot(f'{prefix}_{i:02}', hud=False, **grip)


def side_approach(w, low):
    w.key('H').reset().key('H').at(940, -1280).look(-90, -42).key().wait(.8)
    w.at(-1180, -3030).look(-90, -23).key().wait(1.2)
    if low:
        w.at(675, -1430).down('C').wait(.6).look(0, -32).mark('low', target=Aim.Trough, stance=(105., 109.))
    else:
        w.at(675, -1452).look(7, -32).mark('west', target=Aim.Trough, **carrying(0, True))
    w.down('E').wait(.01).up('E').wait(35/30)
    prefix = 'low' if low else 'west'
    for i in range(35, 49):
        # Looking across the old half-turn boundary takes one tick.
        if not low and i == 41:
            w.do('look', 9, -32)
        landed = dict(bucket_u=(.1, .9), bucket_v=(.12, .83), edge_0=1, base_gap=0.) if i >= 47 else {}
        w.mark(f'{prefix}_{i}', snap=low or i != 40, hud=False, visible_pails=1, **landed,
               right_curl=1., right_bend=(0., 22.), right_skin=(0., .08), bucket_ray_error=(0., .001))
    w.wait(.5)
    if low:
        return w.up('C').wait(.5).mark('standing', edge_0=1, rest_error_0=0., barn_full=True, **HOME)
    w.shot('west_rest', hud=False, barn_full=True, edge_0=1, rest_error_0=0., **HOME)
    return w.look(29, -38).mark('within_reach', target=Aim.Pail).key().wait(.8).mark(
        'lifted_again', **carrying(0, False))


def placement_walk():
    from scenarios import Walk

    class Placement(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            descent(states, 'pour', 35, 57)
            descent(states, 'return', 0, 23)
            for i in range(35, 49):
                low = states[f'low_{i}']
                check(low['above_rim'] > 1 or low['clearance'] >= 18, 'Crouched pail clipped wood')
            side = [states[f'west_{i}'] for i in range(35, 49)]
            for prev, now in zip(side, side[1:]):
                validate_rotation(prev, now)
                check(.032 < now['clock_seconds'] - prev['clock_seconds'] < .035,
                      'Missed the turn frame')
                # Keep the full radius of the bucket clear of the boards.
                check(now['above_rim'] > 1 or now['clearance'] >= 18,
                      'Pail intersected the end board')
            for field in ('clock_seconds', 'base_gap', 'right_curl', 'home_sound_left'):
                check(states['pause'][field] == states['held'][field],
                      'Paused descent changed ' + field)

    w = Placement().wait(.8).key('H')
    for other in (False, True):
        if other:
            w.key('H').reset().key('H')
        prefix = 'cross' if other else 'near'
        w.at(940, -1280).look(-90, -42).mark(prefix + '_barn', target=Aim.Pail, rest_yard_0=0)
        w.key().wait(.8).at(-1180, -3030).look(-90, -23).mark(prefix + '_well', target=Aim.DrawWater)
        w.key().wait(1.2).at(*((223, -487) if other else (835, -1280))).look(-90, -39)
        w.shot(prefix + '_ready', hud=False, target=Aim.Trough, **carrying(0, True))
        w.down('E').wait(.01).up('E')
        if not other:
            w.wait(35/30)
            sample(w, 'pour', 35, 57, 47)
        else:
            w.wait(1.23).key('Escape').mark('pause', menu=0, bucket_busy=True, visible_pails=1)
            w.wait(.57).mark('held', menu=0, bucket_busy=True).key('Escape').wait(.85)
        w.shot(prefix + '_rest', hud=False, hint=WATERED, rest_yard_0=int(other),
               rest_yard_1=1, second_spot_0=other, second_spot_1=False,
               rest_error_0=0., rest_error_1=0., pasture_full=other, barn_full=not other, **HOME)

    # The two pails share a yard now. Aim at the nearer one, put it back,
    # then take the farther one while the moved pail stays in sight.
    w.at(328, -487).look(-90, -54).shot('pair', target=Aim.Pail, hud=False, **HOME)
    w.key().wait(.8).shot('nearer', target=Aim.Pail, hud=False, **carrying(0, False))
    w.down('E').wait(.01).up('E')
    sample(w, 'return', 0, 23, 12)
    w.shot('pair_again', hud=False, rest_error_0=0., second_spot_0=True, **HOME)
    w.look(-90, -42).key().wait(.8).shot('farther', hud=False, rest_error_0=0., **carrying(1, False))
    w.key().wait(.9).mark('both', rest_yard_0=1, rest_yard_1=1, **HOME)

    side_approach(w, low=False)
    return side_approach(w, low=True)
