"""Frame-level checks for loading a pail and supporting a folded blanket."""
from math import nextafter

from interaction_ids import Aim
from probe import check
from homestead_walks import HOME, carrying
from touch_checks import held

WOOL = dict(carry_wool=True, supply='blanket', visible_arms=2, right_grip='cloth',
            left_grip='cloth', wool_left=(0., .01), wool_right=(0., .01))
BAIL = dict(right_curl=1., right_bend=(0., 22.), **held('right', 'bail'))


def pickup(w, prefix, home):
    spot = (328, -487) if home else (940, -1280)
    w.at(*spot).look(-90, -42).shot(prefix + '_yard', target=Aim.Pail, **HOME)
    w.down('E').wait(.01).up('E')
    for i in range(21):
        grip = dict(right_grip='handle', pail=home, bucket_visible=True, show_can=False,
                    bucket_u=(.35, .79), bucket_v=(.25, .86))
        if i <= 8:
            grip.update(pail_travel=(0., .01), pail_scale=1., bucket_tilt=(0., .01))
        if i == 3:
            grip.update(pail_hand_y=(-.7, -.5), right_back_z=(nextafter(.25, 1.), 1.))
        if i >= 4:
            grip.update(bucket_ray_error=(0., .001))
        if i >= 19:
            grip.update(bucket_grip_error=(0., .01), pail_scale=.75)
        if i < 4:
            grip.update(right_curl=0.)
        elif i == 6:
            grip.update(right_curl=(.15, .95))
        elif i >= 8:
            grip.update(BAIL)
        w.shot(f'{prefix}_{i:02}', hud=False, **grip)
    w.wait(.15).mark(prefix + '_carried', **carrying(home, False), **BAIL)


def validate_rotation(prev, now, minimum=.70):
    axes = ['pail_hand_' + a for a in 'xyz']
    dot = sum(prev[k] * now[k] for k in axes)
    check(dot > minimum, f'Hand rotated too quickly (dot {dot:.3f}, expected > {minimum})')


def validate_pickup(samples):
    for i, (prev, now) in enumerate(zip(samples, samples[1:]), 1):
        validate_rotation(prev, now, .86 if i <= 6 else .70)
        check(0.032 < now['clock_seconds'] - prev['clock_seconds'] < .035, 'Skipped a pickup frame')
        check(now['right_curl'] >= prev['right_curl'], 'Handle released during lift')
        check(prev['pail_scale'] + .001 >= now['pail_scale'] >= .749, 'Pail scale reversed')
        for axis, bound in (('bucket_u', .045), ('bucket_v', .075)):
            check(abs(now[axis] - prev[axis]) < bound, 'Pail jumped on ' + axis)


def validate_cloth(lift, steps):
    for p in lift:
        check(p['right_pad_u'] > p['left_pad_u'], 'Hands crossed on the wool')
        check(p['folded'] != p['carry_wool'], 'Shelf handoff lost or doubled the wool')
        if p['carry_wool']:
            check(max(p['wool_left'], p['wool_right']) < .01, 'Lost palm support')
    for a, b in zip(lift, lift[1:]):
        check(abs(a['wool_elevation'] - b['wool_elevation']) < .05, 'Blanket jumped on lift')
        check(abs(a['wool_span'] - b['wool_span']) < .03, 'Blanket changed size abruptly')
    drops = [p['wool_drop'] for p in lift if p['carry_wool']]
    check(len(drops) > 8 and max(drops) > 2.12, 'Fold did not take weight')
    check(max(abs(p['wool_sway']) for p in steps) > .5, 'Wool stayed rigid')
    check(max(p['wool_drop'] for p in steps) - min(p['wool_drop'] for p in steps) > .25,
          'No drape response to stride')


def contact_walk():
    from scenarios import Walk, pen, flock

    class Contact(Walk):
        def validate(self, states, report):
            super().validate(states, report)
            def series(prefix, count):
                return [states[f'{prefix}_{i:02}'] for i in range(count)]
            for yard in ('barn', 'pen'):
                validate_pickup(series(yard, 21))
            validate_rotation(states['before_turn'], states['after_turn'])
            for take in ('fold', 'back'):
                validate_cloth(series(take, 36), series('step', 18))
            for field in ('wool_drop', 'wool_sway'):
                check(abs(states['pause'][field] - states['held'][field]) < .001,
                      'Cloth changed during pause')

    w = pen(flock(Contact().wait(.75).key('R'))).wait(1.5).key('H')
    w.at(1100, -1290).look(-90, -27).shot('shelf', target=Aim.Blanket, sheep='settled')
    w.down('E').wait(.01).up('E')
    for i in range(36):
        w.shot(f'fold_{i:02}', hud=False, visible_arms=2, left_grip='cloth',
               right_grip='cloth', folded=i < 12, carry_wool=i >= 12)
    w.shot('rest', wool_drop=(1.90, 1.92), wool_sway=0., **WOOL)
    w.down('S').wait(.01)
    for i in range(18):
        w.shot(f'step_{i:02}', hud=False, **WOOL)
    w.up('S').key('Escape').mark('pause', menu=0).wait(.45).mark('held', menu=0)
    w.key('Escape').wait(.5).shot('still', wool_drop=(1.90, 1.92), wool_sway=0., **WOOL)
    w.at(1100, -1290).look(-90, -27).key().wait(1.)
    w.at(1100, -1512).look(90, -50).mark('back_shelf', target=Aim.Blanket, folded=True)
    w.down('E').wait(.01).up('E')
    for i in range(36):
        w.mark(f'back_{i:02}', snap=i in (11, 17, 29), visible_arms=2, left_grip='cloth',
               right_grip='cloth', folded=i < 12, carry_wool=i >= 12)
        if i == 18:
            w.do('look', 86, -50)
        elif i not in (11, 17, 29):
            w.wait(.01)
    for name, home in (('barn', 0), ('pen', 1)):
        pickup(w.key('H').reset().key('H'), name, home)
        w.key().wait(.8).mark(name + '_down', target=Aim.Pail, right_grip='empty', **HOME)
        w.key().key().mark(name + '_repeat', pail=home, pail_scale=1., bucket_busy=True,
                           pail_travel=(0., .01), right_grip='handle')
        w.wait(1.2).mark(name + '_returned', right_grip='empty', **HOME)
    # Cross the shortest-arc discontinuity at the far face of the pasture pail.
    w.at(478, -616).look(-173, -42).mark('far', target=Aim.Pail)
    w.down('E').wait(.01).up('E').wait(.42).mark('before_turn', pail=1, bucket_busy=True, **BAIL)
    w.do('look', -171, -42).mark('after_turn', pail=1, bucket_busy=True, **BAIL)
    return w.wait(.5).shot('reverse', hud=False, **carrying(1, False), **BAIL)
